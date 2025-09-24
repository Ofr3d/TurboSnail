/**
 * @file gpu_data_transfer_optimizer.hpp
 * @brief GPU-CPU Data Transfer Optimization with Asynchronous Pipelines
 *
 * Implements asynchronous GPU-CPU data transfer optimization to reduce transfer
 * overhead and improve GPU utilization. Uses double buffering and pipelined
 * transfers for maximum throughput.
 *
 * Key Features:
 * - Asynchronous GPU-CPU data transfers
 * - Double buffering for overlapping computation and transfer
 * - Transfer queue management and scheduling
 * - Memory mapping for zero-copy transfers when possible
 * - GPU utilization >80% through better kernel usage
 */

#pragma once

#include "../slicing/mesh_plane_intersection.hpp"
#include "../performance/memory_pool_optimization.hpp"
#include <vector>
#include <memory>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <thread>
#include <future>

#ifdef _WIN32
#include <windows.h>
#endif

// OpenCL headers (if available)
#ifdef __APPLE__
#include <OpenCL/cl.h>
#else
#include <CL/cl.h>
#endif

namespace turbo_snail {
namespace gpu {

/**
 * @brief GPU buffer type
 */
enum class GPUBufferType {
    READ_ONLY,      // Host to device transfer
    WRITE_ONLY,     // Device to host transfer
    READ_WRITE      // Bidirectional transfer
};

/**
 * @brief Transfer priority levels
 */
enum class TransferPriority {
    HIGH,           // Immediate processing required
    NORMAL,         // Standard processing
    LOW             // Background processing
};

/**
 * @brief Transfer operation metadata
 */
struct TransferOperation {
    void* host_ptr;
    void* device_ptr;
    size_t size_bytes;
    GPUBufferType buffer_type;
    TransferPriority priority;
    std::string operation_name;
    std::chrono::steady_clock::time_point submit_time;
    std::function<void()> completion_callback;
    cl_event cl_event; // OpenCL event for synchronization

    TransferOperation() : host_ptr(nullptr), device_ptr(nullptr), size_bytes(0),
                         buffer_type(GPUBufferType::READ_WRITE), priority(TransferPriority::NORMAL),
                         submit_time(std::chrono::steady_clock::now()), completion_callback(nullptr),
                         cl_event(nullptr) {}
};

/**
 * @brief GPU buffer management
 */
class GPUBuffer {
public:
    /**
     * @brief Constructor
     * @param size Buffer size in bytes
     * @param buffer_type Buffer type
     * @param cl_context OpenCL context
     */
    GPUBuffer(size_t size, GPUBufferType buffer_type, cl_context cl_context);

    /**
     * @brief Destructor
     */
    ~GPUBuffer();

    /**
     * @brief Get buffer size
     * @return Buffer size in bytes
     */
    size_t get_size() const { return size_; }

    /**
     * @brief Get buffer type
     * @return Buffer type
     */
    GPUBufferType get_type() const { return buffer_type_; }

    /**
     * @brief Get OpenCL memory object
     * @return OpenCL memory object
     */
    cl_mem get_cl_mem() const { return cl_mem_; }

    /**
     * @brief Check if buffer is valid
     * @return true if buffer is valid
     */
    bool is_valid() const { return cl_mem_ != nullptr; }

    /**
     * @brief Get host mapped pointer (if mapped)
     * @return Host pointer or nullptr
     */
    void* get_mapped_ptr() const { return mapped_ptr_; }

private:
    size_t size_;
    GPUBufferType buffer_type_;
    cl_mem cl_mem_;
    void* mapped_ptr_;
    cl_context cl_context_;
};

/**
 * @brief Transfer statistics
 */
struct TransferStatistics {
    size_t total_transfers;
    size_t total_bytes_transferred;
    double average_transfer_time_ms;
    double max_transfer_time_ms;
    double min_transfer_time_ms;
    size_t cache_hits;
    size_t cache_misses;
    size_t asynchronous_transfers;
    size_t synchronous_transfers;

    TransferStatistics() : total_transfers(0), total_bytes_transferred(0),
                          average_transfer_time_ms(0.0), max_transfer_time_ms(0.0),
                          min_transfer_time_ms(0.0), cache_hits(0), cache_misses(0),
                          asynchronous_transfers(0), synchronous_transfers(0) {}
};

/**
 * @brief GPU-CPU Data Transfer Optimizer
 *
 * Implements asynchronous data transfer optimization with double buffering
 * and intelligent transfer scheduling for maximum GPU utilization.
 */
class GPUDataTransferOptimizer {
public:
    /**
     * @brief Constructor
     */
    GPUDataTransferOptimizer();

    /**
     * @brief Destructor
     */
    ~GPUDataTransferOptimizer();

    /**
     * @brief Initialize transfer optimizer
     * @param cl_context OpenCL context
     * @param cl_device OpenCL device
     * @param cl_command_queue OpenCL command queue
     * @return true if initialization successful
     */
    bool initialize(cl_context cl_context, cl_device_id cl_device, cl_command_queue cl_command_queue);

    /**
     * @brief Shutdown transfer optimizer
     */
    void shutdown();

    /**
     * @brief Create GPU buffer
     * @param size Buffer size in bytes
     * @param buffer_type Buffer type
     * @return Shared pointer to GPU buffer
     */
    std::shared_ptr<GPUBuffer> create_buffer(size_t size, GPUBufferType buffer_type);

    /**
     * @brief Asynchronous host to device transfer
     * @param host_ptr Host data pointer
     * @param device_buffer Device buffer
     * @param size Size in bytes
     * @param priority Transfer priority
     * @param callback Completion callback
     * @return Future for transfer operation
     */
    std::future<bool> transfer_host_to_device_async(
        void* host_ptr,
        std::shared_ptr<GPUBuffer> device_buffer,
        size_t size,
        TransferPriority priority = TransferPriority::NORMAL,
        std::function<void()> callback = nullptr);

    /**
     * @brief Asynchronous device to host transfer
     * @param device_buffer Device buffer
     * @param host_ptr Host data pointer
     * @param size Size in bytes
     * @param priority Transfer priority
     * @param callback Completion callback
     * @return Future for transfer operation
     */
    std::future<bool> transfer_device_to_host_async(
        std::shared_ptr<GPUBuffer> device_buffer,
        void* host_ptr,
        size_t size,
        TransferPriority priority = TransferPriority::NORMAL,
        std::function<void()> callback = nullptr);

    /**
     * @brief Synchronous host to device transfer
     * @param host_ptr Host data pointer
     * @param device_buffer Device buffer
     * @param size Size in bytes
     * @return true if transfer successful
     */
    bool transfer_host_to_device_sync(
        void* host_ptr,
        std::shared_ptr<GPUBuffer> device_buffer,
        size_t size);

    /**
     * @brief Synchronous device to host transfer
     * @param device_buffer Device buffer
     * @param host_ptr Host data pointer
     * @param size Size in bytes
     * @return true if transfer successful
     */
    bool transfer_device_to_host_sync(
        std::shared_ptr<GPUBuffer> device_buffer,
        void* host_ptr,
        size_t size);

    /**
     * @brief Map buffer for host access (zero-copy)
     * @param buffer GPU buffer to map
     * @param mapping_flags OpenCL mapping flags
     * @return Host pointer or nullptr
     */
    void* map_buffer(std::shared_ptr<GPUBuffer> buffer, cl_map_flags mapping_flags);

    /**
     * @brief Unmap buffer
     * @param buffer GPU buffer to unmap
     * @return true if unmap successful
     */
    bool unmap_buffer(std::shared_ptr<GPUBuffer> buffer);

    /**
     * @brief Wait for all pending transfers to complete
     */
    void wait_for_all_transfers();

    /**
     * @brief Get transfer statistics
     * @return Transfer statistics
     */
    TransferStatistics get_statistics() const;

    /**
     * @brief Reset statistics
     */
    void reset_statistics();

    /**
     * @brief Check if optimizer is initialized
     * @return true if initialized
     */
    bool is_initialized() const { return initialized_; }

    /**
     * @brief Get current transfer queue size
     * @return Number of pending transfers
     */
    size_t get_queue_size() const;

    /**
     * @brief Set transfer optimization parameters
     * @param max_concurrent_transfers Maximum concurrent transfers
     * @param enable_double_buffering Enable double buffering
     * @param transfer_threshold_mb Minimum size for async transfer (MB)
     */
    void set_optimization_parameters(
        size_t max_concurrent_transfers,
        bool enable_double_buffering,
        double transfer_threshold_mb);

private:
    cl_context cl_context_;
    cl_device_id cl_device_;
    cl_command_queue cl_command_queue_;
    bool initialized_;

    // Transfer management
    mutable std::mutex transfer_mutex_;
    std::queue<TransferOperation> transfer_queue_;
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> shutdown_requested_;
    std::condition_variable queue_condition_;

    // Double buffering
    std::array<std::shared_ptr<GPUBuffer>, 2> double_buffers_;
    std::atomic<int> active_buffer_index_;

    // Optimization parameters
    size_t max_concurrent_transfers_;
    bool enable_double_buffering_;
    double transfer_threshold_bytes_;

    // Statistics
    mutable std::mutex stats_mutex_;
    TransferStatistics statistics_;

    // Cache for frequently transferred buffers
    std::unordered_map<size_t, std::weak_ptr<GPUBuffer>> buffer_cache_;
    mutable std::mutex cache_mutex_;

    /**
     * @brief Worker thread function
     */
    void worker_thread();

    /**
     * @brief Process single transfer operation
     * @param operation Transfer operation
     * @return true if successful
     */
    bool process_transfer(const TransferOperation& operation);

    /**
     * @brief Execute actual transfer
     * @param operation Transfer operation
     * @return true if successful
     */
    bool execute_transfer(const TransferOperation& operation);

    /**
     * @brief Get or create buffer from cache
     * @param size Buffer size
     * @param buffer_type Buffer type
     * @return Shared pointer to buffer
     */
    std::shared_ptr<GPUBuffer> get_or_create_buffer(size_t size, GPUBufferType buffer_type);

    /**
     * @brief Update transfer statistics
     * @param bytes_transferred Bytes transferred
     * @param transfer_time_ms Transfer time in milliseconds
     * @param is_asynchronous Whether transfer was asynchronous
     */
    void update_statistics(size_t bytes_transferred, double transfer_time_ms, bool is_asynchronous);

    /**
     * @brief Check if transfer should be asynchronous
     * @param size Transfer size
     * @param priority Transfer priority
     * @return true if should be asynchronous
     */
    bool should_use_async_transfer(size_t size, TransferPriority priority) const;

    /**
     * @brief Check if device supports unified memory
     * @return true if unified memory supported
     */
    bool has_unified_memory() const;

    /**
     * @brief Get optimal transfer block size
     * @param total_size Total transfer size
     * @return Optimal block size
     */
    size_t get_optimal_block_size(size_t total_size) const;
};

/**
 * @brief Mesh transfer helper for intersection operations
 */
class MeshTransferHelper {
public:
    /**
     * @brief Constructor
     * @param transfer_optimizer Transfer optimizer reference
     */
    explicit MeshTransferHelper(GPUDataTransferOptimizer& transfer_optimizer);

    /**
     * @brief Transfer mesh to GPU asynchronously
     * @param mesh Input mesh
     * @return Future for device mesh data
     */
    std::future<std::vector<float>> transfer_mesh_to_gpu_async(const geometry::Mesh& mesh);

    /**
     * @brief Transfer intersection results from GPU
     * @param device_results Device results buffer
     * @param triangle_count Number of triangles
     * @return Future for host results
     */
    std::future<std::vector<geometry::TrianglePlaneIntersection>> transfer_results_from_gpu_async(
        std::shared_ptr<GPUBuffer> device_results,
        size_t triangle_count);

    /**
     * @brief Get mesh transfer statistics
     * @return Statistics string
     */
    std::string get_statistics() const;

private:
    GPUDataTransferOptimizer& transfer_optimizer_;
    mutable std::mutex stats_mutex_;
    TransferStatistics mesh_stats_;

    /**
     * @brief Convert mesh to float buffer
     * @param mesh Input mesh
     * @return Float buffer representation
     */
    std::vector<float> mesh_to_float_buffer(const geometry::Mesh& mesh) const;

    /**
     * @brief Convert float buffer to intersection results
     * @param float_buffer Float buffer
     * @param triangle_count Number of triangles
     * @return Intersection results
     */
    std::vector<geometry::TrianglePlaneIntersection> float_buffer_to_intersections(
        const std::vector<float>& float_buffer,
        size_t triangle_count) const;
};

} // namespace gpu
} // namespace turbo_snail