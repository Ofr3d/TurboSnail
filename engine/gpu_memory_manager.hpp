/**
 * @file gpu_memory_manager.hpp
 * @brief GPU memory management and optimization system for TurboSnail
 *
 * Comprehensive memory management for GPU acceleration including:
 * - Memory pool allocation and deallocation
 * - Buffer management and optimization
 * - Memory leak detection and cleanup
 * - Performance-optimized memory strategies
 */

#pragma once

#include "gpu_slice_engine_integration.hpp"
#include "gpu_geometry_integration.hpp"
#include "../utils/logging.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <chrono>

namespace turbo_snail {
namespace gpu_memory {

/**
 * @brief Memory allocation strategies
 */
enum class MemoryStrategy {
    POOL,           // Pre-allocated memory pools
    DYNAMIC,        // Dynamic allocation/deallocation
    HYBRID,         // Hybrid pool + dynamic allocation
    CONSERVATIVE,   // Minimal memory usage
    AGGRESSIVE,      // Maximum performance
    ZERO_COPY,      // Zero-copy memory for CPU-GPU sharing
    PINNED,         // Pinned memory for fast transfers
    DEVICE_LOCAL,   // GPU-only memory for optimal performance
    HOST_VISIBLE,   // CPU-visible GPU memory
    STAGING,        // Staging memory for transfers
    SPARSE          // Sparse memory for large allocations
};

/**
 * @brief Memory buffer types
 */
enum class BufferType {
    VERTEX,         // Vertex data buffers
    INDEX,          // Index buffers
    MESH,           // Complete mesh data
    SLICE_DATA,     // Slicing layer data
    BVH_NODES,      // BVH acceleration structure
    QUERY_RESULTS,  // Query result buffers
    TEMPORARY,      // Temporary computation buffers
    CACHE           // Cached data buffers
};

/**
 * @brief Memory buffer information
 */
struct MemoryBuffer {
    void* device_ptr = nullptr;
    void* host_ptr = nullptr;
    size_t size_bytes = 0;
    BufferType type = BufferType::TEMPORARY;
    MemoryStrategy strategy = MemoryStrategy::DYNAMIC;
    std::string name;
    bool is_pooled = false;
    bool is_mapped = false;
    bool is_pinned = false;
    bool is_zero_copy = false;
    std::chrono::steady_clock::time_point last_access;
    uint32_t access_count = 0;
    bool is_locked = false;
    uint32_t gpu_device_id = 0;

    MemoryBuffer() = default;
    MemoryBuffer(void* ptr, size_t size, BufferType t, const std::string& n)
        : device_ptr(ptr), size_bytes(size), type(t), name(n),
          last_access(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Memory pool configuration
 */
struct MemoryPoolConfig {
    size_t initial_pool_size_mb = 512;      // Initial pool size in MB
    size_t max_pool_size_mb = 2048;         // Maximum pool size in MB
    size_t buffer_alignment = 256;          // Memory alignment in bytes
    bool enable_auto_growth = true;         // Allow pool to grow as needed
    double growth_factor = 1.5;             // Pool growth multiplier
    int max_pooled_buffers = 100;           // Maximum number of pooled buffers
    bool enable_defragmentation = true;     // Enable memory defragmentation
    double defragmentation_threshold = 0.8; // Trigger defrag at this usage

    MemoryPoolConfig() = default;
};

/**
 * @brief Memory statistics
 */
struct MemoryStats {
    size_t total_allocated_mb = 0;          // Total memory allocated
    size_t total_used_mb = 0;               // Currently used memory
    size_t peak_usage_mb = 0;               // Peak memory usage
    size_t pooled_memory_mb = 0;             // Memory in pools
    size_t cache_memory_mb = 0;              // Memory used for caching
    size_t active_buffers = 0;              // Number of active buffers
    size_t total_allocations = 0;           // Total allocations made
    size_t total_deallocations = 0;         // Total deallocations
    size_t failed_allocations = 0;          // Failed allocation attempts
    double allocation_efficiency = 1.0;     // Memory usage efficiency
    double fragmentation_ratio = 0.0;       // Memory fragmentation
    std::chrono::steady_clock::time_point last_update;

    MemoryStats() = default;
};

/**
 * @brief Memory allocation request
 */
struct AllocationRequest {
    size_t size_bytes = 0;
    BufferType type = BufferType::TEMPORARY;
    std::string name;
    bool prefer_pool = true;
    bool allow_fallback_to_cpu = true;
    uint32_t priority = 0;                  // Higher priority = less likely to be evicted

    AllocationRequest() = default;
    AllocationRequest(size_t size, BufferType t, const std::string& n, bool pool = true)
        : size_bytes(size), type(t), name(n), prefer_pool(pool) {}
};

/**
 * @brief Comprehensive GPU memory management system
 */
class GPUMemoryManager {
public:
    explicit GPUMemoryManager(const MemoryPoolConfig& config = MemoryPoolConfig());
    ~GPUMemoryManager();

    // Initialization and configuration
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Set memory strategy
    void set_memory_strategy(MemoryStrategy strategy);
    MemoryStrategy get_memory_strategy() const;

    // Memory allocation
    void* allocate(const AllocationRequest& request);
    void* allocate(size_t size_bytes, BufferType type = BufferType::TEMPORARY, const std::string& name = "");
    bool deallocate(void* ptr);
    bool deallocate(const std::string& buffer_name);

    // Buffer management
    MemoryBuffer* get_buffer(void* ptr);
    MemoryBuffer* get_buffer(const std::string& name);
    std::vector<MemoryBuffer*> get_buffers_by_type(BufferType type);

    // Buffer locking (prevent eviction)
    bool lock_buffer(void* ptr);
    bool unlock_buffer(void* ptr);
    bool is_buffer_locked(void* ptr) const;

    // Memory pool operations
    bool create_memory_pool(BufferType type, size_t initial_size_mb);
    bool resize_memory_pool(BufferType type, size_t new_size_mb);
    void destroy_memory_pool(BufferType type);
    size_t get_pool_size(BufferType type) const;
    size_t get_pool_free_space(BufferType type) const;

    // Cache management
    void* allocate_cache_buffer(size_t size, const std::string& key);
    bool release_cache_buffer(const std::string& key);
    void* get_cached_buffer(const std::string& key);
    void clear_cache();
    size_t get_cache_size() const;

    // Memory optimization
    void defragment_memory();
    void optimize_memory_usage();
    void cleanup_unused_memory();
    void evict_least_recently_used(size_t bytes_to_free = 0);

    // Statistics and monitoring
    const MemoryStats& get_memory_stats() const;
    void update_memory_stats();
    std::string generate_memory_report() const;
    size_t get_available_memory() const;
    size_t get_total_memory() const;
    double get_memory_usage_percentage() const;

    // Memory validation
    bool validate_memory_pointers() const;
    bool detect_memory_leaks();
    std::vector<std::string> get_memory_warnings() const;

    // Configuration
    void set_pool_config(const MemoryPoolConfig& config);
    const MemoryPoolConfig& get_pool_config() const;
    void reset_to_defaults();

    // Advanced features
    bool transfer_to_gpu(void* host_ptr, void* device_ptr, size_t size);
    bool transfer_from_gpu(void* device_ptr, void* host_ptr, size_t size);
    bool copy_gpu_to_gpu(void* src_ptr, void* dst_ptr, size_t size);

    // Zero-copy memory operations
    void* allocate_zero_copy(size_t size, const std::string& name = "");
    bool register_zero_copy_region(void* host_ptr, void* device_ptr, size_t size);
    bool unregister_zero_copy_region(void* ptr);
    void* map_zero_copy_region(void* ptr);
    bool unmap_zero_copy_region(void* ptr);

    // Pinned memory operations
    void* allocate_pinned_memory(size_t size, const std::string& name = "");
    bool pin_memory_region(void* ptr, size_t size);
    bool unpin_memory_region(void* ptr);
    bool is_memory_pinned(void* ptr) const;

    // Sparse memory operations
    void* allocate_sparse_memory(size_t total_size, size_t page_size);
    bool commit_sparse_pages(void* ptr, const std::vector<size_t>& page_indices);
    bool uncommit_sparse_pages(void* ptr, const std::vector<size_t>& page_indices);
    size_t get_sparse_page_size(void* ptr) const;

    // Multi-GPU memory operations
    bool allocate_memory_on_device(uint32_t device_id, size_t size, void** ptr);
    bool copy_between_devices(void* src_ptr, uint32_t src_device, void* dst_ptr, uint32_t dst_device, size_t size);
    bool create_shared_memory(void* ptr, uint32_t* shared_handle);
    bool open_shared_memory(uint32_t shared_handle, void** ptr);

    // Memory synchronization
    bool synchronize_memory(void* ptr);
    bool flush_memory_writes(void* ptr);
    bool invalidate_memory_cache(void* ptr);

    // Async operations
    bool allocate_async(const AllocationRequest& request, std::function<void(void*, bool)> callback);
    bool deallocate_async(void* ptr, std::function<void(bool)> callback);

    struct AsyncTransfer {
        std::function<void()> completion_callback;
        std::atomic<bool> is_complete{false};
        std::atomic<bool> is_failed{false};
        std::string error_message;
        std::chrono::steady_clock::time_point start_time;
        double duration_ms = 0.0;
    };

    AsyncTransfer* transfer_to_gpu_async(void* host_ptr, void* device_ptr, size_t size,
                                        std::function<void()> callback = nullptr);
    AsyncTransfer* transfer_from_gpu_async(void* device_ptr, void* host_ptr, size_t size,
                                          std::function<void()> callback = nullptr);
    bool wait_for_async_transfer(AsyncTransfer* transfer, uint32_t timeout_ms = 5000);
    void cancel_async_transfer(AsyncTransfer* transfer);

private:
    // Core memory management
    void* allocate_from_pool(const AllocationRequest& request);
    void* allocate_dynamic(const AllocationRequest& request);
    bool deallocate_from_pool(void* ptr);
    bool deallocate_dynamic(void* ptr);

    // Memory pool management
    struct MemoryPool {
        std::vector<void*> free_blocks;
        std::vector<size_t> block_sizes;
        size_t total_size = 0;
        size_t used_size = 0;
        BufferType type;
        std::vector<MemoryBuffer*> allocated_buffers;
    };

    std::unordered_map<BufferType, MemoryPool> memory_pools_;
    mutable std::mutex pool_mutex_;

    // Buffer tracking
    std::unordered_map<void*, MemoryBuffer> active_buffers_;
    std::unordered_map<std::string, void*> named_buffers_;
    mutable std::mutex buffer_mutex_;

    // Cache system
    struct CacheEntry {
        void* buffer = nullptr;
        size_t size = 0;
        std::chrono::steady_clock::time_point last_access;
        uint32_t access_count = 0;
    };

    std::unordered_map<std::string, CacheEntry> cache_entries_;
    mutable std::mutex cache_mutex_;
    size_t total_cache_size_ = 0;
    size_t max_cache_size_ = 512 * 1024 * 1024; // 512MB default

    // Memory strategy and configuration
    MemoryStrategy strategy_ = MemoryStrategy::HYBRID;
    MemoryPoolConfig pool_config_;
    bool initialized_ = false;

    // GPU-specific memory operations
    bool gpu_allocate_memory(void** ptr, size_t size);
    bool gpu_free_memory(void* ptr);
    bool gpu_memory_copy(void* dst, const void* src, size_t size);
    size_t get_total_gpu_memory() const;
    size_t get_available_gpu_memory() const;

    // Memory optimization
    void perform_defragmentation();
    void optimize_pool_layout();
    void merge_adjacent_blocks();
    void split_large_blocks();

    // Statistics and monitoring
    mutable MemoryStats memory_stats_;
    mutable std::mutex stats_mutex_;
    void update_allocation_stats(size_t size, bool allocated);
    void update_peak_usage();

    // Memory validation
    bool is_valid_pointer(void* ptr) const;
    bool is_pointer_in_pool(void* ptr) const;
    void check_memory_corruption() const;

    // Async operation management
    struct AsyncOperation {
        enum class Type { ALLOCATE, DEALLOCATE };
        Type operation_type;
        AllocationRequest request;
        void* pointer = nullptr;
        std::function<void(void*, bool)> callback;
    };

    std::vector<AsyncOperation> async_queue_;
    mutable std::mutex async_mutex_;
    void process_async_queue();

    // Utility functions
    size_t align_size(size_t size) const;
    BufferType determine_optimal_pool_type(const AllocationRequest& request) const;
    bool should_use_pool_for_allocation(const AllocationRequest& request) const;
    std::string buffer_type_to_string(BufferType type) const;
    void log_memory_operation(const std::string& operation, size_t size, BufferType type);

    // Error handling and recovery
    void handle_allocation_failure(const AllocationRequest& request);
    bool attempt_memory_recovery(size_t required_size);
    void log_memory_error(const std::string& error_message) const;
};

/**
 * @brief Scoped memory allocation helper
 */
class ScopedMemoryAllocation {
public:
    ScopedMemoryAllocation(GPUMemoryManager& manager, const AllocationRequest& request);
    ScopedMemoryAllocation(GPUMemoryManager& manager, size_t size, BufferType type = BufferType::TEMPORARY);
    ~ScopedMemoryAllocation();

    void* get() const;
    void* release();

private:
    GPUMemoryManager& manager_;
    void* ptr_ = nullptr;
    bool released_ = false;
};

/**
 * @brief Memory buffer wrapper with automatic management
 */
class ManagedMemoryBuffer {
public:
    ManagedMemoryBuffer(GPUMemoryManager& manager, const AllocationRequest& request);
    ~ManagedMemoryBuffer();

    void* get() const;
    size_t get_size() const;
    BufferType get_type() const;
    bool is_valid() const;

    // Prevent copying
    ManagedMemoryBuffer(const ManagedMemoryBuffer&) = delete;
    ManagedMemoryBuffer& operator=(const ManagedMemoryBuffer&) = delete;

    // Allow moving
    ManagedMemoryBuffer(ManagedMemoryBuffer&& other) noexcept;
    ManagedMemoryBuffer& operator=(ManagedMemoryBuffer&& other) noexcept;

private:
    GPUMemoryManager& manager_;
    void* ptr_ = nullptr;
    size_t size_ = 0;
    BufferType type_ = BufferType::TEMPORARY;
    std::string name_;
};

/**
 * @brief Factory functions for common memory configurations
 */
MemoryPoolConfig create_conservative_memory_config();
MemoryPoolConfig create_balanced_memory_config();
MemoryPoolConfig create_aggressive_memory_config();
MemoryPoolConfig create_memory_optimized_config();

/**
 * @brief Memory management utility functions
 */
namespace memory_utils {

// Memory size calculations
size_t calculate_mesh_memory_requirements(const geometry::Mesh& mesh);
size_t calculate_bvh_memory_requirements(size_t triangle_count);
size_t estimate_slicing_memory_requirements(const config::PrintConfig& config);
size_t calculate_optimal_batch_size(size_t available_memory, size_t per_item_memory);

// Memory optimization
std::vector<size_t> find_optimal_memory_partitions(size_t total_memory, const std::vector<size_t>& requirements);
std::string format_memory_size(size_t bytes);
std::vector<std::string> analyze_memory_efficiency(const GPUMemoryManager& manager);
bool is_memory_usage_optimal(const GPUMemoryManager& manager);

// Memory debugging
void dump_memory_state(const GPUMemoryManager& manager);
bool validate_memory_layout(const GPUMemoryManager& manager);
std::string generate_memory_map(const GPUMemoryManager& manager);

} // namespace memory_utils

/**
 * @brief Global memory manager instance
 */
extern GPUMemoryManager* g_gpu_memory_manager;

/**
 * @brief Convenience functions for global memory management
 */
void initialize_global_memory_manager(const MemoryPoolConfig& config = MemoryPoolConfig());
void shutdown_global_memory_manager();
GPUMemoryManager& get_memory_manager();

} // namespace gpu_memory
} // namespace turbo_snail

/**
 * @brief Convenience macros for memory management
 */
#define GPU_ALLOCATE(manager, size, type, name) \
    manager.allocate(size, type, name)

#define GPU_DEALLOCATE(manager, ptr) \
    manager.deallocate(ptr)

#define SCOPED_GPU_ALLOC(manager, size, type) \
    ScopedMemoryAllocation _scoped_alloc_##__LINE__(manager, size, type)

#define MANAGED_GPU_BUFFER(manager, request) \
    ManagedMemoryBuffer _managed_buffer_##__LINE__(manager, request)