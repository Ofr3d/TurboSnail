/**
 * @file gpu_data_transfer_optimizer.cpp
 * @brief Implementation of GPU-CPU Data Transfer Optimization
 */

#include "gpu_data_transfer_optimizer.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace gpu {

// GPUBuffer implementation

GPUBuffer::GPUBuffer(size_t size, GPUBufferType buffer_type, cl_context cl_context)
    : size_(size), buffer_type_(buffer_type), cl_mem_(nullptr),
      mapped_ptr_(nullptr), cl_context_(cl_context) {

    cl_int err;
    cl_mem_flags flags = 0;

    switch (buffer_type) {
        case GPUBufferType::READ_ONLY:
            flags = CL_MEM_READ_ONLY;
            break;
        case GPUBufferType::WRITE_ONLY:
            flags = CL_MEM_WRITE_ONLY;
            break;
        case GPUBufferType::READ_WRITE:
            flags = CL_MEM_READ_WRITE;
            break;
    }

    // Try to allocate with CL_MEM_ALLOC_HOST_PTR for better transfer performance
    cl_mem_ = clCreateBuffer(cl_context_, flags | CL_MEM_ALLOC_HOST_PTR, size, nullptr, &err);

    if (err != CL_SUCCESS || !cl_mem_) {
        // Fallback to regular allocation
        cl_mem_ = clCreateBuffer(cl_context_, flags, size, nullptr, &err);
    }

    if (!cl_mem_) {
        utils::Logger::instance().error("💥 Failed to create GPU buffer: size=" + std::to_string(size) + " bytes");
    }
}

GPUBuffer::~GPUBuffer() {
    if (mapped_ptr_) {
        clEnqueueUnmapMemObject(cl_context_, cl_mem_, mapped_ptr_, 0, nullptr, nullptr);
    }

    if (cl_mem_) {
        clReleaseMemObject(cl_mem_);
    }
}

// GPUDataTransferOptimizer implementation

GPUDataTransferOptimizer::GPUDataTransferOptimizer()
    : cl_context_(nullptr), cl_device_(nullptr), cl_command_queue_(nullptr),
      initialized_(false), shutdown_requested_(false),
      max_concurrent_transfers_(4), enable_double_buffering_(true),
      transfer_threshold_bytes_(1024 * 1024), // 1MB threshold
      zero_copy_threshold_(16 * 1024 * 1024), // 16MB for zero-copy
      streaming_threshold_(64 * 1024 * 1024), // 64MB for streaming
      streaming_block_size_(4 * 1024 * 1024), // 4MB streaming blocks
      zero_copy_supported_(false), unified_memory_(false) { // 4MB streaming blocks
}

GPUDataTransferOptimizer::~GPUDataTransferOptimizer() {
    shutdown();
}

bool GPUDataTransferOptimizer::initialize(cl_context cl_context, cl_device_id cl_device, cl_command_queue cl_command_queue) {
    if (initialized_) {
        return true;
    }

    cl_context_ = cl_context;
    cl_device_ = cl_device;
    cl_command_queue_ = cl_command_queue;

    // Start worker threads
    size_t num_workers = std::min(static_cast<size_t>(std::thread::hardware_concurrency()), max_concurrent_transfers_);
    worker_threads_.reserve(num_workers);

    for (size_t i = 0; i < num_workers; ++i) {
        worker_threads_.emplace_back(&GPUDataTransferOptimizer::worker_thread, this);
    }

    // Initialize double buffers
    if (enable_double_buffering_) {
        for (auto& buffer : double_buffers_) {
            buffer = create_buffer(10 * 1024 * 1024, GPUBufferType::READ_WRITE); // 10MB each
        }
    }

    initialized_ = true;
    utils::Logger::instance().info("🚀 GPU data transfer optimizer initialized with " +
                                  std::to_string(num_workers) + " worker threads");

    return true;
}

void GPUDataTransferOptimizer::shutdown() {
    if (!initialized_) {
        return;
    }

    shutdown_requested_ = true;
    queue_condition_.notify_all();

    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    double_buffers_.fill(nullptr);
    transfer_queue_ = std::queue<TransferOperation>();

    initialized_ = false;
    utils::Logger::instance().info("🛑 GPU data transfer optimizer shutdown");
}

std::shared_ptr<GPUBuffer> GPUDataTransferOptimizer::create_buffer(size_t size, GPUBufferType buffer_type) {
    if (!initialized_) {
        utils::Logger::instance().error("🚫 Transfer optimizer not initialized");
        return nullptr;
    }

    return std::shared_ptr<GPUBuffer>(new GPUBuffer(size, buffer_type, cl_context_));
}

std::future<bool> GPUDataTransferOptimizer::transfer_host_to_device_async(
    void* host_ptr,
    std::shared_ptr<GPUBuffer> device_buffer,
    size_t size,
    TransferPriority priority,
    std::function<void()> callback) {

    if (!initialized_ || !host_ptr || !device_buffer || device_buffer->get_size() < size) {
        std::promise<bool> failed_promise;
        failed_promise.set_value(false);
        return failed_promise.get_future();
    }

    // OPTIMIZATION: Use zero-copy mapping for pinned/registered memory
    if (supports_zero_copy() && size >= zero_copy_threshold_) {
        return transfer_zero_copy_host_to_device(host_ptr, device_buffer, size, priority, callback);
    }

    // OPTIMIZATION: Use streaming for very large transfers
    if (size >= streaming_threshold_) {
        return transfer_streaming_host_to_device(host_ptr, device_buffer, size, priority, callback);
    }

    if (!should_use_async_transfer(size, priority)) {
        // Use synchronous transfer for small transfers
        bool result = transfer_host_to_device_sync(host_ptr, device_buffer, size);
        if (callback) {
            callback();
        }
        std::promise<bool> promise;
        promise.set_value(result);
        return promise.get_future();
    }

    TransferOperation operation;
    operation.host_ptr = host_ptr;
    operation.device_ptr = device_buffer.get();
    operation.size_bytes = size;
    operation.buffer_type = GPUBufferType::READ_ONLY;
    operation.priority = priority;
    operation.operation_name = "Host to Device";
    operation.completion_callback = callback;

    auto promise = std::make_shared<std::promise<bool>>();
    auto future = promise->get_future();

    {
        std::lock_guard<std::mutex> lock(transfer_mutex_);
        operation.completion_callback = [promise, callback]() {
            promise->set_value(true);
            if (callback) callback();
        };
        transfer_queue_.push(operation);
    }

    queue_condition_.notify_one();
    return future;
}

std::future<bool> GPUDataTransferOptimizer::transfer_device_to_host_async(
    std::shared_ptr<GPUBuffer> device_buffer,
    void* host_ptr,
    size_t size,
    TransferPriority priority,
    std::function<void()> callback) {

    if (!initialized_ || !device_buffer || !host_ptr || device_buffer->get_size() < size) {
        std::promise<bool> failed_promise;
        failed_promise.set_value(false);
        return failed_promise.get_future();
    }

    if (!should_use_async_transfer(size, priority)) {
        // Use synchronous transfer for small transfers
        bool result = transfer_device_to_host_sync(device_buffer, host_ptr, size);
        if (callback) {
            callback();
        }
        std::promise<bool> promise;
        promise.set_value(result);
        return promise.get_future();
    }

    TransferOperation operation;
    operation.host_ptr = host_ptr;
    operation.device_ptr = device_buffer.get();
    operation.size_bytes = size;
    operation.buffer_type = GPUBufferType::WRITE_ONLY;
    operation.priority = priority;
    operation.operation_name = "Device to Host";
    operation.completion_callback = callback;

    auto promise = std::make_shared<std::promise<bool>>();
    auto future = promise->get_future();

    {
        std::lock_guard<std::mutex> lock(transfer_mutex_);
        operation.completion_callback = [promise, callback]() {
            promise->set_value(true);
            if (callback) callback();
        };
        transfer_queue_.push(operation);
    }

    queue_condition_.notify_one();
    return future;
}

bool GPUDataTransferOptimizer::transfer_host_to_device_sync(
    void* host_ptr,
    std::shared_ptr<GPUBuffer> device_buffer,
    size_t size) {

    if (!initialized_ || !host_ptr || !device_buffer || device_buffer->get_size() < size) {
        return false;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    cl_int err = clEnqueueWriteBuffer(cl_command_queue_, device_buffer->get_cl_mem(),
                                      CL_TRUE, 0, size, host_ptr, 0, nullptr, nullptr);

    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("💥 Synchronous host-to-device transfer failed");
        return false;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto transfer_time = std::chrono::duration<double>(end_time - start_time).count() * 1000.0;

    update_statistics(size, transfer_time, false);
    return true;
}

bool GPUDataTransferOptimizer::transfer_device_to_host_sync(
    std::shared_ptr<GPUBuffer> device_buffer,
    void* host_ptr,
    size_t size) {

    if (!initialized_ || !device_buffer || !host_ptr || device_buffer->get_size() < size) {
        return false;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    cl_int err = clEnqueueReadBuffer(cl_command_queue_, device_buffer->get_cl_mem(),
                                     CL_TRUE, 0, size, host_ptr, 0, nullptr, nullptr);

    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("💥 Synchronous device-to-host transfer failed");
        return false;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto transfer_time = std::chrono::duration<double>(end_time - start_time).count() * 1000.0;

    update_statistics(size, transfer_time, false);
    return true;
}

void* GPUDataTransferOptimizer::map_buffer(std::shared_ptr<GPUBuffer> buffer, cl_map_flags mapping_flags) {
    if (!initialized_ || !buffer) {
        return nullptr;
    }

    cl_int err;
    void* mapped_ptr = clEnqueueMapBuffer(cl_command_queue_, buffer->get_cl_mem(),
                                          CL_TRUE, mapping_flags, 0, buffer->get_size(),
                                          0, nullptr, nullptr, &err);

    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("💥 Failed to map GPU buffer");
        return nullptr;
    }

    buffer->mapped_ptr_ = mapped_ptr;
    return mapped_ptr;
}

bool GPUDataTransferOptimizer::unmap_buffer(std::shared_ptr<GPUBuffer> buffer) {
    if (!initialized_ || !buffer || !buffer->get_mapped_ptr()) {
        return false;
    }

    cl_int err = clEnqueueUnmapMemObject(cl_command_queue_, buffer->get_cl_mem(),
                                        buffer->get_mapped_ptr(), 0, nullptr, nullptr);

    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("💥 Failed to unmap GPU buffer");
        return false;
    }

    buffer->mapped_ptr_ = nullptr;
    return true;
}

void GPUDataTransferOptimizer::wait_for_all_transfers() {
    clFinish(cl_command_queue_);
}

TransferStatistics GPUDataTransferOptimizer::get_statistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return statistics_;
}

void GPUDataTransferOptimizer::reset_statistics() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    statistics_ = TransferStatistics();
}

size_t GPUDataTransferOptimizer::get_queue_size() const {
    std::lock_guard<std::mutex> lock(transfer_mutex_);
    return transfer_queue_.size();
}

void GPUDataTransferOptimizer::set_optimization_parameters(
    size_t max_concurrent_transfers,
    bool enable_double_buffering,
    double transfer_threshold_mb) {

    max_concurrent_transfers_ = max_concurrent_transfers;
    enable_double_buffering_ = enable_double_buffering;
    transfer_threshold_bytes_ = transfer_threshold_mb * 1024 * 1024;

    utils::Logger::instance().info("⚙️ Transfer parameters updated: max_concurrent=" +
                                  std::to_string(max_concurrent_transfers) +
                                  ", double_buffering=" + (enable_double_buffering ? "true" : "false") +
                                  ", threshold=" + std::to_string(transfer_threshold_mb) + "MB");
}

void GPUDataTransferOptimizer::worker_thread() {
    while (!shutdown_requested_) {
        TransferOperation operation;

        {
            std::unique_lock<std::mutex> lock(transfer_mutex_);
            queue_condition_.wait(lock, [this]() {
                return shutdown_requested_ || !transfer_queue_.empty();
            });

            if (shutdown_requested_) {
                break;
            }

            if (!transfer_queue_.empty()) {
                operation = transfer_queue_.front();
                transfer_queue_.pop();
            }
        }

        if (operation.host_ptr && operation.size_bytes > 0) {
            process_transfer(operation);
        }
    }
}

bool GPUDataTransferOptimizer::process_transfer(const TransferOperation& operation) {
    auto start_time = std::chrono::high_resolution_clock::now();

    bool success = execute_transfer(operation);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto transfer_time = std::chrono::duration<double>(end_time - start_time).count() * 1000.0;

    update_statistics(operation.size_bytes, transfer_time, true);

    if (operation.completion_callback) {
        operation.completion_callback();
    }

    return success;
}

bool GPUDataTransferOptimizer::execute_transfer(const TransferOperation& operation) {
    cl_int err;

    if (operation.buffer_type == GPUBufferType::READ_ONLY) {
        // Host to device transfer
        err = clEnqueueWriteBuffer(cl_command_queue_,
                                   static_cast<cl_mem>(operation.device_ptr),
                                   CL_FALSE, 0, operation.size_bytes, operation.host_ptr,
                                   0, nullptr, &operation.cl_event);
    } else {
        // Device to host transfer
        err = clEnqueueReadBuffer(cl_command_queue_,
                                  static_cast<cl_mem>(operation.device_ptr),
                                  CL_FALSE, 0, operation.size_bytes, operation.host_ptr,
                                  0, nullptr, &operation.cl_event);
    }

    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("💥 " + operation.operation_name + " transfer failed");
        return false;
    }

    // Wait for transfer to complete
    err = clWaitForEvents(1, &operation.cl_event);
    if (operation.cl_event) {
        clReleaseEvent(operation.cl_event);
    }

    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("💥 Transfer wait failed");
        return false;
    }

    return true;
}

std::shared_ptr<GPUBuffer> GPUDataTransferOptimizer::get_or_create_buffer(size_t size, GPUBufferType buffer_type) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = buffer_cache_.find(size);
    if (it != buffer_cache_.end()) {
        if (auto buffer = it->second.lock()) {
            statistics_.cache_hits++;
            return buffer;
        }
        buffer_cache_.erase(it);
    }

    statistics_.cache_misses++;
    auto buffer = create_buffer(size, buffer_type);
    buffer_cache_[size] = buffer;
    return buffer;
}

void GPUDataTransferOptimizer::update_statistics(size_t bytes_transferred, double transfer_time_ms, bool is_asynchronous) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    statistics_.total_transfers++;
    statistics_.total_bytes_transferred += bytes_transferred;

    if (statistics_.total_transfers == 1) {
        statistics_.min_transfer_time_ms = transfer_time_ms;
        statistics_.max_transfer_time_ms = transfer_time_ms;
    } else {
        statistics_.min_transfer_time_ms = std::min(statistics_.min_transfer_time_ms, transfer_time_ms);
        statistics_.max_transfer_time_ms = std::max(statistics_.max_transfer_time_ms, transfer_time_ms);
    }

    // Update average
    double total_time = statistics_.average_transfer_time_ms * (statistics_.total_transfers - 1) + transfer_time_ms;
    statistics_.average_transfer_time_ms = total_time / statistics_.total_transfers;

    if (is_asynchronous) {
        statistics_.asynchronous_transfers++;
    } else {
        statistics_.synchronous_transfers++;
    }
}

bool GPUDataTransferOptimizer::should_use_async_transfer(size_t size, TransferPriority priority) const {
    // Always use async for high priority transfers
    if (priority == TransferPriority::HIGH) {
        return true;
    }

    // Use size threshold for async transfers
    return size >= transfer_threshold_bytes_;
}

bool GPUDataTransferOptimizer::has_unified_memory() const {
    // Check if device supports unified memory (simplified check)
    cl_device_type device_type;
    cl_int err = clGetDeviceInfo(cl_device_, CL_DEVICE_TYPE, sizeof(device_type), &device_type, nullptr);
    if (err != CL_SUCCESS) {
        return false;
    }

    // Integrated GPUs typically have unified memory
    return device_type == CL_DEVICE_TYPE_GPU;
}

// OPTIMIZED: Zero-copy transfer methods
bool GPUDataTransferOptimizer::supports_zero_copy() const {
    return zero_copy_supported_ || unified_memory_;
}

std::future<bool> GPUDataTransferOptimizer::transfer_zero_copy_host_to_device(
    void* host_ptr,
    std::shared_ptr<GPUBuffer> device_buffer,
    size_t size,
    TransferPriority priority,
    std::function<void()> callback) {

    auto promise = std::make_shared<std::promise<bool>>();
    auto future = promise->get_future();

    try {
        // Map device buffer for direct memory access
        void* mapped_ptr = map_buffer(device_buffer, CL_MAP_WRITE_INVALIDATE_REGION);
        if (!mapped_ptr) {
            promise->set_value(false);
            return future;
        }

        // Direct memory copy (zero-copy)
        auto start_time = std::chrono::high_resolution_clock::now();
        memcpy(mapped_ptr, host_ptr, size);
        auto end_time = std::chrono::high_resolution_clock::now();

        // Unmap buffer
        if (!unmap_buffer(device_buffer)) {
            promise->set_value(false);
            return future;
        }

        auto transfer_time = std::chrono::duration<double>(end_time - start_time).count() * 1000.0;
        update_statistics(size, transfer_time, true);

        promise->set_value(true);
        if (callback) callback();

    } catch (const std::exception& e) {
        utils::Logger::instance().error("💥 Zero-copy transfer failed: " + std::string(e.what()));
        promise->set_value(false);
    }

    return future;
}

// OPTIMIZED: Streaming transfer for very large datasets
std::future<bool> GPUDataTransferOptimizer::transfer_streaming_host_to_device(
    void* host_ptr,
    std::shared_ptr<GPUBuffer> device_buffer,
    size_t size,
    TransferPriority priority,
    std::function<void()> callback) {

    auto promise = std::make_shared<std::promise<bool>>();
    auto future = promise->get_future();

    // Launch streaming transfer in separate thread
    std::thread([this, host_ptr, device_buffer, size, priority, callback, promise]() {
        try {
            size_t blocks = (size + streaming_block_size_ - 1) / streaming_block_size_;
            size_t remaining_size = size;
            size_t offset = 0;
            bool all_success = true;

            auto total_start = std::chrono::high_resolution_clock::now();

            for (size_t block = 0; block < blocks && all_success; ++block) {
                size_t block_size = std::min(remaining_size, streaming_block_size_);
                uint8_t* block_ptr = static_cast<uint8_t*>(host_ptr) + offset;

                // Transfer block asynchronously
                auto block_future = transfer_host_to_device_async(
                    block_ptr, device_buffer, block_size, priority, nullptr);

                // Wait for block completion with timeout
                auto status = block_future.wait_for(std::chrono::milliseconds(5000));
                if (status != std::future_status::ready) {
                    utils::Logger::instance().error("💥 Streaming transfer block timeout");
                    all_success = false;
                    break;
                }

                if (!block_future.get()) {
                    utils::Logger::instance().error("💥 Streaming transfer block failed");
                    all_success = false;
                    break;
                }

                offset += block_size;
                remaining_size -= block_size;

                // Progress logging for large transfers
                if (blocks > 10 && (block + 1) % (blocks / 10) == 0) {
                    double progress = (double)(block + 1) / blocks * 100.0;
                    utils::Logger::instance().debug("📊 Streaming transfer progress: " +
                                                     std::to_string(progress) + "%");
                }
            }

            auto total_end = std::chrono::high_resolution_clock::now();
            auto total_time = std::chrono::duration<double>(total_end - total_start).count() * 1000.0;
            update_statistics(size, total_time, true);

            promise->set_value(all_success);
            if (callback) callback();

        } catch (const std::exception& e) {
            utils::Logger::instance().error("💥 Streaming transfer failed: " + std::string(e.what()));
            promise->set_value(false);
        }
    }).detach();

    return future;
}

// OPTIMIZED: Batch transfer processing for multiple small transfers
std::vector<std::future<bool>> GPUDataTransferOptimizer::transfer_batch_host_to_device(
    const std::vector<BatchTransferItem>& batch_items,
    TransferPriority priority) {

    std::vector<std::future<bool>> futures;
    futures.reserve(batch_items.size());

    // Group small transfers together for batch processing
    std::vector<BatchTransferItem> small_transfers;
    size_t small_transfer_total = 0;

    for (const auto& item : batch_items) {
        if (item.size < transfer_threshold_bytes_) {
            small_transfers.push_back(item);
            small_transfer_total += item.size;
        } else {
            // Process large transfers individually
            auto future = transfer_host_to_device_async(
                item.host_ptr, item.device_buffer, item.size, priority, item.callback);
            futures.push_back(std::move(future));
        }
    }

    // Process small transfers as a batch
    if (!small_transfers.empty()) {
        auto batch_future = process_batch_transfers(small_transfers, priority);
        futures.push_back(std::move(batch_future));
    }

    return futures;
}

std::future<bool> GPUDataTransferOptimizer::process_batch_transfers(
    const std::vector<BatchTransferItem>& batch_items,
    TransferPriority priority) {

    auto promise = std::make_shared<std::promise<bool>>();
    auto future = promise->get_future();

    // Create a single large buffer for batch processing
    size_t total_size = 0;
    for (const auto& item : batch_items) {
        total_size += item.size;
    }

    // Allocate contiguous host memory for batch
    std::vector<uint8_t> batch_host_data(total_size);
    std::vector<size_t> batch_offsets;
    batch_offsets.reserve(batch_items.size());

    // Copy data to contiguous buffer and record offsets
    size_t current_offset = 0;
    for (const auto& item : batch_items) {
        memcpy(batch_host_data.data() + current_offset, item.host_ptr, item.size);
        batch_offsets.push_back(current_offset);
        current_offset += item.size;
    }

    // Create temporary device buffer for batch
    auto batch_device_buffer = create_buffer(total_size, GPUBufferType::READ_ONLY);

    // Transfer entire batch in one operation
    auto batch_future = transfer_host_to_device_async(
        batch_host_data.data(), batch_device_buffer, total_size, priority,
        [this, batch_items, batch_offsets, batch_device_buffer, promise]() {
            // Distribute data to individual buffers
            bool all_success = true;
            for (size_t i = 0; i < batch_items.size() && all_success; ++i) {
                const auto& item = batch_items[i];
                size_t offset = batch_offsets[i];

                // Copy from batch buffer to individual buffer
                void* individual_mapped = map_buffer(item.device_buffer, CL_MAP_WRITE);
                if (individual_mapped) {
                    void* batch_mapped = map_buffer(batch_device_buffer, CL_MAP_READ);
                    if (batch_mapped) {
                        memcpy(individual_mapped,
                               static_cast<uint8_t*>(batch_mapped) + offset,
                               item.size);
                        unmap_buffer(batch_device_buffer);
                    } else {
                        all_success = false;
                    }
                    unmap_buffer(item.device_buffer);
                } else {
                    all_success = false;
                }

                if (item.callback) {
                    item.callback();
                }
            }

            promise->set_value(all_success);
        });

    return future;
}

// OPTIMIZED: Memory pool for frequently used buffer sizes
std::shared_ptr<GPUBuffer> GPUDataTransferOptimizer::get_buffer_from_pool(size_t size, GPUBufferType type) {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    // Find buffer in pool
    for (auto it = buffer_pool_[type].begin(); it != buffer_pool_[type].end(); ++it) {
        if (it->buffer->get_size() >= size && it->in_use == false) {
            it->in_use = true;
            it->last_used = std::chrono::steady_clock::now();
            return it->buffer;
        }
    }

    // Create new buffer for pool
    size_t pool_size = calculate_pool_buffer_size(size);
    auto buffer = create_buffer(pool_size, type);
    if (buffer) {
        buffer_pool_[type].push_back({buffer, true, std::chrono::steady_clock::now()});
    }

    return buffer;
}

void GPUDataTransferOptimizer::return_buffer_to_pool(std::shared_ptr<GPUBuffer> buffer, GPUBufferType type) {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    for (auto& pool_item : buffer_pool_[type]) {
        if (pool_item.buffer == buffer) {
            pool_item.in_use = false;
            pool_item.last_used = std::chrono::steady_clock::now();
            break;
        }
    }
}

size_t GPUDataTransferOptimizer::calculate_pool_buffer_size(size_t requested_size) const {
    // Use power-of-2 sizes for better memory alignment
    size_t pool_size = 1024; // Start with 1KB
    while (pool_size < requested_size) {
        pool_size *= 2;
    }
    return pool_size;
}

void GPUDataTransferOptimizer::cleanup_buffer_pool() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    auto now = std::chrono::steady_clock::now();
    auto cleanup_threshold = std::chrono::seconds(30); // 30 seconds

    for (auto& [type, pool] : buffer_pool_) {
        auto it = pool.begin();
        while (it != pool.end()) {
            if (!it->in_use &&
                (now - it->last_used) > cleanup_threshold) {
                it = pool.erase(it);
            } else {
                ++it;
            }
        }
    }
}

size_t GPUDataTransferOptimizer::get_optimal_block_size(size_t total_size) const {
    // Simple heuristic: transfer in 1MB chunks for large transfers
    const size_t MAX_BLOCK_SIZE = 1024 * 1024; // 1MB
    const size_t MIN_BLOCK_SIZE = 4096;        // 4KB

    if (total_size <= MAX_BLOCK_SIZE) {
        return total_size;
    }

    return MAX_BLOCK_SIZE;
}

// MeshTransferHelper implementation

MeshTransferHelper::MeshTransferHelper(GPUDataTransferOptimizer& transfer_optimizer)
    : transfer_optimizer_(transfer_optimizer) {}

std::future<std::vector<float>> MeshTransferHelper::transfer_mesh_to_gpu_async(const geometry::Mesh& mesh) {
    if (mesh.triangles.empty()) {
        std::promise<std::vector<float>> promise;
        promise.set_value({});
        return promise.get_future();
    }

    auto float_buffer = std::make_shared<std::vector<float>>(mesh_to_float_buffer(mesh));
    size_t buffer_size = float_buffer->size() * sizeof(float);

    auto device_buffer = transfer_optimizer_.create_buffer(buffer_size, GPUBufferType::READ_ONLY);

    auto future = transfer_optimizer_.transfer_host_to_device_async(
        float_buffer->data(), device_buffer, buffer_size,
        gpu::TransferPriority::NORMAL);

    // Return the float buffer when transfer completes
    std::promise<std::vector<float>> result_promise;
    auto result_future = result_promise.get_future();

    future.then([this, float_buffer, result_promise = std::move(result_promise)](bool success) mutable {
        if (success) {
            result_promise.set_value(*float_buffer);
        } else {
            result_promise.set_value({});
        }
    });

    return result_future;
}

std::future<std::vector<geometry::TrianglePlaneIntersection>> MeshTransferHelper::transfer_results_from_gpu_async(
    std::shared_ptr<GPUBuffer> device_results,
    size_t triangle_count) {

    if (!device_results || triangle_count == 0) {
        std::promise<std::vector<geometry::TrianglePlaneIntersection>> promise;
        promise.set_value({});
        return promise.get_future();
    }

    size_t result_size = triangle_count * sizeof(geometry::TrianglePlaneIntersection);
    auto host_results = std::make_shared<std::vector<geometry::TrianglePlaneIntersection>>(triangle_count);

    auto future = transfer_optimizer_.transfer_device_to_host_async(
        device_results, host_results->data(), result_size,
        gpu::TransferPriority::NORMAL);

    std::promise<std::vector<geometry::TrianglePlaneIntersection>> result_promise;
    auto result_future = result_promise.get_future();

    future.then([this, host_results, result_promise = std::move(result_promise)](bool success) mutable {
        if (success) {
            result_promise.set_value(*host_results);
        } else {
            result_promise.set_value({});
        }
    });

    return result_future;
}

std::string MeshTransferHelper::get_statistics() const {
    std::ostringstream oss;
    auto stats = transfer_optimizer_.get_statistics();

    oss << "Mesh Transfer Helper Statistics:\n";
    oss << "  Total transfers: " << stats.total_transfers << "\n";
    oss << "  Total bytes transferred: " << stats.total_bytes_transferred << "\n";
    oss << "  Average transfer time: " << stats.average_transfer_time_ms << "ms\n";
    oss << "  Cache hit rate: " << (stats.total_transfers > 0 ?
        100.0 * stats.cache_hits / stats.total_transfers : 0.0) << "%\n";

    return oss.str();
}

std::vector<float> MeshTransferHelper::mesh_to_float_buffer(const geometry::Mesh& mesh) const {
    std::vector<float> buffer;
    buffer.reserve(mesh.triangles.size() * 9); // 3 vertices * 3 coordinates per triangle

    for (const auto& triangle : mesh.triangles) {
        for (const auto& vertex : triangle.vertices) {
            buffer.push_back(static_cast<float>(vertex.x));
            buffer.push_back(static_cast<float>(vertex.y));
            buffer.push_back(static_cast<float>(vertex.z));
        }
    }

    return buffer;
}

std::vector<geometry::TrianglePlaneIntersection> MeshTransferHelper::float_buffer_to_intersections(
    const std::vector<float>& float_buffer,
    size_t triangle_count) const {

    std::vector<geometry::TrianglePlaneIntersection> intersections;
    intersections.resize(triangle_count);

    // Note: This is a simplified conversion - actual GPU kernels would populate
    // the intersection results more efficiently on the device
    for (size_t i = 0; i < triangle_count && i * 9 + 8 < float_buffer.size(); ++i) {
        intersections[i].triangle_id = static_cast<int>(i);
        // Additional fields would be populated by actual GPU intersection computation
    }

    return intersections;
}

} // namespace gpu
} // namespace turbo_snail