/**
 * @file memory_optimization_system.cpp
 * @brief Implementation of advanced memory optimization system
 */

#include "memory_optimization_system.hpp"
#include <algorithm>
#include <numeric>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <map>
#include <set>

namespace turbo_snail {
namespace memory {

// =============================================================================
// MemoryOptimizationSystem Implementation
// =============================================================================

MemoryOptimizationSystem::MemoryOptimizationSystem(const MemoryOptimizationConfig& config)
    : config_(config) {

    auto& logger = utils::Logger::instance();
    logger.info("🧠 Initializing Memory Optimization System");

    // Initialize memory pool
    initialize_memory_pool();

    // Initialize cache
    initialize_cache();

    // Initialize GPU memory if enabled
    if (config_.pool_config.enable_gpu_memory) {
        initialize_gpu_memory();
    }

    // Start background monitoring if enabled
    if (config_.enable_memory_monitoring) {
        start_monitoring();
    }

    logger.info("✅ Memory Optimization System ready");
    logger.info("   - Memory pool: " + format_memory_size(config_.pool_config.initial_pool_size));
    logger.info("   - Cache size: " + format_memory_size(config_.max_cache_size));
    logger.info("   - Streaming chunks: " + format_memory_size(config_.streaming_chunk_size));
    logger.info("   - GPU memory: " + (config_.pool_config.enable_gpu_memory ? "Enabled" : "Disabled"));
}

MemoryOptimizationSystem::~MemoryOptimizationSystem() {
    auto& logger = utils::Logger::instance();
    logger.info("🛑 Shutting down Memory Optimization System");

    // Stop background monitoring
    stop_monitoring();
    stop_background_optimization();

    // Cleanup GPU memory
    if (config_.pool_config.enable_gpu_memory) {
        cleanup_gpu_memory();
    }

    // Cleanup cache
    cleanup_cache();

    // Cleanup memory pool
    cleanup_memory_pool();

    logger.info("✅ Memory Optimization System shutdown complete");
}

// =============================================================================
// Memory Pool Management
// =============================================================================

void* MemoryOptimizationSystem::allocate(size_t size, const std::string& tag) {
    utils::PerformanceTimer timer;
    timer.start("memory_allocation");

    std::lock_guard<std::mutex> lock(memory_mutex_);

    void* ptr = nullptr;

    // Try to allocate from pool first
    if (size <= config_.pool_config.block_size) {
        ptr = allocate_from_pool(size, tag);
    }

    // Fallback to direct allocation if pool fails
    if (!ptr) {
        ptr = allocate_fallback(size, tag);
    }

    if (ptr) {
        stats_.total_allocated += size;
        stats_.current_usage += size;
        stats_.peak_usage = std::max(stats_.peak_usage, stats_.current_usage);
        stats_.allocation_count++;
        stats_.pool_misses++;

        allocated_blocks_[ptr] = size;

        log_memory_event("allocated", size);
    }

    double elapsed_time = timer.end("memory_allocation");
    stats_.avg_allocation_time = (stats_.avg_allocation_time * (stats_.allocation_count - 1) + elapsed_time) / stats_.allocation_count;

    return ptr;
}

void MemoryOptimizationSystem::deallocate(void* ptr) {
    if (!ptr) return;

    utils::PerformanceTimer timer;
    timer.start("memory_deallocation");

    std::lock_guard<std::mutex> lock(memory_mutex_);

    auto it = allocated_blocks_.find(ptr);
    if (it != allocated_blocks_.end()) {
        size_t size = it->second;
        allocated_blocks_.erase(it);

        // Return to pool if appropriate size
        if (size <= config_.pool_config.block_size) {
            return_to_pool(ptr, size);
            stats_.pool_hits++;
        } else {
            // Direct deallocation for large blocks
            delete[] static_cast<uint8_t*>(ptr);
        }

        stats_.total_freed += size;
        stats_.current_usage -= size;
        stats_.deallocation_count++;

        log_memory_event("deallocated", size);
    } else {
        // Try to find in free blocks (might be a duplicate deallocation)
        auto free_it = std::find(free_blocks_.begin(), free_blocks_.end(), ptr);
        if (free_it != free_blocks_.end()) {
            auto& logger = utils::Logger::instance();
            logger.warn("⚠️ Double deallocation detected for pointer: " + std::to_string(reinterpret_cast<uintptr_t>(ptr)));
        }
    }

    double elapsed_time = timer.end("memory_deallocation");
    stats_.avg_deallocation_time = (stats_.avg_deallocation_time * (stats_.deallocation_count - 1) + elapsed_time) / stats_.deallocation_count;
}

void* MemoryOptimizationSystem::reallocate(void* ptr, size_t new_size) {
    if (!ptr) {
        return allocate(new_size, "reallocation");
    }

    if (new_size == 0) {
        deallocate(ptr);
        return nullptr;
    }

    std::lock_guard<std::mutex> lock(memory_mutex_);

    auto it = allocated_blocks_.find(ptr);
    if (it == allocated_blocks_.end()) {
        // Pointer not found, allocate new memory
        return allocate(new_size, "reallocation_fallback");
    }

    size_t old_size = it->second;

    if (new_size <= old_size) {
        // Shrink operation - keep current allocation
        return ptr;
    }

    // Grow operation - allocate new memory and copy
    void* new_ptr = allocate(new_size, "reallocation_growth");
    if (new_ptr) {
        std::memcpy(new_ptr, ptr, old_size);
        deallocate(ptr);
    }

    return new_ptr;
}

void* MemoryOptimizationSystem::allocate_thread_local(size_t size, const std::string& tag) {
    if (!config_.pool_config.enable_thread_local) {
        return allocate(size, tag);
    }

    // Get thread ID for thread-local storage
    std::hash<std::thread::id> hasher;
    size_t thread_id = hasher(std::this_thread::get_id());
    size_t pool_index = thread_id % thread_local_pools_.size();

    std::lock_guard<std::mutex> lock(thread_local_mutexes_[pool_index]);

    auto& local_pool = thread_local_pools_[pool_index];

    // Try to find a suitable block in thread-local pool
    for (auto it = local_pool.begin(); it != local_pool.end(); ++it) {
        if (*it) {
            // Found a free block
            void* ptr = *it;
            *it = nullptr;
            return ptr;
        }
    }

    // No free blocks, allocate new one
    return allocate(size, "thread_local_" + tag);
}

void MemoryOptimizationSystem::deallocate_thread_local(void* ptr) {
    if (!ptr) return;

    if (!config_.pool_config.enable_thread_local) {
        deallocate(ptr);
        return;
    }

    // Get thread ID for thread-local storage
    std::hash<std::thread::id> hasher;
    size_t thread_id = hasher(std::this_thread::get_id());
    size_t pool_index = thread_id % thread_local_pools_.size();

    std::lock_guard<std::mutex> lock(thread_local_mutexes_[pool_index]);

    auto& local_pool = thread_local_pools_[pool_index];

    // Try to return to thread-local pool
    for (auto& slot : local_pool) {
        if (!slot) {
            slot = ptr;
            return;
        }
    }

    // Thread-local pool full, return to main pool
    deallocate(ptr);
}

// =============================================================================
// Cache Management
// =============================================================================

bool MemoryOptimizationSystem::cache_put(const std::string& key, const std::vector<uint8_t>& data, double priority) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    // Check if entry already exists
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        // Update existing entry
        it->second.data = data;
        it->second.memory_size = data.size();
        it->second.update_access();
        it->second.priority = priority;
        stats_.cache_hits++;
        return true;
    }

    // Check cache limits
    size_t new_total_size = stats_.current_usage + data.size();
    if (new_total_size > config_.max_cache_size) {
        cache_evict_excess();
    }

    // Add new entry
    cache_[key] = CacheEntry(key, data, priority);
    cache_lru_order_.push_front(key);
    cache_lru_list_[key] = cache_lru_order_.begin();

    stats_.current_usage += data.size();
    stats_.cache_misses++;

    log_memory_event("cache_put", data.size());

    return true;
}

bool MemoryOptimizationSystem::cache_get(const std::string& key, std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = cache_.find(key);
    if (it != cache_.end()) {
        data = it->second.data;
        it->second.update_access();

        // Update LRU list
        cache_lru_order_.erase(cache_lru_list_[key]);
        cache_lru_order_.push_front(key);
        cache_lru_list_[key] = cache_lru_order_.begin();

        stats_.cache_hits++;
        return true;
    }

    stats_.cache_misses++;
    return false;
}

bool MemoryOptimizationSystem::cache_remove(const std::string& key) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = cache_.find(key);
    if (it != cache_.end()) {
        stats_.current_usage -= it->second.memory_size;

        // Remove from LRU list
        cache_lru_order_.erase(cache_lru_list_[key]);
        cache_lru_list_.erase(key);

        cache_.erase(it);
        return true;
    }

    return false;
}

void MemoryOptimizationSystem::cache_clear() {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    cache_.clear();
    cache_lru_order_.clear();
    cache_lru_list_.clear();
    stats_.current_usage = 0;
}

void MemoryOptimizationSystem::cache_evict_excess() {
    if (cache_.empty()) return;

    size_t target_size = static_cast<size_t>(config_.max_cache_size * config_.cache_eviction_threshold);

    while (stats_.current_usage > target_size && !cache_.empty()) {
        if (config_.enable_lru_eviction && !cache_lru_order_.empty()) {
            // Evict least recently used entry
            std::string lru_key = cache_lru_order_.back();
            cache_remove(lru_key);
        } else if (config_.enable_priority_eviction) {
            // Evict lowest priority entry
            auto min_it = std::min_element(cache_.begin(), cache_.end(),
                [](const auto& a, const auto& b) {
                    return a.second.priority < b.second.priority;
                });
            cache_remove(min_it->first);
        } else {
            // Evict oldest entry
            cache_remove(cache_lru_order_.back());
        }
    }
}

// =============================================================================
// Streaming Processing
// =============================================================================

template<typename T>
void MemoryOptimizationSystem::process_streaming(const std::vector<T>& data,
                                                std::function<void(const std::vector<T>&)> processor,
                                                size_t chunk_size) {
    if (data.empty()) return;

    if (chunk_size == 0) {
        chunk_size = config_.streaming_chunk_size / sizeof(T);
    }

    size_t total_chunks = (data.size() + chunk_size - 1) / chunk_size;

    auto& logger = utils::Logger::instance();
    logger.info("🌊 Processing " + std::to_string(data.size()) + " items in " + std::to_string(total_chunks) + " chunks");

    for (size_t i = 0; i < total_chunks; ++i) {
        size_t start_idx = i * chunk_size;
        size_t end_idx = std::min(start_idx + chunk_size, data.size());
        size_t chunk_items = end_idx - start_idx;

        std::vector<T> chunk(data.begin() + start_idx, data.begin() + end_idx);

        logger.debug("Processing chunk " + std::to_string(i + 1) + "/" + std::to_string(total_chunks) +
                     " (" + std::to_string(chunk_items) + " items)");

        processor(chunk);

        // Allow for memory cleanup between chunks
        if (i % 10 == 0) {
            optimize_memory_usage();
        }
    }
}

template<typename T>
void MemoryOptimizationSystem::process_parallel_streaming(const std::vector<T>& data,
                                                         std::function<void(const std::vector<T>&)> processor,
                                                         size_t chunk_size,
                                                         int max_threads) {
    if (data.empty()) return;

    if (chunk_size == 0) {
        chunk_size = config_.streaming_chunk_size / sizeof(T);
    }

    if (max_threads == 0) {
        max_threads = static_cast<int>(std::thread::hardware_concurrency());
    }

    max_threads = std::min(max_threads, static_cast<int>(config_.max_concurrent_streams));

    size_t total_chunks = (data.size() + chunk_size - 1) / chunk_size;
    size_t chunks_per_thread = (total_chunks + max_threads - 1) / max_threads;

    auto& logger = utils::Logger::instance();
    logger.info("⚡ Processing " + std::to_string(data.size()) + " items in " + std::to_string(total_chunks) +
                " chunks using " + std::to_string(max_threads) + " threads");

    std::vector<std::thread> threads;
    std::atomic<size_t> chunks_processed{0};

    auto worker = [&](int thread_id) {
        size_t start_chunk = thread_id * chunks_per_thread;
        size_t end_chunk = std::min(start_chunk + chunks_per_thread, total_chunks);

        for (size_t chunk_idx = start_chunk; chunk_idx < end_chunk; ++chunk_idx) {
            size_t start_idx = chunk_idx * chunk_size;
            size_t end_idx = std::min(start_idx + chunk_size, data.size());
            size_t chunk_items = end_idx - start_idx;

            std::vector<T> chunk(data.begin() + start_idx, data.begin() + end_idx);

            logger.debug("Thread " + std::to_string(thread_id) + " processing chunk " +
                         std::to_string(chunk_idx + 1) + "/" + std::to_string(total_chunks) +
                         " (" + std::to_string(chunk_items) + " items)");

            processor(chunk);

            chunks_processed++;

            // Progress update
            if (chunks_processed % 10 == 0) {
                double progress = static_cast<double>(chunks_processed) / total_chunks * 100.0;
                logger.info("🔄 Progress: " + std::to_string(progress) + "% (" +
                            std::to_string(chunks_processed) + "/" + std::to_string(total_chunks) + " chunks)");
            }
        }
    };

    // Launch worker threads
    for (int i = 0; i < max_threads; ++i) {
        threads.emplace_back(worker, i);
    }

    // Wait for completion
    for (auto& thread : threads) {
        thread.join();
    }

    logger.info("✅ Parallel streaming processing completed");
}

// =============================================================================
// Memory Monitoring and Optimization
// =============================================================================

MemoryStats MemoryOptimizationSystem::get_memory_stats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}

void MemoryOptimizationSystem::print_memory_report() const {
    auto& logger = utils::Logger::instance();
    MemoryStats stats = get_memory_stats();

    logger.info("📊 MEMORY OPTIMIZATION REPORT");
    logger.info("═══════════════════════════════════════════════════════");
    logger.info("Current Usage: " + format_memory_size(stats.current_usage));
    logger.info("Peak Usage: " + format_memory_size(stats.peak_usage));
    logger.info("Total Allocated: " + format_memory_size(stats.total_allocated));
    logger.info("Total Freed: " + format_memory_size(stats.total_freed));
    logger.info("Pool Hits: " + std::to_string(stats.pool_hits));
    logger.info("Pool Misses: " + std::to_string(stats.pool_misses));
    logger.info("Cache Hits: " + std::to_string(stats.cache_hits));
    logger.info("Cache Misses: " + std::to_string(stats.cache_misses));
    logger.info("GPU Memory Used: " + format_memory_size(stats.gpu_memory_used));
    logger.info("GPU Memory Cached: " + format_memory_size(stats.gpu_memory_cached));

    double hit_ratio = stats.pool_hits + stats.pool_misses > 0 ?
        static_cast<double>(stats.pool_hits) / (stats.pool_hits + stats.pool_misses) * 100.0 : 0.0;
    logger.info("Pool Hit Ratio: " + std::to_string(hit_ratio) + "%");

    double cache_hit_ratio = stats.cache_hits + stats.cache_misses > 0 ?
        static_cast<double>(stats.cache_hits) / (stats.cache_hits + stats.cache_misses) * 100.0 : 0.0;
    logger.info("Cache Hit Ratio: " + std::to_string(cache_hit_ratio) + "%");

    logger.info("Allocation Count: " + std::to_string(stats.allocation_count));
    logger.info("Deallocation Count: " + std::to_string(stats.deallocation_count));
    logger.info("Avg Allocation Time: " + std::to_string(stats.avg_allocation_time) + "ms");
    logger.info("Avg Deallocation Time: " + std::to_string(stats.avg_deallocation_time) + "ms");
    logger.info("Fragmentation Ratio: " + std::to_string(stats.fragmentation_ratio * 100.0) + "%");
}

void MemoryOptimizationSystem::optimize_memory_usage() {
    auto& logger = utils::Logger::instance();
    logger.debug("🔧 Optimizing memory usage");

    // Evict excess cache entries
    cache_evict_excess();

    // Defragment memory pool
    defragment_memory();

    // Clean up thread-local pools
    for (auto& pool : thread_local_pools_) {
        std::lock_guard<std::mutex> lock(thread_local_mutexes_[&pool - &thread_local_pools_[0]]);
        pool.erase(std::remove(pool.begin(), pool.end(), nullptr), pool.end());
    }

    // Check GPU memory usage
    if (config_.pool_config.enable_gpu_memory) {
        size_t available_gpu = get_available_gpu_memory();
        if (available_gpu < config_.gpu_cache_size / 2) {
            logger.warn("⚠️ GPU memory low, cleaning up GPU cache");
            // Implement GPU memory cleanup
        }
    }

    logger.debug("✅ Memory optimization completed");
}

void MemoryOptimizationSystem::defragment_memory() {
    auto& logger = utils::Logger::instance();
    logger.debug("🔧 Defragmenting memory");

    // Consolidate free blocks
    free_blocks_.erase(std::remove(free_blocks_.begin(), free_blocks_.end(), nullptr), free_blocks_.end());

    // Reorder memory blocks for better locality
    std::sort(memory_blocks_.begin(), memory_blocks_.end(),
        [](const MemoryBlock& a, const MemoryBlock& b) {
            return a.in_use > b.in_use; // Used blocks first
        });

    // Calculate fragmentation ratio
    size_t total_free = 0;
    size_t largest_free = 0;
    for (auto* ptr : free_blocks_) {
        if (ptr) {
            size_t size = config_.pool_config.block_size;
            total_free += size;
            largest_free = std::max(largest_free, size);
        }
    }

    stats_.fragmentation_ratio = total_free > 0 ?
        1.0 - (static_cast<double>(largest_free) / total_free) : 0.0;

    logger.debug("Fragmentation ratio: " + std::to_string(stats_.fragmentation_ratio * 100.0) + "%");
}

// =============================================================================
// GPU Memory Management
// =============================================================================

bool MemoryOptimizationSystem::allocate_gpu_memory(size_t size, void** gpu_ptr) {
    if (!config_.pool_config.enable_gpu_memory || !is_gpu_available()) {
        return false;
    }

    std::lock_guard<std::mutex> lock(memory_mutex_);

    size_t available_gpu = get_available_gpu_memory();
    if (available_gpu < size) {
        auto& logger = utils::Logger::instance();
        logger.warn("⚠️ Insufficient GPU memory: requested " + format_memory_size(size) +
                    ", available " + format_memory_size(available_gpu));
        return false;
    }

    // Simulate GPU allocation (in real implementation, use CUDA/OpenCL)
    *gpu_ptr = new uint8_t[size];
    if (*gpu_ptr) {
        gpu_allocations_.emplace_back(*gpu_ptr, size);
        gpu_memory_map_[*gpu_ptr] = size;
        stats_.gpu_memory_used += size;

        log_memory_event("gpu_allocated", size);
        return true;
    }

    return false;
}

bool MemoryOptimizationSystem::deallocate_gpu_memory(void* gpu_ptr) {
    if (!gpu_ptr) return true;

    std::lock_guard<std::mutex> lock(memory_mutex_);

    auto it = gpu_memory_map_.find(gpu_ptr);
    if (it != gpu_memory_map_.end()) {
        size_t size = it->second;
        gpu_memory_map_.erase(it);

        // Remove from allocations list
        gpu_allocations_.erase(
            std::remove_if(gpu_allocations_.begin(), gpu_allocations_.end(),
                [gpu_ptr](const auto& pair) { return pair.first == gpu_ptr; }),
            gpu_allocations_.end()
        );

        delete[] static_cast<uint8_t*>(gpu_ptr);
        stats_.gpu_memory_used -= size;

        log_memory_event("gpu_deallocated", size);
        return true;
    }

    return false;
}

bool MemoryOptimizationSystem::copy_to_gpu(const void* host_ptr, void* gpu_ptr, size_t size) {
    if (!host_ptr || !gpu_ptr) return false;

    // Simulate GPU copy (in real implementation, use CUDA/OpenCL)
    std::memcpy(gpu_ptr, host_ptr, size);
    return true;
}

bool MemoryOptimizationSystem::copy_from_gpu(const void* gpu_ptr, void* host_ptr, size_t size) {
    if (!gpu_ptr || !host_ptr) return false;

    // Simulate GPU copy (in real implementation, use CUDA/OpenCL)
    std::memcpy(host_ptr, gpu_ptr, size);
    return true;
}

// =============================================================================
// Specialized Geometry Operations
// =============================================================================

void* MemoryOptimizationSystem::allocate_triangles(size_t count) {
    size_t size = count * sizeof(geometry::Triangle);
    return allocate(size, "triangles");
}

void* MemoryOptimizationSystem::allocate_vertices(size_t count) {
    size_t size = count * sizeof(geometry::Point3D);
    return allocate(size, "vertices");
}

void* MemoryOptimizationSystem::allocate_polygons(size_t count) {
    size_t size = count * sizeof(geometry::Polygon);
    return allocate(size, "polygons");
}

void MemoryOptimizationSystem::deallocate_geometry(void* ptr) {
    deallocate(ptr);
}

// =============================================================================
// Batch Operations
// =============================================================================

std::vector<void*> MemoryOptimizationSystem::batch_allocate(const std::vector<size_t>& sizes, const std::string& tag) {
    std::vector<void*> ptrs;
    ptrs.reserve(sizes.size());

    for (size_t size : sizes) {
        void* ptr = allocate(size, tag + "_batch");
        if (ptr) {
            ptrs.push_back(ptr);
        } else {
            // Clean up already allocated memory
            for (void* allocated_ptr : ptrs) {
                deallocate(allocated_ptr);
            }
            ptrs.clear();
            break;
        }
    }

    return ptrs;
}

void MemoryOptimizationSystem::batch_deallocate(const std::vector<void*>& ptrs) {
    for (void* ptr : ptrs) {
        deallocate(ptr);
    }
}

// =============================================================================
// Analysis and Statistics
// =============================================================================

double MemoryOptimizationSystem::get_memory_efficiency() const {
    MemoryStats stats = get_memory_stats();
    if (stats.total_allocated == 0) return 0.0;

    double efficiency = 1.0 - (stats.fragmentation_ratio * 0.5);
    efficiency *= (static_cast<double>(stats.pool_hits) / (stats.pool_hits + stats.pool_misses + 1));
    efficiency *= (static_cast<double>(stats.cache_hits) / (stats.cache_hits + stats.cache_misses + 1));

    return std::max(0.0, std::min(1.0, efficiency));
}

double MemoryOptimizationSystem::get_fragmentation_ratio() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_.fragmentation_ratio;
}

std::vector<std::string> MemoryOptimizationSystem::get_memory_hotspots() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    std::map<std::string, size_t> tag_counts;
    for (const auto& block : memory_blocks_) {
        if (block.in_use && !block.allocation_tag.empty()) {
            tag_counts[block.allocation_tag]++;
        }
    }

    std::vector<std::string> hotspots;
    for (const auto& [tag, count] : tag_counts) {
        if (count > 10) { // Threshold for hotspot detection
            hotspots.push_back(tag + " (" + std::to_string(count) + " allocations)");
        }
    }

    std::sort(hotspots.begin(), hotspots.end(),
        [](const std::string& a, const std::string& b) {
            // Extract count for comparison
            size_t count_a = std::stoul(a.substr(a.find_last_of('(') + 1));
            size_t count_b = std::stoul(b.substr(b.find_last_of('(') + 1));
            return count_a > count_b;
        });

    return hotspots;
}

double MemoryOptimizationSystem::get_cache_hit_ratio() const {
    MemoryStats stats = get_memory_stats();
    return (stats.cache_hits + stats.cache_misses) > 0 ?
        static_cast<double>(stats.cache_hits) / (stats.cache_hits + stats.cache_misses) : 0.0;
}

std::vector<std::string> MemoryOptimizationSystem::get_top_cache_entries(size_t count) const {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    std::vector<std::pair<std::string, CacheEntry>> entries(cache_.begin(), cache_.end());

    std::sort(entries.begin(), entries.end(),
        [](const auto& a, const auto& b) {
            return a.second.access_count > b.second.access_count;
        });

    std::vector<std::string> result;
    for (size_t i = 0; i < std::min(count, entries.size()); ++i) {
        const auto& entry = entries[i];
        result.push_back(entry.first + " (accesses: " + std::to_string(entry.second.access_count) +
                         ", size: " + format_memory_size(entry.second.memory_size) + ")");
    }

    return result;
}

// =============================================================================
// Background Operations
// =============================================================================

void MemoryOptimizationSystem::start_background_optimization() {
    if (optimization_running_) return;

    optimization_running_ = true;
    optimization_thread_ = std::thread(&MemoryOptimizationSystem::optimization_loop, this);

    auto& logger = utils::Logger::instance();
    logger.info("🔄 Background optimization started");
}

void MemoryOptimizationSystem::stop_background_optimization() {
    if (!optimization_running_) return;

    optimization_running_ = false;
    if (optimization_thread_.joinable()) {
        optimization_thread_.join();
    }

    auto& logger = utils::Logger::instance();
    logger.info("⏹️ Background optimization stopped");
}

void MemoryOptimizationSystem::set_optimization_callback(std::function<void(const MemoryStats&)> callback) {
    optimization_callback_ = callback;
}

// =============================================================================
// Private Implementation Methods
// =============================================================================

void MemoryOptimizationSystem::initialize_memory_pool() {
    auto& logger = utils::Logger::instance();

    // Initialize main memory pool
    size_t initial_blocks = config_.pool_config.initial_pool_size / config_.pool_config.block_size;
    memory_blocks_.reserve(initial_blocks);
    free_blocks_.reserve(initial_blocks);

    for (size_t i = 0; i < initial_blocks; ++i) {
        void* block = new uint8_t[config_.pool_config.block_size];
        memory_blocks_.emplace_back(block, config_.pool_config.block_size, "initial_pool");
        free_blocks_.push_back(block);
    }

    // Initialize thread-local pools
    size_t num_threads = std::thread::hardware_concurrency();
    thread_local_pools_.resize(num_threads);
    thread_local_mutexes_.resize(num_threads);

    for (auto& pool : thread_local_pools_) {
        size_t local_size = config_.pool_config.block_size * 4; // 4 blocks per thread
        pool.reserve(local_size);
    }

    logger.info("🏊 Memory pool initialized with " + std::to_string(initial_blocks) + " blocks");
}

void MemoryOptimizationSystem::cleanup_memory_pool() {
    auto& logger = utils::Logger::instance();

    // Cleanup main pool
    for (auto& block : memory_blocks_) {
        if (block.ptr) {
            delete[] static_cast<uint8_t*>(block.ptr);
        }
    }
    memory_blocks_.clear();
    free_blocks_.clear();
    allocated_blocks_.clear();

    // Cleanup thread-local pools
    for (auto& pool : thread_local_pools_) {
        for (void* ptr : pool) {
            if (ptr) {
                delete[] static_cast<uint8_t*>(ptr);
            }
        }
        pool.clear();
    }

    logger.info("🧹 Memory pool cleanup completed");
}

void MemoryOptimizationSystem::initialize_cache() {
    auto& logger = utils::Logger::instance();
    cache_.reserve(config_.cache_entry_limit);
    cache_lru_list_.reserve(config_.cache_entry_limit);
    logger.info("💾 Cache initialized with " + format_memory_size(config_.max_cache_size));
}

void MemoryOptimizationSystem::cleanup_cache() {
    auto& logger = utils::Logger::instance();
    cache_clear();
    logger.info("🧹 Cache cleanup completed");
}

void MemoryOptimizationSystem::initialize_gpu_memory() {
    auto& logger = utils::Logger::instance();
    if (is_gpu_available()) {
        logger.info("🎮 GPU memory initialized with " + format_memory_size(config_.max_gpu_memory));
    } else {
        logger.warn("⚠️ GPU not available, disabling GPU memory features");
        config_.pool_config.enable_gpu_memory = false;
    }
}

void MemoryOptimizationSystem::cleanup_gpu_memory() {
    auto& logger = utils::Logger::instance();

    // Cleanup GPU allocations
    for (auto& [ptr, size] : gpu_allocations_) {
        delete[] static_cast<uint8_t*>(ptr);
    }
    gpu_allocations_.clear();
    gpu_memory_map_.clear();

    logger.info("🧹 GPU memory cleanup completed");
}

void* MemoryOptimizationSystem::allocate_from_pool(size_t size, const std::string& tag) {
    if (free_blocks_.empty()) {
        if (config_.pool_config.enable_auto_growth) {
            expand_pool(config_.pool_config.initial_pool_size);
        } else {
            return nullptr;
        }
    }

    void* ptr = free_blocks_.back();
    free_blocks_.pop_back();

    // Update block info
    for (auto& block : memory_blocks_) {
        if (block.ptr == ptr) {
            block.in_use = true;
            block.allocation_tag = tag;
            block.allocated_time = std::chrono::steady_clock::now();
            break;
        }
    }

    return ptr;
}

void MemoryOptimizationSystem::return_to_pool(void* ptr, size_t size) {
    if (memory_blocks_.size() < config_.pool_config.max_pool_size / config_.pool_config.block_size) {
        free_blocks_.push_back(ptr);

        // Update block info
        for (auto& block : memory_blocks_) {
            if (block.ptr == ptr) {
                block.in_use = false;
                break;
            }
        }
    } else {
        // Pool full, deallocate directly
        delete[] static_cast<uint8_t*>(ptr);
    }
}

void MemoryOptimizationSystem::expand_pool(size_t additional_size) {
    size_t additional_blocks = additional_size / config_.pool_config.block_size;
    size_t current_size = memory_blocks_.size() * config_.pool_config.block_size;

    if (current_size + additional_size > config_.pool_config.max_pool_size) {
        additional_blocks = (config_.pool_config.max_pool_size - current_size) / config_.pool_config.block_size;
    }

    for (size_t i = 0; i < additional_blocks; ++i) {
        void* block = new uint8_t[config_.pool_config.block_size];
        memory_blocks_.emplace_back(block, config_.pool_config.block_size, "expanded_pool");
        free_blocks_.push_back(block);
    }

    auto& logger = utils::Logger::instance();
    logger.debug("🔧 Memory pool expanded by " + format_memory_size(additional_blocks * config_.pool_config.block_size));
}

void* MemoryOptimizationSystem::allocate_fallback(size_t size, const std::string& tag) {
    void* ptr = new uint8_t[size];
    if (ptr) {
        memory_blocks_.emplace_back(ptr, size, tag);
    }
    return ptr;
}

void MemoryOptimizationSystem::start_monitoring() {
    if (stop_monitoring_) return;

    stop_monitoring_ = false;
    monitoring_thread_ = std::thread(&MemoryOptimizationSystem::monitoring_loop, this);

    auto& logger = utils::Logger::instance();
    logger.info("📊 Memory monitoring started");
}

void MemoryOptimizationSystem::stop_monitoring() {
    if (!stop_monitoring_) {
        stop_monitoring_ = true;
        if (monitoring_thread_.joinable()) {
            monitoring_thread_.join();
        }
    }
}

void MemoryOptimizationSystem::monitoring_loop() {
    auto& logger = utils::Logger::instance();

    while (!stop_monitoring_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(config_.monitoring_interval_ms));

        MemoryStats current_stats = get_memory_stats();
        double memory_pressure = calculate_memory_pressure();

        // Check memory thresholds
        if (memory_pressure > config_.memory_critical_threshold) {
            logger.error("❌ CRITICAL: Memory usage at " + std::to_string(memory_pressure * 100.0) + "%");
            optimize_memory_usage();
        } else if (memory_pressure > config_.memory_warning_threshold) {
            logger.warn("⚠️ WARNING: Memory usage at " + std::to_string(memory_pressure * 100.0) + "%");
        }

        // Log statistics periodically
        if (current_stats.allocation_count % 100 == 0) {
            logger.debug("📊 Memory stats: " + format_memory_size(current_stats.current_usage) +
                        " used, " + std::to_string(current_stats.pool_hits) + " pool hits, " +
                        std::to_string(current_stats.cache_hits) + " cache hits");
        }

        // Call optimization callback if set
        if (optimization_callback_) {
            optimization_callback_(current_stats);
        }
    }
}

void MemoryOptimizationSystem::optimization_loop() {
    auto& logger = utils::Logger::instance();

    while (optimization_running_) {
        std::this_thread::sleep_for(std::chrono::seconds(10)); // Optimize every 10 seconds

        if (should_optimize_memory()) {
            logger.debug("🔧 Running background optimization");
            optimize_memory_usage();
        }
    }
}

bool MemoryOptimizationSystem::is_gpu_available() const {
    // Simulate GPU availability check
    // In real implementation, check for CUDA/OpenCL availability
    return true;
}

size_t MemoryOptimizationSystem::get_available_gpu_memory() const {
    // Simulate available GPU memory
    // In real implementation, query actual GPU memory
    return config_.max_gpu_memory - stats_.gpu_memory_used;
}

size_t MemoryOptimizationSystem::calculate_optimal_block_size(size_t requested_size) const {
    size_t optimal_size = config_.pool_config.block_size;

    // Find the smallest block size that can accommodate the request
    while (optimal_size < requested_size && optimal_size < config_.pool_config.max_pool_size) {
        optimal_size *= 2;
    }

    return optimal_size;
}

double MemoryOptimizationSystem::calculate_memory_pressure() const {
    MemoryStats stats = get_memory_stats();
    size_t total_memory = config_.pool_config.max_pool_size + config_.max_cache_size;

    return total_memory > 0 ? static_cast<double>(stats.current_usage) / total_memory : 0.0;
}

bool MemoryOptimizationSystem::should_optimize_memory() const {
    double memory_pressure = calculate_memory_pressure();
    double fragmentation = get_fragmentation_ratio();

    return memory_pressure > 0.7 || fragmentation > 0.3;
}

void MemoryOptimizationSystem::log_memory_event(const std::string& event, size_t size) {
    auto& logger = utils::Logger::instance();
    logger.debug("💾 " + event + (size > 0 ? " (" + format_memory_size(size) + ")" : ""));
}

// =============================================================================
// Configuration Methods
// =============================================================================

void MemoryOptimizationSystem::set_config(const MemoryOptimizationConfig& config) {
    config_ = config;
}

const MemoryOptimizationConfig& MemoryOptimizationSystem::get_config() const {
    return config_;
}

void MemoryOptimizationSystem::set_memory_limit(size_t max_memory) {
    config_.pool_config.max_pool_size = max_memory;
}

size_t MemoryOptimizationSystem::get_memory_limit() const {
    return config_.pool_config.max_pool_size;
}

// =============================================================================
// Factory Functions
// =============================================================================

MemoryOptimizationConfig create_default_memory_config() {
    MemoryOptimizationConfig config;
    return config;
}

MemoryOptimizationConfig create_low_memory_config() {
    MemoryOptimizationConfig config;
    config.pool_config.initial_pool_size = 512 * 1024;  // 512KB
    config.pool_config.max_pool_size = 10 * 1024 * 1024;  // 10MB
    config.max_cache_size = 5 * 1024 * 1024;  // 5MB
    config.streaming_chunk_size = 1 * 1024 * 1024;  // 1MB
    config.max_concurrent_streams = 2;
    return config;
}

MemoryOptimizationConfig create_high_performance_config() {
    MemoryOptimizationConfig config;
    config.pool_config.initial_pool_size = 10 * 1024 * 1024;  // 10MB
    config.pool_config.max_pool_size = 500 * 1024 * 1024;  // 500MB
    config.max_cache_size = 100 * 1024 * 1024;  // 100MB
    config.streaming_chunk_size = 50 * 1024 * 1024;  // 50MB
    config.max_concurrent_streams = 8;
    config.pool_config.enable_gpu_memory = true;
    config.max_gpu_memory = 2 * 1024 * 1024 * 1024;  // 2GB
    return config;
}

MemoryOptimizationConfig create_gpu_optimized_config() {
    MemoryOptimizationConfig config;
    config.pool_config.initial_pool_size = 50 * 1024 * 1024;  // 50MB
    config.pool_config.max_pool_size = 200 * 1024 * 1024;  // 200MB
    config.max_cache_size = 200 * 1024 * 1024;  // 200MB
    config.streaming_chunk_size = 100 * 1024 * 1024;  // 100MB
    config.max_concurrent_streams = 16;
    config.pool_config.enable_gpu_memory = true;
    config.max_gpu_memory = 4 * 1024 * 1024 * 1024;  // 4GB
    config.gpu_cache_size = 500 * 1024 * 1024;  // 500MB
    return config;
}

// =============================================================================
// Utility Functions
// =============================================================================

size_t estimate_mesh_memory_usage(const geometry::Mesh& mesh) {
    size_t triangle_size = mesh.triangles.size() * sizeof(geometry::Triangle);
    size_t vertex_size = 0; // Estimate unique vertices
    return triangle_size + vertex_size;
}

size_t estimate_layer_memory_usage(const std::vector<engine::SliceLayer>& layers) {
    size_t total_size = 0;
    for (const auto& layer : layers) {
        total_size += sizeof(engine::SliceLayer);
        total_size += layer.raw_contours.size() * sizeof(geometry::Polygon);
        total_size += layer.perimeters.size() * sizeof(geometry::Polygon);
        total_size += layer.infill_areas.size() * sizeof(geometry::Polygon);
        total_size += layer.support_areas.size() * sizeof(geometry::Polygon);
        total_size += layer.perimeter_toolpaths.size() * sizeof(geometry::ToolPath);
        total_size += layer.infill_toolpaths.size() * sizeof(geometry::ToolPath);
        total_size += layer.support_toolpaths.size() * sizeof(geometry::ToolPath);
    }
    return total_size;
}

size_t estimate_cache_memory_usage(size_t entry_count, size_t avg_entry_size) {
    return entry_count * avg_entry_size;
}

std::string format_memory_size(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    size_t unit_index = 0;
    double size = static_cast<double>(bytes);

    while (size >= 1024.0 && unit_index < 4) {
        size /= 1024.0;
        unit_index++;
    }

    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << size << " " << units[unit_index];
    return ss.str();
}

} // namespace memory
} // namespace turbo_snail