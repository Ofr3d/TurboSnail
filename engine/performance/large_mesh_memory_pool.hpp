/**
 * @file large_mesh_memory_pool.hpp
 * @brief Advanced Memory Pool Optimization for Large Meshes (100K+ triangles)
 *
 * High-performance memory management system specifically designed for large mesh processing.
 * Features tiered memory allocation, GPU-aware memory management, and intelligent
 * caching strategies optimized for 3D mesh operations.
 *
 * Key Features:
 * - Tiered memory allocation (small, medium, large blocks)
 * - GPU-aware memory management for CUDA/OpenCL integration
 * - Intelligent prefetching and caching strategies
 * - NUMA-aware allocation for multi-socket systems
 * - Adaptive block sizing based on mesh characteristics
 * - Memory compression for large datasets
 * - Thread-safe concurrent allocation
 * - Performance monitoring and optimization
 */

#pragma once

#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <chrono>
#include <CL/cl.h>

namespace turbo_snail {
namespace memory {

/**
 * @brief Memory block size categories for tiered allocation
 */
enum class MemoryBlockSize {
    SMALL = 64,        // 64 bytes - vertices, small arrays
    MEDIUM = 1024,     // 1KB - triangles, small meshes
    LARGE = 16384,     // 16KB - mesh chunks, medium meshes
    HUGE = 262144,     // 256KB - large mesh sections
    MASSIVE = 4194304  // 4MB - entire large meshes
};

/**
 * @brief Memory allocation strategies for large meshes
 */
enum class MeshAllocationStrategy {
    TIERED,           // Use tiered block allocation
    CONTIGUOUS,      // Single large contiguous block
    SPARSE,           // Sparse allocation for non-contiguous data
    GPU_AWARE,       // GPU/CPU shared memory
    COMPRESSED        // Compressed memory allocation
};

/**
 * @brief Memory region information for large mesh data
 */
struct LargeMeshMemoryRegion {
    void* cpu_ptr;
    void* gpu_ptr;        // GPU memory pointer (if applicable)
    size_t size;
    size_t actual_size;   // Actual allocated size (may be larger)
    MemoryBlockSize block_size;
    MeshAllocationStrategy strategy;
    bool is_gpu_mapped;
    bool is_compressed;
    double compression_ratio;
    int numa_node;
    std::string region_name;
    std::chrono::steady_clock::time_point allocation_time;
    std::chrono::steady_clock::time_point last_access;
    size_t access_count;
    bool is_pinned;
};

/**
 * @brief Performance metrics for large mesh memory pool
 */
struct LargeMeshMemoryMetrics {
    size_t total_regions_allocated;
    size_t total_bytes_allocated;
    size_t total_bytes_used;
    double allocation_time_ms;
    double average_allocation_latency_ms;
    size_t cache_hits;
    size_t cache_misses;
    double cache_hit_rate;
    size_t gpu_mapped_regions;
    size_t compressed_regions;
    double average_compression_ratio;
    double memory_efficiency;
    std::vector<double> allocation_latency_samples;
    std::vector<double> memory_usage_samples;
};

/**
 * @brief Advanced Memory Pool for Large Meshes (100K+ triangles)
 */
class LargeMeshMemoryPool {
public:
    /**
     * @brief Constructor
     * @param max_memory_mb Maximum memory pool size in MB
     * @param enable_gpu_mapping Enable GPU memory mapping
     * @param enable_compression Enable memory compression
     */
    explicit LargeMeshMemoryPool(size_t max_memory_mb = 2048,
                               bool enable_gpu_mapping = true,
                               bool enable_compression = true);

    /**
     * @brief Destructor
     */
    ~LargeMeshMemoryPool();

    /**
     * @brief Initialize the memory pool with OpenCL context
     * @param context OpenCL context
     * @param device OpenCL device
     * @param queue OpenCL command queue
     * @return true if initialization successful
     */
    bool initialize(cl_context context = nullptr, cl_device_id device = nullptr,
                   cl_command_queue queue = nullptr);

    /**
     * @brief Allocate memory for large mesh data
     * @param size Requested size in bytes
     * @param region_name Name/identifier for the region
     * @param strategy Allocation strategy
     * @return Pointer to allocated memory, or nullptr on failure
     */
    void* allocate_mesh_memory(size_t size, const std::string& region_name,
                             MeshAllocationStrategy strategy = MeshAllocationStrategy::TIERED);

    /**
     * @brief Deallocate mesh memory
     * @param ptr Pointer to memory to deallocate
     */
    void deallocate_mesh_memory(void* ptr);

    /**
     * @brief Resize allocated memory region
     * @param ptr Pointer to existing memory region
     * @param new_size New size requested
     * @return true if resize successful
     */
    bool resize_mesh_memory(void* ptr, size_t new_size);

    /**
     * @brief Get memory region information
     * @param ptr Pointer to memory region
     * @return Region information, or nullptr if not found
     */
    const LargeMeshMemoryRegion* get_region_info(void* ptr) const;

    /**
     * @brief Enable/disable GPU memory mapping
     * @param enable Whether to enable GPU mapping
     * @return true if successful
     */
    bool enable_gpu_memory_mapping(bool enable);

    /**
     * @brief Enable/disable memory compression
     * @param enable Whether to enable compression
     * @return true if successful
     */
    bool enable_memory_compression(bool enable);

    /**
     * @brief Enable/disable NUMA optimization
     * @param enable Whether to enable NUMA optimization
     * @return true if successful
     */
    bool enable_numa_optimization(bool enable);

    /**
     * @brief Prefetch memory region to GPU
     * @param ptr Pointer to memory region
     * @return true if prefetch successful
     */
    bool prefetch_to_gpu(void* ptr);

    /**
     * @brief Prefetch memory region to CPU
     * @param ptr Pointer to memory region
     * @return true if prefetch successful
     */
    bool prefetch_to_cpu(void* ptr);

    /**
     * @brief Compress memory region
     * @param ptr Pointer to memory region
     * @return true if compression successful
     */
    bool compress_memory_region(void* ptr);

    /**
     * @brief Decompress memory region
     * @param ptr Pointer to memory region
     * @return true if decompression successful
     */
    bool decompress_memory_region(void* ptr);

    /**
     * @brief Get optimal memory block size for requested size
     * @param requested_size Requested memory size
     * @return Optimal block size category
     */
    MemoryBlockSize get_optimal_block_size(size_t requested_size) const;

    /**
     * @brief Get memory pool statistics
     * @return Statistics string
     */
    std::string get_statistics() const;

    /**
     * @brief Get performance metrics
     * @return Reference to performance metrics
     */
    const LargeMeshMemoryMetrics& get_metrics() const { return metrics_; }

    /**
     * @brief Get total memory usage in MB
     * @return Memory usage in megabytes
     */
    double get_memory_usage_mb() const;

    /**
     * @brief Get memory efficiency (used/allocated ratio)
     * @return Memory efficiency percentage (0-100)
     */
    double get_memory_efficiency() const;

    /**
     * @brief Clear all allocated memory
     */
    void clear();

    /**
     * @brief Defragment memory pool
     * @return true if defragmentation successful
     */
    bool defragment();

    /**
     * @brief Optimize memory layout based on access patterns
     * @return true if optimization successful
     */
    bool optimize_memory_layout();

    /**
     * @brief Check if memory pool is initialized
     * @return true if initialized
     */
    bool is_initialized() const { return initialized_; }

private:
    // System state
    bool initialized_;
    bool gpu_mapping_enabled_;
    bool compression_enabled_;
    bool numa_optimization_enabled_;

    // OpenCL context
    cl_context context_;
    cl_device_id device_;
    cl_command_queue queue_;

    // Memory limits
    size_t max_memory_bytes_;
    size_t current_memory_usage_;
    size_t peak_memory_usage_;

    // Tiered memory pools
    std::unordered_map<MemoryBlockSize, std::vector<void*>> free_blocks_;
    std::unordered_map<MemoryBlockSize, size_t> block_sizes_;
    std::unordered_map<void*, LargeMeshMemoryRegion> active_regions_;

    // Memory management
    mutable std::mutex pool_mutex_;
    std::mutex gpu_mutex_;
    std::mutex compression_mutex_;

    // NUMA information
    std::vector<int> numa_nodes_;
    std::unordered_map<void*, int> pointer_numa_map_;

    // Performance metrics
    LargeMeshMemoryMetrics metrics_;
    std::thread monitoring_thread_;
    std::atomic<bool> shutdown_requested_;
    bool monitoring_enabled_;

    // Internal helper functions
    bool detect_system_capabilities();
    bool initialize_numa_topology();
    void* allocate_tiered_memory(size_t size, const std::string& region_name);
    void* allocate_contiguous_memory(size_t size, const std::string& region_name);
    void* allocate_gpu_aware_memory(size_t size, const std::string& region_name);
    bool deallocate_tiered_memory(void* ptr);
    bool deallocate_contiguous_memory(void* ptr);
    bool deallocate_gpu_aware_memory(void* ptr);

    // Memory block management
    void* allocate_block(MemoryBlockSize block_size);
    void deallocate_block(void* ptr, MemoryBlockSize block_size);
    void expand_block_pool(MemoryBlockSize block_size, size_t additional_blocks);

    // GPU memory management
    bool map_memory_to_gpu(void* cpu_ptr, void*& gpu_ptr, size_t size);
    bool unmap_memory_from_gpu(void* cpu_ptr);
    bool synchronize_gpu_memory(void* cpu_ptr, size_t size);

    // Compression management
    bool compress_region_data(LargeMeshMemoryRegion& region);
    bool decompress_region_data(LargeMeshMemoryRegion& region);
    double estimate_compression_ratio(const void* data, size_t size) const;

    // NUMA optimization
    bool bind_memory_to_numa_node(void* ptr, size_t size, int numa_node);
    int get_optimal_numa_node() const;

    // Performance monitoring
    void start_monitoring();
    void stop_monitoring();
    void monitoring_thread_function();
    void update_metrics(const LargeMeshMemoryRegion& region, bool is_allocation);
    void analyze_memory_patterns();

    // Memory optimization
    bool coalesce_fragments();
    bool relocate_hot_regions();
    bool balance_memory_load();

    // Utility functions
    MemoryBlockSize size_to_block_category(size_t size) const;
    size_t block_size_to_bytes(MemoryBlockSize block_size) const;
    std::string generate_region_id() const;
    void log_memory_operation(const std::string& operation, const LargeMeshMemoryRegion& region);
};

/**
 * @brief Smart pointer for large mesh memory with automatic management
 */
template<typename T>
class LargeMeshMemoryPtr {
public:
    explicit LargeMeshMemoryPtr(LargeMeshMemoryPool& pool, size_t count = 1)
        : pool_(pool), count_(count) {
        ptr_ = static_cast<T*>(pool_.allocate_mesh_memory(count * sizeof(T), "smart_ptr"));
    }

    ~LargeMeshMemoryPtr() {
        if (ptr_) {
            pool_.deallocate_mesh_memory(ptr_);
        }
    }

    // Move semantics
    LargeMeshMemoryPtr(LargeMeshMemoryPtr&& other) noexcept
        : pool_(other.pool_), ptr_(other.ptr_), count_(other.count_) {
        other.ptr_ = nullptr;
        other.count_ = 0;
    }

    LargeMeshMemoryPtr& operator=(LargeMeshMemoryPtr&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                pool_.deallocate_mesh_memory(ptr_);
            }
            pool_ = other.pool_;
            ptr_ = other.ptr_;
            count_ = other.count_;
            other.ptr_ = nullptr;
            other.count_ = 0;
        }
        return *this;
    }

    // Disable copying
    LargeMeshMemoryPtr(const LargeMeshMemoryPtr&) = delete;
    LargeMeshMemoryPtr& operator=(const LargeMeshMemoryPtr&) = delete;

    // Pointer operations
    T* operator->() { return ptr_; }
    const T* operator->() const { return ptr_; }
    T& operator*() { return *ptr_; }
    const T& operator*() const { return *ptr_; }

    T* get() { return ptr_; }
    const T* get() const { return ptr_; }

    T& operator[](size_t index) { return ptr_[index]; }
    const T& operator[](size_t index) const { return ptr_[index]; }

    size_t size() const { return count_; }
    bool is_valid() const { return ptr_ != nullptr; }

    // Memory management
    bool resize(size_t new_count) {
        if (pool_.resize_mesh_memory(ptr_, new_count * sizeof(T))) {
            count_ = new_count;
            return true;
        }
        return false;
    }

    const LargeMeshMemoryRegion* get_region_info() const {
        return pool_.get_region_info(ptr_);
    }

private:
    LargeMeshMemoryPool& pool_;
    T* ptr_;
    size_t count_;
};

/**
 * @brief Memory-optimized vector for large mesh data
 */
template<typename T>
class LargeMeshVector {
public:
    using iterator = T*;
    using const_iterator = const T*;

    explicit LargeMeshVector(LargeMeshMemoryPool& pool, size_t initial_capacity = 0)
        : pool_(pool), size_(0), capacity_(0), data_(nullptr) {
        if (initial_capacity > 0) {
            reserve(initial_capacity);
        }
    }

    ~LargeMeshVector() {
        if (data_) {
            pool_.deallocate_mesh_memory(data_);
        }
    }

    // Move semantics
    LargeMeshVector(LargeMeshVector&& other) noexcept
        : pool_(other.pool_), size_(other.size_), capacity_(other.capacity_), data_(other.data_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    LargeMeshVector& operator=(LargeMeshVector&& other) noexcept {
        if (this != &other) {
            if (data_) {
                pool_.deallocate_mesh_memory(data_);
            }
            pool_ = other.pool_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            data_ = other.data_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    // Disable copying
    LargeMeshVector(const LargeMeshVector&) = delete;
    LargeMeshVector& operator=(const LargeMeshVector&) = delete;

    // Vector operations
    void reserve(size_t new_capacity) {
        if (new_capacity <= capacity_) {
            return;
        }

        T* new_data = static_cast<T*>(pool_.allocate_mesh_memory(
            new_capacity * sizeof(T), "vector_reserve"));

        if (!new_data) {
            throw std::bad_alloc();
        }

        // Copy existing data
        if (data_ && size_ > 0) {
            memcpy(new_data, data_, size_ * sizeof(T));
        }

        // Free old memory
        if (data_) {
            pool_.deallocate_mesh_memory(data_);
        }

        data_ = new_data;
        capacity_ = new_capacity;
    }

    void resize(size_t new_size) {
        if (new_size > capacity_) {
            reserve(new_size);
        }
        size_ = new_size;
    }

    void push_back(const T& value) {
        if (size_ >= capacity_) {
            reserve(std::max(capacity_ * 2, size_t(1)));
        }
        data_[size_++] = value;
    }

    void push_back(T&& value) {
        if (size_ >= capacity_) {
            reserve(std::max(capacity_ * 2, size_t(1)));
        }
        data_[size_++] = std::move(value);
    }

    template<typename... Args>
    void emplace_back(Args&&... args) {
        if (size_ >= capacity_) {
            reserve(std::max(capacity_ * 2, size_t(1)));
        }
        new (&data_[size_++]) T(std::forward<Args>(args)...);
    }

    size_t size() const { return size_; }
    size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    T& at(size_t index) {
        if (index >= size_) {
            throw std::out_of_range("LargeMeshVector::at: index out of range");
        }
        return data_[index];
    }

    const T& at(size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("LargeMeshVector::at: index out of range");
        }
        return data_[index];
    }

    T& front() { return data_[0]; }
    const T& front() const { return data_[0]; }

    T& back() { return data_[size_ - 1]; }
    const T& back() const { return data_[size_ - 1]; }

    T* data() { return data_; }
    const T* data() const { return data_; }

    iterator begin() { return data_; }
    iterator end() { return data_ + size_; }
    const_iterator begin() const { return data_; }
    const_iterator end() const { return data_ + size_; }
    const_iterator cbegin() const { return data_; }
    const_iterator cend() const { return data_ + size_; }

    void clear() { size_ = 0; }
    void shrink_to_fit() {
        if (size_ < capacity_) {
            T* new_data = nullptr;
            if (size_ > 0) {
                new_data = static_cast<T*>(pool_.allocate_mesh_memory(
                    size_ * sizeof(T), "vector_shrink"));
                if (!new_data) {
                    return; // Failed to shrink, keep current allocation
                }
                memcpy(new_data, data_, size_ * sizeof(T));
            }

            if (data_) {
                pool_.deallocate_mesh_memory(data_);
            }

            data_ = new_data;
            capacity_ = size_;
        }
    }

    // Memory management
    const LargeMeshMemoryRegion* get_region_info() const {
        return pool_.get_region_info(data_);
    }

    bool prefetch_to_gpu() {
        return data_ && pool_.prefetch_to_gpu(data_);
    }

    bool prefetch_to_cpu() {
        return data_ && pool_.prefetch_to_cpu(data_);
    }

private:
    LargeMeshMemoryPool& pool_;
    size_t size_;
    size_t capacity_;
    T* data_;
};

/**
 * @brief Memory manager for large mesh operations
 */
class LargeMeshMemoryManager {
public:
    /**
     * @brief Get singleton instance
     * @return Reference to memory manager
     */
    static LargeMeshMemoryManager& get_instance();

    /**
     * @brief Initialize memory manager
     * @param max_memory_mb Maximum memory pool size
     * @param enable_gpu_mapping Enable GPU memory mapping
     * @param enable_compression Enable memory compression
     * @return true if initialization successful
     */
    bool initialize(size_t max_memory_mb = 2048, bool enable_gpu_mapping = true,
                  bool enable_compression = true);

    /**
     * @brief Initialize with OpenCL context
     * @param context OpenCL context
     * @param device OpenCL device
     * @param queue OpenCL command queue
     * @return true if initialization successful
     */
    bool initialize_with_opencl(cl_context context, cl_device_id device, cl_command_queue queue,
                                size_t max_memory_mb = 2048, bool enable_compression = true);

    /**
     * @brief Get memory pool instance
     * @return Reference to memory pool
     */
    LargeMeshMemoryPool& get_pool() { return *pool_; }

    /**
     * @brief Get combined statistics
     * @return Statistics string
     */
    std::string get_statistics() const;

    /**
     * @brief Get performance metrics
     * @return Reference to performance metrics
     */
    const LargeMeshMemoryMetrics& get_metrics() const;

    /**
     * @brief Optimize memory usage
     * @return true if optimization successful
     */
    bool optimize_memory_usage();

    /**
     * @brief Check if manager is initialized
     * @return true if initialized
     */
    bool is_initialized() const { return initialized_; }

private:
    LargeMeshMemoryManager();
    ~LargeMeshMemoryManager();

    std::unique_ptr<LargeMeshMemoryPool> pool_;
    bool initialized_;
    mutable std::mutex init_mutex_;

    // Delete copy constructor and assignment operator
    LargeMeshMemoryManager(const LargeMeshMemoryManager&) = delete;
    LargeMeshMemoryManager& operator=(const LargeMeshMemoryManager&) = delete;
};

} // namespace memory
} // namespace turbo_snail