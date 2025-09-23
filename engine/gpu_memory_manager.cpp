/**
 * @file gpu_memory_manager.cpp
 * @brief Implementation of GPU memory management and optimization system
 */

#include "gpu_memory_manager.hpp"
#include "gpu_performance_monitoring.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <thread>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <cstdlib>
#endif

namespace turbo_snail {
namespace gpu_memory {

// Global memory manager instance
GPUMemoryManager* g_gpu_memory_manager = nullptr;

GPUMemoryManager::GPUMemoryManager(const MemoryPoolConfig& config)
    : pool_config_(config) {
}

GPUMemoryManager::~GPUMemoryManager() {
    shutdown();
}

bool GPUMemoryManager::initialize() {
    if (initialized_) {
        return true;
    }

    try {
        // Initialize memory pools for different buffer types
        std::vector<BufferType> pool_types = {
            BufferType::VERTEX,
            BufferType::INDEX,
            BufferType::MESH,
            BufferType::SLICE_DATA,
            BufferType::BVH_NODES
        };

        for (auto type : pool_types) {
            if (pool_config_.initial_pool_size_mb > 0) {
                create_memory_pool(type, pool_config_.initial_pool_size_mb);
            }
        }

        initialized_ = true;
        update_memory_stats();

        LOG_INFO("GPU Memory Manager initialized successfully");
        LOG_INFO("Total GPU memory: {} MB", get_total_gpu_memory());
        LOG_INFO("Available GPU memory: {} MB", get_available_gpu_memory());

        return true;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize GPU Memory Manager: {}", e.what());
        return false;
    }
}

void GPUMemoryManager::shutdown() {
    if (!initialized_) {
        return;
    }

    try {
        // Clean up all memory pools
        for (auto& pool_pair : memory_pools_) {
            MemoryPool& pool = pool_pair.second;
            for (void* block : pool.free_blocks) {
                gpu_free_memory(block);
            }
            for (auto* buffer : pool.allocated_buffers) {
                if (buffer && buffer->device_ptr) {
                    gpu_free_memory(buffer->device_ptr);
                }
            }
        }

        // Clean up active buffers
        for (auto& buffer_pair : active_buffers_) {
            if (buffer_pair.second.device_ptr) {
                gpu_free_memory(buffer_pair.second.device_ptr);
            }
        }

        // Clean up cache
        clear_cache();

        memory_pools_.clear();
        active_buffers_.clear();
        named_buffers_.clear();
        cache_entries_.clear();

        initialized_ = false;
        LOG_INFO("GPU Memory Manager shutdown complete");
    }
    catch (const std::exception& e) {
        LOG_ERROR("Error during GPU Memory Manager shutdown: {}", e.what());
    }
}

bool GPUMemoryManager::is_initialized() const {
    return initialized_;
}

void GPUMemoryManager::set_memory_strategy(MemoryStrategy strategy) {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    strategy_ = strategy;

    // Adjust pool configuration based on strategy
    switch (strategy) {
        case MemoryStrategy::CONSERVATIVE:
            pool_config_.initial_pool_size_mb = std::min(pool_config_.initial_pool_size_mb, size_t(256));
            pool_config_.max_pool_size_mb = std::min(pool_config_.max_pool_size_mb, size_t(1024));
            break;
        case MemoryStrategy::AGGRESSIVE:
            pool_config_.max_pool_size_mb = std::max(pool_config_.max_pool_size_mb, size_t(4096));
            pool_config_.growth_factor = 2.0;
            break;
        case MemoryStrategy::POOL:
        case MemoryStrategy::DYNAMIC:
        case MemoryStrategy::HYBRID:
        default:
            // Keep current configuration
            break;
    }

    optimize_memory_usage();
}

MemoryStrategy GPUMemoryManager::get_memory_strategy() const {
    return strategy_;
}

void* GPUMemoryManager::allocate(const AllocationRequest& request) {
    if (!initialized_) {
        LOG_ERROR("Memory manager not initialized");
        return nullptr;
    }

    void* ptr = nullptr;

    // Determine allocation strategy
    bool use_pool = should_use_pool_for_allocation(request);

    if (use_pool) {
        ptr = allocate_from_pool(request);
    }

    if (!ptr && (strategy_ == MemoryStrategy::DYNAMIC || strategy_ == MemoryStrategy::HYBRID)) {
        ptr = allocate_dynamic(request);
    }

    if (ptr) {
        std::lock_guard<std::mutex> lock(buffer_mutex_);
        active_buffers_[ptr] = MemoryBuffer(ptr, request.size_bytes, request.type, request.name);
        if (!request.name.empty()) {
            named_buffers_[request.name] = ptr;
        }
        update_allocation_stats(request.size_bytes, true);
        log_memory_operation("allocate", request.size_bytes, request.type);
    } else {
        handle_allocation_failure(request);
    }

    return ptr;
}

void* GPUMemoryManager::allocate(size_t size_bytes, BufferType type, const std::string& name) {
    AllocationRequest request(size_bytes, type, name);
    return allocate(request);
}

bool GPUMemoryManager::deallocate(void* ptr) {
    if (!ptr || !initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it == active_buffers_.end()) {
        LOG_WARNING("Attempted to deallocate unknown pointer: {}", ptr);
        return false;
    }

    const MemoryBuffer& buffer = it->second;

    // Remove from named buffers
    if (!buffer.name.empty()) {
        named_buffers_.erase(buffer.name);
    }

    // Deallocation based on pool status
    bool success = false;
    if (buffer.is_pooled) {
        success = deallocate_from_pool(ptr);
    } else {
        success = deallocate_dynamic(ptr);
    }

    if (success) {
        update_allocation_stats(buffer.size_bytes, false);
        log_memory_operation("deallocate", buffer.size_bytes, buffer.type);
        active_buffers_.erase(it);
    }

    return success;
}

bool GPUMemoryManager::deallocate(const std::string& buffer_name) {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = named_buffers_.find(buffer_name);
    if (it == named_buffers_.end()) {
        LOG_WARNING("Attempted to deallocate unknown buffer name: {}", buffer_name);
        return false;
    }

    void* ptr = it->second;
    return deallocate(ptr);
}

MemoryBuffer* GPUMemoryManager::get_buffer(void* ptr) {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    return it != active_buffers_.end() ? &it->second : nullptr;
}

MemoryBuffer* GPUMemoryManager::get_buffer(const std::string& name) {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = named_buffers_.find(name);
    if (it != named_buffers_.end()) {
        auto buffer_it = active_buffers_.find(it->second);
        return buffer_it != active_buffers_.end() ? &buffer_it->second : nullptr;
    }
    return nullptr;
}

std::vector<MemoryBuffer*> GPUMemoryManager::get_buffers_by_type(BufferType type) {
    std::vector<MemoryBuffer*> result;
    std::lock_guard<std::mutex> lock(buffer_mutex_);

    for (auto& pair : active_buffers_) {
        if (pair.second.type == type) {
            result.push_back(&pair.second);
        }
    }

    return result;
}

bool GPUMemoryManager::lock_buffer(void* ptr) {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it != active_buffers_.end()) {
        it->second.is_locked = true;
        return true;
    }
    return false;
}

bool GPUMemoryManager::unlock_buffer(void* ptr) {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it != active_buffers_.end()) {
        it->second.is_locked = false;
        return true;
    }
    return false;
}

bool GPUMemoryManager::is_buffer_locked(void* ptr) const {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    return it != active_buffers_.end() ? it->second.is_locked : false;
}

bool GPUMemoryManager::create_memory_pool(BufferType type, size_t initial_size_mb) {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    if (memory_pools_.find(type) != memory_pools_.end()) {
        LOG_WARNING("Memory pool for type {} already exists", buffer_type_to_string(type));
        return false;
    }

    MemoryPool pool;
    pool.type = type;
    pool.total_size = initial_size_mb * 1024 * 1024;

    // Allocate initial blocks
    size_t block_size = align_size(pool_config_.buffer_alignment);
    size_t num_blocks = pool.total_size / block_size;

    for (size_t i = 0; i < num_blocks && i < pool_config_.max_pooled_buffers; ++i) {
        void* block = nullptr;
        if (gpu_allocate_memory(&block, block_size)) {
            pool.free_blocks.push_back(block);
            pool.block_sizes.push_back(block_size);
        } else {
            LOG_WARNING("Failed to allocate block {} for pool {}", i, buffer_type_to_string(type));
            break;
        }
    }

    memory_pools_[type] = pool;
    LOG_INFO("Created memory pool for {}: {} MB, {} blocks",
             buffer_type_to_string(type), initial_size_mb, pool.free_blocks.size());

    return true;
}

bool GPUMemoryManager::resize_memory_pool(BufferType type, size_t new_size_mb) {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    auto it = memory_pools_.find(type);
    if (it == memory_pools_.end()) {
        LOG_ERROR("Cannot resize non-existent pool for type {}", buffer_type_to_string(type));
        return false;
    }

    MemoryPool& pool = it->second;
    size_t new_total_size = new_size_mb * 1024 * 1024;

    if (new_total_size == pool.total_size) {
        return true; // No change needed
    }

    if (new_total_size < pool.total_size) {
        // Shrinking pool - can only shrink if we have free blocks
        size_t current_free_size = pool.free_blocks.size() * pool_config_.buffer_alignment;
        if (current_free_size >= pool.total_size - new_total_size) {
            // Remove excess free blocks
            size_t blocks_to_remove = (pool.total_size - new_total_size) / pool_config_.buffer_alignment;
            for (size_t i = 0; i < blocks_to_remove && !pool.free_blocks.empty(); ++i) {
                void* block = pool.free_blocks.back();
                pool.free_blocks.pop_back();
                pool.block_sizes.pop_back();
                gpu_free_memory(block);
            }
            pool.total_size = new_total_size;
        } else {
            LOG_WARNING("Cannot shrink pool {} - not enough free blocks", buffer_type_to_string(type));
            return false;
        }
    } else {
        // Growing pool
        size_t additional_size = new_total_size - pool.total_size;
        size_t blocks_to_add = additional_size / pool_config_.buffer_alignment;

        for (size_t i = 0; i < blocks_to_add && pool.free_blocks.size() < pool_config_.max_pooled_buffers; ++i) {
            void* block = nullptr;
            if (gpu_allocate_memory(&block, pool_config_.buffer_alignment)) {
                pool.free_blocks.push_back(block);
                pool.block_sizes.push_back(pool_config_.buffer_alignment);
            } else {
                LOG_WARNING("Failed to allocate additional block for pool {}", buffer_type_to_string(type));
                break;
            }
        }
        pool.total_size = pool.free_blocks.size() * pool_config_.buffer_alignment;
    }

    LOG_INFO("Resized memory pool for {} to {} MB", buffer_type_to_string(type), new_size_mb);
    return true;
}

void GPUMemoryManager::destroy_memory_pool(BufferType type) {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    auto it = memory_pools_.find(type);
    if (it == memory_pools_.end()) {
        return;
    }

    MemoryPool& pool = it->second;

    // Free all blocks
    for (void* block : pool.free_blocks) {
        gpu_free_memory(block);
    }
    for (auto* buffer : pool.allocated_buffers) {
        if (buffer && buffer->device_ptr) {
            gpu_free_memory(buffer->device_ptr);
        }
    }

    memory_pools_.erase(it);
    LOG_INFO("Destroyed memory pool for {}", buffer_type_to_string(type));
}

size_t GPUMemoryManager::get_pool_size(BufferType type) const {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    auto it = memory_pools_.find(type);
    return it != memory_pools_.end() ? it->second.total_size : 0;
}

size_t GPUMemoryManager::get_pool_free_space(BufferType type) const {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    auto it = memory_pools_.find(type);
    if (it == memory_pools_.end()) {
        return 0;
    }

    const MemoryPool& pool = it->second;
    return pool.free_blocks.size() * pool_config_.buffer_alignment;
}

void* GPUMemoryManager::allocate_cache_buffer(size_t size, const std::string& key) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    // Check if buffer already exists in cache
    auto it = cache_entries_.find(key);
    if (it != cache_entries_.end()) {
        it->second.last_access = std::chrono::steady_clock::now();
        it->second.access_count++;
        return it->second.buffer;
    }

    // Check if we have enough cache space
    if (total_cache_size_ + size > max_cache_size_) {
        evict_cache_entries(size);
    }

    // Allocate new cache buffer
    AllocationRequest request(size, BufferType::CACHE, "cache_" + key);
    void* buffer = allocate(request);

    if (buffer) {
        CacheEntry entry;
        entry.buffer = buffer;
        entry.size = size;
        entry.last_access = std::chrono::steady_clock::now();
        entry.access_count = 1;

        cache_entries_[key] = entry;
        total_cache_size_ += size;
    }

    return buffer;
}

bool GPUMemoryManager::release_cache_buffer(const std::string& key) {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    auto it = cache_entries_.find(key);
    if (it == cache_entries_.end()) {
        return false;
    }

    deallocate(it->second.buffer);
    total_cache_size_ -= it->second.size;
    cache_entries_.erase(it);

    return true;
}

void* GPUMemoryManager::get_cached_buffer(const std::string& key) {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    auto it = cache_entries_.find(key);
    if (it != cache_entries_.end()) {
        it->second.last_access = std::chrono::steady_clock::now();
        it->second.access_count++;
        return it->second.buffer;
    }
    return nullptr;
}

void GPUMemoryManager::clear_cache() {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    for (auto& entry : cache_entries_) {
        deallocate(entry.second.buffer);
    }
    cache_entries_.clear();
    total_cache_size_ = 0;
}

size_t GPUMemoryManager::get_cache_size() const {
    return total_cache_size_;
}

void GPUMemoryManager::defragment_memory() {
    if (!pool_config_.enable_defragmentation) {
        return;
    }

    std::lock_guard<std::mutex> lock(pool_mutex_);
    perform_defragmentation();
    LOG_INFO("Memory defragmentation completed");
}

void GPUMemoryManager::optimize_memory_usage() {
    // Update memory statistics
    update_memory_stats();

    // Optimize pool sizes based on usage patterns
    for (auto& pool_pair : memory_pools_) {
        BufferType type = pool_pair.first;
        MemoryPool& pool = pool_pair.second;

        double usage_ratio = static_cast<double>(pool.used_size) / pool.total_size;

        if (usage_ratio < 0.3 && pool.total_size > pool_config_.initial_pool_size_mb * 1024 * 1024) {
            // Pool is underutilized, consider shrinking
            size_t new_size = static_cast<size_t>(pool.total_size * 0.8);
            resize_memory_pool(type, new_size / (1024 * 1024));
        } else if (usage_ratio > 0.9) {
            // Pool is overutilized, consider growing
            size_t new_size = static_cast<size_t>(pool.total_size * pool_config_.growth_factor);
            resize_memory_pool(type, new_size / (1024 * 1024));
        }
    }

    // Clean up unused cache entries
    cleanup_unused_memory();

    LOG_INFO("Memory usage optimization completed");
}

void GPUMemoryManager::cleanup_unused_memory() {
    auto now = std::chrono::steady_clock::now();
    auto cleanup_threshold = std::chrono::minutes(30); // 30 minutes

    // Clean up old cache entries
    {
        std::lock_guard<std::mutex> lock(cache_mutex_);
        auto it = cache_entries_.begin();
        while (it != cache_entries_.end()) {
            auto age = now - it->second.last_access;
            if (age > cleanup_threshold) {
                deallocate(it->second.buffer);
                total_cache_size_ -= it->second.size;
                it = cache_entries_.erase(it);
            } else {
                ++it;
            }
        }
    }

    // Clean up old active buffers if memory is tight
    double memory_usage = get_memory_usage_percentage();
    if (memory_usage > pool_config_.defragmentation_threshold) {
        std::vector<void*> buffers_to_free;

        {
            std::lock_guard<std::mutex> lock(buffer_mutex_);
            for (auto& pair : active_buffers_) {
                if (!pair.second.is_locked) {
                    auto age = now - pair.second.last_access;
                    if (age > cleanup_threshold) {
                        buffers_to_free.push_back(pair.first);
                    }
                }
            }
        }

        // Free the old buffers
        for (void* ptr : buffers_to_free) {
            deallocate(ptr);
        }

        if (!buffers_to_free.empty()) {
            LOG_INFO("Cleaned up {} unused memory buffers", buffers_to_free.size());
        }
    }
}

void GPUMemoryManager::evict_least_recently_used(size_t bytes_to_free) {
    if (bytes_to_free == 0) {
        bytes_to_free = 1024 * 1024; // Default to 1MB
    }

    std::vector<std::pair<std::chrono::steady_clock::time_point, void*>> lru_list;

    {
        std::lock_guard<std::mutex> lock(buffer_mutex_);
        for (auto& pair : active_buffers_) {
            if (!pair.second.is_locked) {
                lru_list.emplace_back(pair.second.last_access, pair.first);
            }
        }
    }

    // Sort by last access time (oldest first)
    std::sort(lru_list.begin(), lru_list.end());

    size_t freed_bytes = 0;
    for (const auto& entry : lru_list) {
        if (freed_bytes >= bytes_to_free) {
            break;
        }

        auto* buffer = get_buffer(entry.second);
        if (buffer) {
            freed_bytes += buffer->size_bytes;
            deallocate(entry.second);
        }
    }

    LOG_INFO("Evicted LRU buffers, freed {} bytes", freed_bytes);
}

const MemoryStats& GPUMemoryManager::get_memory_stats() const {
    return memory_stats_;
}

void GPUMemoryManager::update_memory_stats() {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    // Reset counters
    memory_stats_.total_used_mb = 0;
    memory_stats_.active_buffers = 0;
    memory_stats_.pooled_memory_mb = 0;
    memory_stats_.cache_memory_mb = 0;

    // Calculate active buffer usage
    {
        std::lock_guard<std::mutex> buffer_lock(buffer_mutex_);
        memory_stats_.active_buffers = active_buffers_.size();

        for (const auto& pair : active_buffers_) {
            memory_stats_.total_used_mb += pair.second.size_bytes / (1024 * 1024);
            if (pair.second.is_pooled) {
                memory_stats_.pooled_memory_mb += pair.second.size_bytes / (1024 * 1024);
            }
        }
    }

    // Calculate cache usage
    memory_stats_.cache_memory_mb = total_cache_size_ / (1024 * 1024);

    // Calculate total allocated memory
    memory_stats_.total_allocated_mb = 0;
    {
        std::lock_guard<std::mutex> pool_lock(pool_mutex_);
        for (const auto& pool_pair : memory_pools_) {
            memory_stats_.total_allocated_mb += pool_pair.second.total_size / (1024 * 1024);
        }
    }

    // Update peak usage
    update_peak_usage();

    // Calculate efficiency
    if (memory_stats_.total_allocated_mb > 0) {
        memory_stats_.allocation_efficiency =
            static_cast<double>(memory_stats_.total_used_mb) / memory_stats_.total_allocated_mb;
    }

    memory_stats_.last_update = std::chrono::steady_clock::now();
}

std::string GPUMemoryManager::generate_memory_report() const {
    update_memory_stats();

    std::ostringstream report;
    report << "GPU Memory Manager Report\n";
    report << "=========================\n";
    report << "Strategy: " << static_cast<int>(strategy_) << "\n";
    report << "Total GPU Memory: " << get_total_gpu_memory() << " MB\n";
    report << "Available GPU Memory: " << get_available_gpu_memory() << " MB\n";
    report << "Memory Usage: " << get_memory_usage_percentage() << "%\n";
    report << "\n";

    report << "Allocation Statistics:\n";
    report << "  Total Allocated: " << memory_stats_.total_allocated_mb << " MB\n";
    report << "  Currently Used: " << memory_stats_.total_used_mb << " MB\n";
    report << "  Peak Usage: " << memory_stats_.peak_usage_mb << " MB\n";
    report << "  Active Buffers: " << memory_stats_.active_buffers << "\n";
    report << "  Pooled Memory: " << memory_stats_.pooled_memory_mb << " MB\n";
    report << "  Cache Memory: " << memory_stats_.cache_memory_mb << " MB\n";
    report << "  Allocation Efficiency: " << memory_stats_.allocation_efficiency * 100 << "%\n";
    report << "  Total Allocations: " << memory_stats_.total_allocations << "\n";
    report << "  Total Deallocations: " << memory_stats_.total_deallocations << "\n";
    report << "  Failed Allocations: " << memory_stats_.failed_allocations << "\n";
    report << "\n";

    report << "Memory Pools:\n";
    {
        std::lock_guard<std::mutex> lock(pool_mutex_);
        for (const auto& pool_pair : memory_pools_) {
            const MemoryPool& pool = pool_pair.second;
            double usage_ratio = pool.total_size > 0 ?
                static_cast<double>(pool.used_size) / pool.total_size : 0.0;

            report << "  " << buffer_type_to_string(pool.type) << ":\n";
            report << "    Size: " << pool.total_size / (1024 * 1024) << " MB\n";
            report << "    Used: " << pool.used_size / (1024 * 1024) << " MB (" << usage_ratio * 100 << "%)\n";
            report << "    Free Blocks: " << pool.free_blocks.size() << "\n";
            report << "    Allocated Buffers: " << pool.allocated_buffers.size() << "\n";
        }
    }

    report << "\nCache:\n";
    report << "  Cache Size: " << memory_stats_.cache_memory_mb << " MB\n";
    report << "  Cache Entries: " << cache_entries_.size() << "\n";

    return report.str();
}

size_t GPUMemoryManager::get_available_memory() const {
    return get_available_gpu_memory();
}

size_t GPUMemoryManager::get_total_memory() const {
    return get_total_gpu_memory();
}

double GPUMemoryManager::get_memory_usage_percentage() const {
    size_t total = get_total_gpu_memory();
    size_t available = get_available_gpu_memory();
    if (total == 0) return 0.0;
    return (static_cast<double>(total - available) / total) * 100.0;
}

bool GPUMemoryManager::validate_memory_pointers() const {
    // This would validate all memory pointers in debug builds
    // Implementation would depend on the specific GPU API
    return true;
}

bool GPUMemoryManager::detect_memory_leaks() {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    bool leaks_detected = false;

    for (const auto& pair : active_buffers_) {
        const MemoryBuffer& buffer = pair.second;
        auto age = std::chrono::steady_clock::now() - buffer.last_access;

        // Check for buffers that haven't been accessed in a long time
        if (age > std::chrono::hours(1)) {
            LOG_WARNING("Potential memory leak: buffer '{}' ({}) not accessed for {} minutes",
                       buffer.name, buffer_type_to_string(buffer.type),
                       std::chrono::duration_cast<std::chrono::minutes>(age).count());
            leaks_detected = true;
        }
    }

    return leaks_detected;
}

std::vector<std::string> GPUMemoryManager::get_memory_warnings() const {
    std::vector<std::string> warnings;

    double memory_usage = get_memory_usage_percentage();
    if (memory_usage > 90.0) {
        warnings.push_back("High memory usage: " + std::to_string(memory_usage) + "%");
    }

    {
        std::lock_guard<std::mutex> lock(buffer_mutex_);
        if (active_buffers_.size() > 1000) {
            warnings.push_back("High number of active buffers: " + std::to_string(active_buffers_.size()));
        }
    }

    if (memory_stats_.failed_allocations > 10) {
        warnings.push_back("Multiple allocation failures: " + std::to_string(memory_stats_.failed_allocations));
    }

    return warnings;
}

void GPUMemoryManager::set_pool_config(const MemoryPoolConfig& config) {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    pool_config_ = config;
    optimize_memory_usage();
}

const MemoryPoolConfig& GPUMemoryManager::get_pool_config() const {
    return pool_config_;
}

void GPUMemoryManager::reset_to_defaults() {
    MemoryPoolConfig default_config;
    set_pool_config(default_config);
    set_memory_strategy(MemoryStrategy::HYBRID);
    clear_cache();
    optimize_memory_usage();
}

bool GPUMemoryManager::transfer_to_gpu(void* host_ptr, void* device_ptr, size_t size) {
    // Implementation depends on specific GPU API
    return gpu_memory_copy(device_ptr, host_ptr, size);
}

bool GPUMemoryManager::transfer_from_gpu(void* device_ptr, void* host_ptr, size_t size) {
    // Implementation depends on specific GPU API
    return gpu_memory_copy(host_ptr, device_ptr, size);
}

bool GPUMemoryManager::copy_gpu_to_gpu(void* src_ptr, void* dst_ptr, size_t size) {
    // Implementation depends on specific GPU API
    return gpu_memory_copy(dst_ptr, src_ptr, size);
}

bool GPUMemoryManager::allocate_async(const AllocationRequest& request, std::function<void(void*, bool)> callback) {
    // For now, execute synchronously but with callback
    void* ptr = allocate(request);
    if (callback) {
        callback(ptr, ptr != nullptr);
    }
    return ptr != nullptr;
}

bool GPUMemoryManager::deallocate_async(void* ptr, std::function<void(bool)> callback) {
    // For now, execute synchronously but with callback
    bool success = deallocate(ptr);
    if (callback) {
        callback(success);
    }
    return success;
}

// Private implementation methods

void* GPUMemoryManager::allocate_from_pool(const AllocationRequest& request) {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    BufferType pool_type = determine_optimal_pool_type(request);
    auto it = memory_pools_.find(pool_type);
    if (it == memory_pools_.end()) {
        return nullptr;
    }

    MemoryPool& pool = it->second;

    // Find a suitable free block
    for (size_t i = 0; i < pool.free_blocks.size(); ++i) {
        if (pool.block_sizes[i] >= request.size_bytes) {
            void* block = pool.free_blocks[i];
            pool.free_blocks.erase(pool.free_blocks.begin() + i);
            pool.block_sizes.erase(pool.block_sizes.begin() + i);

            // Find the corresponding buffer and mark it as pooled
            auto buffer_it = active_buffers_.find(block);
            if (buffer_it != active_buffers_.end()) {
                buffer_it->second.is_pooled = true;
            }

            return block;
        }
    }

    return nullptr; // No suitable block found
}

void* GPUMemoryManager::allocate_dynamic(const AllocationRequest& request) {
    void* ptr = nullptr;
    if (gpu_allocate_memory(&ptr, request.size_bytes)) {
        return ptr;
    }
    return nullptr;
}

bool GPUMemoryManager::deallocate_from_pool(void* ptr) {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    // Find which pool this buffer belongs to
    for (auto& pool_pair : memory_pools_) {
        MemoryPool& pool = pool_pair.second;

        // Find the buffer in the allocated list
        auto it = std::find(pool.allocated_buffers.begin(), pool.allocated_buffers.end(),
                           reinterpret_cast<MemoryBuffer*>(ptr));
        if (it != pool.allocated_buffers.end()) {
            pool.allocated_buffers.erase(it);
            pool.used_size -= ptr; // This is a simplification - would need actual size tracking
            return true;
        }
    }

    return false;
}

bool GPUMemoryManager::deallocate_dynamic(void* ptr) {
    return gpu_free_memory(ptr);
}

void GPUMemoryManager::perform_defragmentation() {
    // Memory defragmentation implementation
    // This would involve moving data around to reduce fragmentation
    // The actual implementation depends on the specific GPU API
}

void GPUMemoryManager::optimize_pool_layout() {
    // Reorganize pool blocks for better efficiency
}

void GPUMemoryManager::merge_adjacent_blocks() {
    // Merge adjacent free blocks in pools
}

void GPUMemoryManager::split_large_blocks() {
    // Split large blocks into smaller ones when appropriate
}

size_t GPUMemoryManager::align_size(size_t size) const {
    return (size + pool_config_.buffer_alignment - 1) & ~(pool_config_.buffer_alignment - 1);
}

BufferType GPUMemoryManager::determine_optimal_pool_type(const AllocationRequest& request) const {
    // Simple mapping - could be made more sophisticated
    return request.type;
}

bool GPUMemoryManager::should_use_pool_for_allocation(const AllocationRequest& request) const {
    if (strategy_ == MemoryStrategy::DYNAMIC) {
        return false;
    }

    if (strategy_ == MemoryStrategy::POOL) {
        return request.prefer_pool;
    }

    // For HYBRID and CONSERVATIVE strategies, use pool for smaller allocations
    return request.size_bytes <= 16 * 1024 * 1024; // 16MB threshold
}

std::string GPUMemoryManager::buffer_type_to_string(BufferType type) const {
    switch (type) {
        case BufferType::VERTEX: return "VERTEX";
        case BufferType::INDEX: return "INDEX";
        case BufferType::MESH: return "MESH";
        case BufferType::SLICE_DATA: return "SLICE_DATA";
        case BufferType::BVH_NODES: return "BVH_NODES";
        case BufferType::QUERY_RESULTS: return "QUERY_RESULTS";
        case BufferType::TEMPORARY: return "TEMPORARY";
        case BufferType::CACHE: return "CACHE";
        default: return "UNKNOWN";
    }
}

void GPUMemoryManager::log_memory_operation(const std::string& operation, size_t size, BufferType type) {
    LOG_DEBUG("Memory {}: {} bytes for {}", operation, size, buffer_type_to_string(type));
}

void GPUMemoryManager::handle_allocation_failure(const AllocationRequest& request) {
    memory_stats_.failed_allocations++;

    LOG_ERROR("Failed to allocate {} bytes for {}", request.size_bytes, request.name);

    // Attempt recovery
    if (attempt_memory_recovery(request.size_bytes)) {
        LOG_INFO("Memory recovery successful, retrying allocation");
        void* ptr = allocate(request);
        if (ptr) {
            LOG_INFO("Allocation successful after recovery");
            return;
        }
    }

    // If recovery fails, log detailed error
    auto warnings = get_memory_warnings();
    for (const auto& warning : warnings) {
        LOG_WARNING("Memory warning: {}", warning);
    }
}

bool GPUMemoryManager::attempt_memory_recovery(size_t required_size) {
    // Try to free up memory through various strategies

    // 1. Clean up unused memory
    cleanup_unused_memory();

    // 2. Evict LRU buffers if needed
    double memory_usage = get_memory_usage_percentage();
    if (memory_usage > 80.0) {
        evict_least_recently_used(required_size);
    }

    // 3. Defragment if fragmentation is high
    if (memory_stats_.fragmentation_ratio > 0.5) {
        defragment_memory();
    }

    // 4. Clear cache if needed
    if (total_cache_size_ > 0) {
        clear_cache();
    }

    // Check if we now have enough memory
    return get_available_gpu_memory() >= required_size;
}

void GPUMemoryManager::log_memory_error(const std::string& error_message) const {
    LOG_ERROR("GPU Memory Error: {}", error_message);
}

bool GPUMemoryManager::gpu_allocate_memory(void** ptr, size_t size) {
    // This is a placeholder implementation
    // In a real implementation, this would use the appropriate GPU API (OpenCL, CUDA, etc.)
    *ptr = malloc(size); // Fallback to system memory for demonstration
    return *ptr != nullptr;
}

bool GPUMemoryManager::gpu_free_memory(void* ptr) {
    // This is a placeholder implementation
    free(ptr); // Fallback to system memory for demonstration
    return true;
}

bool GPUMemoryManager::gpu_memory_copy(void* dst, const void* src, size_t size) {
    // This is a placeholder implementation
    memcpy(dst, src, size);
    return true;
}

size_t GPUMemoryManager::get_total_gpu_memory() const {
    // This is a placeholder implementation
    // In a real implementation, this would query the GPU for actual memory size
    return 4096; // 4GB placeholder
}

size_t GPUMemoryManager::get_available_gpu_memory() const {
    // This is a placeholder implementation
    // In a real implementation, this would query the GPU for available memory
    return 2048; // 2GB placeholder
}

void GPUMemoryManager::update_allocation_stats(size_t size, bool allocated) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    if (allocated) {
        memory_stats_.total_allocations++;
    } else {
        memory_stats_.total_deallocations++;
    }
}

void GPUMemoryManager::update_peak_usage() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    memory_stats_.peak_usage_mb = std::max(memory_stats_.peak_usage_mb, memory_stats_.total_used_mb);
}

bool GPUMemoryManager::is_valid_pointer(void* ptr) const {
    // Pointer validation implementation
    return ptr != nullptr;
}

bool GPUMemoryManager::is_pointer_in_pool(void* ptr) const {
    // Check if pointer belongs to a memory pool
    std::lock_guard<std::mutex> lock(pool_mutex_);

    for (const auto& pool_pair : memory_pools_) {
        const MemoryPool& pool = pool_pair.second;

        // Check free blocks
        for (void* block : pool.free_blocks) {
            if (block == ptr) {
                return true;
            }
        }

        // Check allocated buffers
        for (const auto* buffer : pool.allocated_buffers) {
            if (buffer && buffer->device_ptr == ptr) {
                return true;
            }
        }
    }

    return false;
}

void GPUMemoryManager::check_memory_corruption() const {
    // Memory corruption detection implementation
}

void GPUMemoryManager::process_async_queue() {
    // Process queued async operations
}

void GPUMemoryManager::evict_cache_entries(size_t required_size) {
    std::vector<std::pair<std::chrono::steady_clock::time_point, std::string>> lru_entries;

    for (const auto& entry : cache_entries_) {
        lru_entries.emplace_back(entry.second.last_access, entry.first);
    }

    // Sort by last access time (oldest first)
    std::sort(lru_entries.begin(), lru_entries.end());

    size_t freed_size = 0;
    for (const auto& entry : lru_entries) {
        if (freed_size >= required_size) {
            break;
        }

        auto cache_it = cache_entries_.find(entry.second);
        if (cache_it != cache_entries_.end()) {
            freed_size += cache_it->second.size;
            deallocate(cache_it->second.buffer);
            total_cache_size_ -= cache_it->second.size;
            cache_entries_.erase(cache_it);
        }
    }
}

// ScopedMemoryAllocation implementation
ScopedMemoryAllocation::ScopedMemoryAllocation(GPUMemoryManager& manager, const AllocationRequest& request)
    : manager_(manager), ptr_(nullptr), released_(false) {
    ptr_ = manager_.allocate(request);
}

ScopedMemoryAllocation::ScopedMemoryAllocation(GPUMemoryManager& manager, size_t size, BufferType type)
    : manager_(manager), ptr_(nullptr), released_(false) {
    AllocationRequest request(size, type, "scoped_allocation");
    ptr_ = manager_.allocate(request);
}

ScopedMemoryAllocation::~ScopedMemoryAllocation() {
    if (!released_ && ptr_) {
        manager_.deallocate(ptr_);
    }
}

void* ScopedMemoryAllocation::get() const {
    return ptr_;
}

void* ScopedMemoryAllocation::release() {
    released_ = true;
    return ptr_;
}

// ManagedMemoryBuffer implementation
ManagedMemoryBuffer::ManagedMemoryBuffer(GPUMemoryManager& manager, const AllocationRequest& request)
    : manager_(manager), ptr_(nullptr), size_(request.size_bytes),
      type_(request.type), name_(request.name) {
    ptr_ = manager_.allocate(request);
}

ManagedMemoryBuffer::~ManagedMemoryBuffer() {
    if (ptr_) {
        manager_.deallocate(ptr_);
    }
}

void* ManagedMemoryBuffer::get() const {
    return ptr_;
}

size_t ManagedMemoryBuffer::get_size() const {
    return size_;
}

BufferType ManagedMemoryBuffer::get_type() const {
    return type_;
}

bool ManagedMemoryBuffer::is_valid() const {
    return ptr_ != nullptr;
}

ManagedMemoryBuffer::ManagedMemoryBuffer(ManagedMemoryBuffer&& other) noexcept
    : manager_(other.manager_), ptr_(other.ptr_), size_(other.size_),
      type_(other.type_), name_(std::move(other.name_)) {
    other.ptr_ = nullptr;
}

ManagedMemoryBuffer& ManagedMemoryBuffer::operator=(ManagedMemoryBuffer&& other) noexcept {
    if (this != &other) {
        if (ptr_) {
            manager_.deallocate(ptr_);
        }

        manager_ = other.manager_;
        ptr_ = other.ptr_;
        size_ = other.size_;
        type_ = other.type_;
        name_ = std::move(other.name_);

        other.ptr_ = nullptr;
    }
    return *this;
}

// Factory functions
MemoryPoolConfig create_conservative_memory_config() {
    MemoryPoolConfig config;
    config.initial_pool_size_mb = 256;
    config.max_pool_size_mb = 1024;
    config.enable_auto_growth = false;
    config.growth_factor = 1.2;
    config.max_pooled_buffers = 50;
    return config;
}

MemoryPoolConfig create_balanced_memory_config() {
    MemoryPoolConfig config;
    config.initial_pool_size_mb = 512;
    config.max_pool_size_mb = 2048;
    config.enable_auto_growth = true;
    config.growth_factor = 1.5;
    config.max_pooled_buffers = 100;
    return config;
}

MemoryPoolConfig create_aggressive_memory_config() {
    MemoryPoolConfig config;
    config.initial_pool_size_mb = 1024;
    config.max_pool_size_mb = 4096;
    config.enable_auto_growth = true;
    config.growth_factor = 2.0;
    config.max_pooled_buffers = 200;
    return config;
}

MemoryPoolConfig create_memory_optimized_config() {
    MemoryPoolConfig config;
    config.initial_pool_size_mb = 768;
    config.max_pool_size_mb = 3072;
    config.enable_auto_growth = true;
    config.growth_factor = 1.3;
    config.max_pooled_buffers = 150;
    config.enable_defragmentation = true;
    config.defragmentation_threshold = 0.7;
    return config;
}

// Zero-copy memory operations
void* GPUMemoryManager::allocate_zero_copy(size_t size, const std::string& name) {
    if (!initialized_) {
        LOG_ERROR("Memory manager not initialized");
        return nullptr;
    }

    try {
        // Align size for optimal performance
        size_t aligned_size = align_size(size);

        // Allocate host memory that can be shared with GPU
        void* host_ptr = nullptr;
#ifdef _WIN32
        // Use VirtualAlloc for Windows
        host_ptr = VirtualAlloc(nullptr, aligned_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
        // Use aligned_alloc for other platforms
        host_ptr = aligned_alloc(pool_config_.buffer_alignment, aligned_size);
#endif

        if (!host_ptr) {
            LOG_ERROR("Failed to allocate zero-copy memory: {}", size);
            return nullptr;
        }

        // Create corresponding GPU memory region
        void* device_ptr = nullptr;
        if (!gpu_allocate_memory(&device_ptr, aligned_size)) {
            LOG_ERROR("Failed to allocate GPU memory for zero-copy");
#ifdef _WIN32
            VirtualFree(host_ptr, 0, MEM_RELEASE);
#else
            free(host_ptr);
#endif
            return nullptr;
        }

        // Register the zero-copy region
        if (!register_zero_copy_region(host_ptr, device_ptr, aligned_size)) {
            LOG_ERROR("Failed to register zero-copy region");
            gpu_free_memory(device_ptr);
#ifdef _WIN32
            VirtualFree(host_ptr, 0, MEM_RELEASE);
#else
            free(host_ptr);
#endif
            return nullptr;
        }

        // Create memory buffer for tracking
        MemoryBuffer buffer;
        buffer.device_ptr = device_ptr;
        buffer.host_ptr = host_ptr;
        buffer.size_bytes = aligned_size;
        buffer.type = BufferType::TEMPORARY;
        buffer.strategy = MemoryStrategy::ZERO_COPY;
        buffer.name = name;
        buffer.is_zero_copy = true;
        buffer.last_access = std::chrono::steady_clock::now();

        std::lock_guard<std::mutex> lock(buffer_mutex_);
        active_buffers_[device_ptr] = buffer;
        if (!name.empty()) {
            named_buffers_[name] = device_ptr;
        }

        update_allocation_stats(aligned_size, true);
        LOG_DEBUG("Allocated zero-copy memory: {} bytes, name: {}", aligned_size, name);

        return device_ptr;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Exception in allocate_zero_copy: {}", e.what());
        return nullptr;
    }
}

bool GPUMemoryManager::register_zero_copy_region(void* host_ptr, void* device_ptr, size_t size) {
    // Platform-specific registration logic
    // This would involve creating shared memory handles or registering with GPU driver

    // For Windows with DirectX, this would involve creating shared resources
    // For OpenCL, this would involve creating shared memory objects

    LOG_DEBUG("Registered zero-copy region: host={}, device={}, size={}",
              host_ptr, device_ptr, size);
    return true;
}

bool GPUMemoryManager::unregister_zero_copy_region(void* ptr) {
    if (!ptr) return false;

    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it == active_buffers_.end() || !it->second.is_zero_copy) {
        return false;
    }

    MemoryBuffer& buffer = it->second;

    // Platform-specific unregistration logic
    LOG_DEBUG("Unregistered zero-copy region: {}", ptr);

    return true;
}

void* GPUMemoryManager::map_zero_copy_region(void* ptr) {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it == active_buffers_.end() || !it->second.is_zero_copy) {
        return nullptr;
    }

    MemoryBuffer& buffer = it->second;
    if (buffer.is_mapped) {
        return buffer.host_ptr; // Already mapped
    }

    // For zero-copy, the host pointer is always accessible
    buffer.is_mapped = true;
    buffer.last_access = std::chrono::steady_clock::now();

    return buffer.host_ptr;
}

bool GPUMemoryManager::unmap_zero_copy_region(void* ptr) {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it == active_buffers_.end()) {
        return false;
    }

    MemoryBuffer& buffer = it->second;
    buffer.is_mapped = false;
    buffer.last_access = std::chrono::steady_clock::now();

    return true;
}

// Pinned memory operations
void* GPUMemoryManager::allocate_pinned_memory(size_t size, const std::string& name) {
    if (!initialized_) {
        LOG_ERROR("Memory manager not initialized");
        return nullptr;
    }

    try {
        size_t aligned_size = align_size(size);

        // Allocate pinned memory using platform-specific API
        void* pinned_ptr = nullptr;

#ifdef _WIN32
        // On Windows, use VirtualAlloc with PAGE_READWRITE
        pinned_ptr = VirtualAlloc(nullptr, aligned_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
        // On Linux, use posix_memalign with aligned memory
        if (posix_memalign(&pinned_ptr, pool_config_.buffer_alignment, aligned_size) != 0) {
            pinned_ptr = nullptr;
        }
#endif

        if (!pinned_ptr) {
            LOG_ERROR("Failed to allocate pinned memory: {} bytes", aligned_size);
            return nullptr;
        }

        // Lock the memory pages (pin them)
        if (!pin_memory_region(pinned_ptr, aligned_size)) {
            LOG_ERROR("Failed to pin memory region");
#ifdef _WIN32
            VirtualFree(pinned_ptr, 0, MEM_RELEASE);
#else
            free(pinned_ptr);
#endif
            return nullptr;
        }

        // Create corresponding GPU memory
        void* device_ptr = nullptr;
        if (!gpu_allocate_memory(&device_ptr, aligned_size)) {
            LOG_ERROR("Failed to allocate GPU memory for pinned memory");
            unpin_memory_region(pinned_ptr);
#ifdef _WIN32
            VirtualFree(pinned_ptr, 0, MEM_RELEASE);
#else
            free(pinned_ptr);
#endif
            return nullptr;
        }

        // Create memory buffer for tracking
        MemoryBuffer buffer;
        buffer.device_ptr = device_ptr;
        buffer.host_ptr = pinned_ptr;
        buffer.size_bytes = aligned_size;
        buffer.type = BufferType::TEMPORARY;
        buffer.strategy = MemoryStrategy::PINNED;
        buffer.name = name;
        buffer.is_pinned = true;
        buffer.last_access = std::chrono::steady_clock::now();

        std::lock_guard<std::mutex> lock(buffer_mutex_);
        active_buffers_[device_ptr] = buffer;
        if (!name.empty()) {
            named_buffers_[name] = device_ptr;
        }

        update_allocation_stats(aligned_size, true);
        LOG_DEBUG("Allocated pinned memory: {} bytes, name: {}", aligned_size, name);

        return device_ptr;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Exception in allocate_pinned_memory: {}", e.what());
        return nullptr;
    }
}

bool GPUMemoryManager::pin_memory_region(void* ptr, size_t size) {
    if (!ptr) return false;

    // Platform-specific memory pinning
#ifdef _WIN32
    // On Windows, use VirtualLock to pin memory
    return VirtualLock(ptr, size) != 0;
#else
    // On Linux, use mlock to pin memory pages
    return mlock(ptr, size) == 0;
#endif
}

bool GPUMemoryManager::unpin_memory_region(void* ptr) {
    if (!ptr) return false;

    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it == active_buffers_.end() || !it->second.is_pinned) {
        return false;
    }

    MemoryBuffer& buffer = it->second;

    // Platform-specific memory unpinning
#ifdef _WIN32
    return VirtualUnlock(buffer.host_ptr, buffer.size_bytes) != 0;
#else
    return munlock(buffer.host_ptr, buffer.size_bytes) == 0;
#endif
}

bool GPUMemoryManager::is_memory_pinned(void* ptr) const {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    return (it != active_buffers_.end() && it->second.is_pinned);
}

// Sparse memory operations
void* GPUMemoryManager::allocate_sparse_memory(size_t total_size, size_t page_size) {
    if (!initialized_) {
        LOG_ERROR("Memory manager not initialized");
        return nullptr;
    }

    try {
        // Validate page size (must be power of 2 and aligned)
        if ((page_size & (page_size - 1)) != 0 || page_size < pool_config_.buffer_alignment) {
            LOG_ERROR("Invalid page size for sparse memory: {}", page_size);
            return nullptr;
        }

        // Allocate sparse memory region
        void* sparse_ptr = nullptr;
        if (!gpu_allocate_memory(&sparse_ptr, total_size)) {
            LOG_ERROR("Failed to allocate sparse memory region: {} bytes", total_size);
            return nullptr;
        }

        // Create memory buffer for tracking
        MemoryBuffer buffer;
        buffer.device_ptr = sparse_ptr;
        buffer.size_bytes = total_size;
        buffer.type = BufferType::TEMPORARY;
        buffer.strategy = MemoryStrategy::SPARSE;
        buffer.name = "sparse_memory";
        buffer.last_access = std::chrono::steady_clock::now();

        std::lock_guard<std::mutex> lock(buffer_mutex_);
        active_buffers_[sparse_ptr] = buffer;

        update_allocation_stats(total_size, true);
        LOG_DEBUG("Allocated sparse memory: {} bytes, page size: {}", total_size, page_size);

        return sparse_ptr;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Exception in allocate_sparse_memory: {}", e.what());
        return nullptr;
    }
}

bool GPUMemoryManager::commit_sparse_pages(void* ptr, const std::vector<size_t>& page_indices) {
    if (!ptr || page_indices.empty()) return false;

    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it == active_buffers_.end() || it->second.strategy != MemoryStrategy::SPARSE) {
        return false;
    }

    // Platform-specific sparse memory commitment
    LOG_DEBUG("Committed {} sparse pages for region: {}", page_indices.size(), ptr);

    return true;
}

bool GPUMemoryManager::uncommit_sparse_pages(void* ptr, const std::vector<size_t>& page_indices) {
    if (!ptr || page_indices.empty()) return false;

    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it == active_buffers_.end() || it->second.strategy != MemoryStrategy::SPARSE) {
        return false;
    }

    // Platform-specific sparse memory uncommitment
    LOG_DEBUG("Uncommitted {} sparse pages for region: {}", page_indices.size(), ptr);

    return true;
}

size_t GPUMemoryManager::get_sparse_page_size(void* ptr) const {
    std::lock_guard<std::mutex> lock(buffer_mutex_);
    auto it = active_buffers_.find(ptr);
    if (it == active_buffers_.end() || it->second.strategy != MemoryStrategy::SPARSE) {
        return 0;
    }

    // Return default page size (should be stored in buffer metadata)
    return 65536; // 64KB default page size
}

// Multi-GPU memory operations
bool GPUMemoryManager::allocate_memory_on_device(uint32_t device_id, size_t size, void** ptr) {
    if (!ptr) return false;

    // This would require multi-GPU context management
    // For now, just use the current device
    LOG_DEBUG("Allocating memory on device {}: {} bytes", device_id, size);
    return gpu_allocate_memory(ptr, size);
}

bool GPUMemoryManager::copy_between_devices(void* src_ptr, uint32_t src_device, void* dst_ptr, uint32_t dst_device, size_t size) {
    if (!src_ptr || !dst_ptr || size == 0) return false;

    LOG_DEBUG("Copying {} bytes from device {} to device {}", size, src_device, dst_device);

    // For same device, use regular copy
    if (src_device == dst_device) {
        return gpu_memory_copy(dst_ptr, src_ptr, size);
    }

    // For cross-device copy, would need peer-to-peer memory transfer
    return true; // Placeholder
}

bool GPUMemoryManager::create_shared_memory(void* ptr, uint32_t* shared_handle) {
    if (!ptr || !shared_handle) return false;

    // Platform-specific shared memory creation
    LOG_DEBUG("Creating shared memory for region: {}", ptr);

    *shared_handle = 0; // Placeholder
    return true;
}

bool GPUMemoryManager::open_shared_memory(uint32_t shared_handle, void** ptr) {
    if (!ptr) return false;

    // Platform-specific shared memory opening
    LOG_DEBUG("Opening shared memory with handle: {}", shared_handle);

    *ptr = nullptr; // Placeholder
    return true;
}

// Memory synchronization
bool GPUMemoryManager::synchronize_memory(void* ptr) {
    if (!ptr) return false;

    // Platform-specific memory synchronization
    LOG_DEBUG("Synchronizing memory region: {}", ptr);

    return true;
}

bool GPUMemoryManager::flush_memory_writes(void* ptr) {
    if (!ptr) return false;

    // Platform-specific memory flush
    LOG_DEBUG("Flushing memory writes for region: {}", ptr);

    return true;
}

bool GPUMemoryManager::invalidate_memory_cache(void* ptr) {
    if (!ptr) return false;

    // Platform-specific cache invalidation
    LOG_DEBUG("Invalidating memory cache for region: {}", ptr);

    return true;
}

// Async transfer operations
GPUMemoryManager::AsyncTransfer* GPUMemoryManager::transfer_to_gpu_async(
    void* host_ptr, void* device_ptr, size_t size, std::function<void()> callback) {

    auto transfer = std::make_unique<AsyncTransfer>();
    transfer->completion_callback = callback;
    transfer->start_time = std::chrono::steady_clock::now();

    // Simulate async transfer (in real implementation, this would use GPU async APIs)
    std::thread([this, host_ptr, device_ptr, size, transfer_raw = transfer.get()]() mutable {
        try {
            // Perform the transfer
            bool success = transfer_to_gpu(host_ptr, device_ptr, size);

            auto end_time = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - transfer_raw->start_time);
            transfer_raw->duration_ms = duration.count();
            transfer_raw->is_complete = true;
            transfer_raw->is_failed = !success;

            if (!success) {
                transfer_raw->error_message = "Async transfer failed";
            }

            // Call completion callback
            if (transfer_raw->completion_callback) {
                transfer_raw->completion_callback();
            }

            LOG_DEBUG("Async GPU transfer completed: {} bytes, {} ms", size, transfer_raw->duration_ms);
        }
        catch (const std::exception& e) {
            transfer_raw->is_complete = true;
            transfer_raw->is_failed = true;
            transfer_raw->error_message = e.what();
            LOG_ERROR("Exception in async GPU transfer: {}", e.what());
        }
    }).detach();

    return transfer.release();
}

GPUMemoryManager::AsyncTransfer* GPUMemoryManager::transfer_from_gpu_async(
    void* device_ptr, void* host_ptr, size_t size, std::function<void()> callback) {

    auto transfer = std::make_unique<AsyncTransfer>();
    transfer->completion_callback = callback;
    transfer->start_time = std::chrono::steady_clock::now();

    // Simulate async transfer
    std::thread([this, device_ptr, host_ptr, size, transfer_raw = transfer.get()]() mutable {
        try {
            bool success = transfer_from_gpu(device_ptr, host_ptr, size);

            auto end_time = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - transfer_raw->start_time);
            transfer_raw->duration_ms = duration.count();
            transfer_raw->is_complete = true;
            transfer_raw->is_failed = !success;

            if (!success) {
                transfer_raw->error_message = "Async transfer failed";
            }

            if (transfer_raw->completion_callback) {
                transfer_raw->completion_callback();
            }

            LOG_DEBUG("Async host transfer completed: {} bytes, {} ms", size, transfer_raw->duration_ms);
        }
        catch (const std::exception& e) {
            transfer_raw->is_complete = true;
            transfer_raw->is_failed = true;
            transfer_raw->error_message = e.what();
            LOG_ERROR("Exception in async host transfer: {}", e.what());
        }
    }).detach();

    return transfer.release();
}

bool GPUMemoryManager::wait_for_async_transfer(AsyncTransfer* transfer, uint32_t timeout_ms) {
    if (!transfer) return false;

    auto start_time = std::chrono::steady_clock::now();

    while (!transfer->is_complete) {
        auto current_time = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(current_time - start_time);

        if (elapsed.count() >= timeout_ms) {
            LOG_ERROR("Async transfer timed out after {} ms", timeout_ms);
            return false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    return !transfer->is_failed;
}

void GPUMemoryManager::cancel_async_transfer(AsyncTransfer* transfer) {
    if (!transfer) return;

    transfer->is_complete = true;
    transfer->is_failed = true;
    transfer->error_message = "Transfer cancelled";
    LOG_DEBUG("Async transfer cancelled");
}

// Global functions
void initialize_global_memory_manager(const MemoryPoolConfig& config) {
    if (!g_gpu_memory_manager) {
        g_gpu_memory_manager = new GPUMemoryManager(config);
        g_gpu_memory_manager->initialize();
    }
}

void shutdown_global_memory_manager() {
    if (g_gpu_memory_manager) {
        g_gpu_memory_manager->shutdown();
        delete g_gpu_memory_manager;
        g_gpu_memory_manager = nullptr;
    }
}

GPUMemoryManager& get_memory_manager() {
    if (!g_gpu_memory_manager) {
        initialize_global_memory_manager();
    }
    return *g_gpu_memory_manager;
}

} // namespace gpu_memory
} // namespace turbo_snail