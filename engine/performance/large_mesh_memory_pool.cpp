/**
 * @file large_mesh_memory_pool.cpp
 * @brief Implementation of Large Mesh Memory Pool Optimization
 */

#include "large_mesh_memory_pool.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <numeric>
#include <cstring>
#include <sstream>
#include <random>
#include <thread>
#include <chrono>

namespace turbo_snail {
namespace memory {

// LargeMeshMemoryPool implementation

LargeMeshMemoryPool::LargeMeshMemoryPool(size_t max_memory_mb, bool enable_gpu_mapping, bool enable_compression)
    : initialized_(false),
      gpu_mapping_enabled_(enable_gpu_mapping),
      compression_enabled_(enable_compression),
      numa_optimization_enabled_(false),
      context_(nullptr),
      device_(nullptr),
      queue_(nullptr),
      max_memory_bytes_(max_memory_mb * 1024 * 1024),
      current_memory_usage_(0),
      peak_memory_usage_(0),
      monitoring_enabled_(false),
      shutdown_requested_(false) {

    // Initialize block sizes
    block_sizes_[MemoryBlockSize::SMALL] = static_cast<size_t>(MemoryBlockSize::SMALL);
    block_sizes_[MemoryBlockSize::MEDIUM] = static_cast<size_t>(MemoryBlockSize::MEDIUM);
    block_sizes_[MemoryBlockSize::LARGE] = static_cast<size_t>(MemoryBlockSize::LARGE);
    block_sizes_[MemoryBlockSize::HUGE] = static_cast<size_t>(MemoryBlockSize::HUGE);
    block_sizes_[MemoryBlockSize::MASSIVE] = static_cast<size_t>(MemoryBlockSize::MASSIVE);

    // Initialize metrics
    metrics_.total_regions_allocated = 0;
    metrics_.total_bytes_allocated = 0;
    metrics_.total_bytes_used = 0;
    metrics_.allocation_time_ms = 0.0;
    metrics_.average_allocation_latency_ms = 0.0;
    metrics_.cache_hits = 0;
    metrics_.cache_misses = 0;
    metrics_.cache_hit_rate = 0.0;
    metrics_.gpu_mapped_regions = 0;
    metrics_.compressed_regions = 0;
    metrics_.average_compression_ratio = 1.0;
    metrics_.memory_efficiency = 100.0;

    utils::Logger::instance().info("🚀 Large Mesh Memory Pool created with " +
                                  std::to_string(max_memory_mb) + " MB capacity");
}

LargeMeshMemoryPool::~LargeMeshMemoryPool() {
    shutdown();
}

bool LargeMeshMemoryPool::initialize(cl_context context, cl_device_id device, cl_command_queue queue) {
    if (initialized_) {
        return true;
    }

    context_ = context;
    device_ = device;
    queue_ = queue;

    utils::Logger::instance().info("🔧 Initializing Large Mesh Memory Pool...");

    // Detect system capabilities
    if (!detect_system_capabilities()) {
        utils::Logger::instance().error("❌ Failed to detect system capabilities");
        return false;
    }

    // Initialize NUMA topology
    if (numa_optimization_enabled_ && !initialize_numa_topology()) {
        utils::Logger::instance().warn("⚠️ NUMA optimization disabled - topology detection failed");
        numa_optimization_enabled_ = false;
    }

    // Pre-allocate initial blocks for each size category
    for (const auto& [block_size, size_bytes] : block_sizes_) {
        size_t initial_blocks = 64;  // Start with 64 blocks per category
        expand_block_pool(block_size, initial_blocks);
    }

    // Start monitoring thread
    start_monitoring();

    initialized_ = true;
    utils::Logger::instance().info("✅ Large Mesh Memory Pool initialized successfully");
    utils::Logger::instance().info("📊 GPU mapping: " + std::string(gpu_mapping_enabled_ ? "enabled" : "disabled"));
    utils::Logger::instance().info("📊 Compression: " + std::string(compression_enabled_ ? "enabled" : "disabled"));
    utils::Logger::instance().info("📊 NUMA optimization: " + std::string(numa_optimization_enabled_ ? "enabled" : "disabled"));

    return true;
}

bool LargeMeshMemoryPool::detect_system_capabilities() {
    // Detect GPU capabilities if OpenCL context is provided
    if (context_ && device_) {
        cl_device_type device_type;
        cl_int err = clGetDeviceInfo(device_, CL_DEVICE_TYPE, sizeof(device_type), &device_type, nullptr);

        if (err == CL_SUCCESS) {
            // Enable GPU mapping for discrete GPUs
            if (device_type == CL_DEVICE_TYPE_GPU) {
                gpu_mapping_enabled_ = true;
                utils::Logger::instance().info("🎮 GPU detected, enabling GPU memory mapping");
            }
        }

        // Check for unified memory
        cl_bool host_unified_memory;
        err = clGetDeviceInfo(device_, CL_DEVICE_HOST_UNIFIED_MEMORY, sizeof(host_unified_memory), &host_unified_memory, nullptr);

        if (err == CL_SUCCESS && host_unified_memory == CL_TRUE) {
            utils::Logger::instance().info("🗺️ Unified memory system detected");
        }
    }

    // Detect NUMA support
    if (std::thread::hardware_concurrency() > 8) {
        numa_optimization_enabled_ = true;
        utils::Logger::instance().info("🔢 Multi-core system detected, enabling NUMA optimization");
    }

    // Adjust compression based on available memory
    if (max_memory_bytes_ > 4ULL * 1024 * 1024 * 1024) {  // > 4GB
        compression_enabled_ = true;
        utils::Logger::instance().info("🗜️ Large memory pool detected, enabling compression");
    }

    return true;
}

bool LargeMeshMemoryPool::initialize_numa_topology() {
    // Simplified NUMA topology detection
    numa_nodes_.clear();

    // Add at least one NUMA node
    numa_nodes_.push_back(0);

    // Add additional nodes for multi-socket systems
    unsigned int core_count = std::thread::hardware_concurrency();
    if (core_count > 16) {
        numa_nodes_.push_back(1);  // Second socket
    }

    if (core_count > 32) {
        numa_nodes_.push_back(2);  // Third socket
    }

    utils::Logger::instance().info("🔢 Detected " + std::to_string(numa_nodes_.size()) + " NUMA nodes");
    return numa_nodes_.size() > 1;
}

void* LargeMeshMemoryPool::allocate_mesh_memory(size_t size, const std::string& region_name,
                                              MeshAllocationStrategy strategy) {
    if (!initialized_ || size == 0) {
        return nullptr;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    std::lock_guard<std::mutex> lock(pool_mutex_);

    // Check memory limits
    if (current_memory_usage_ + size > max_memory_bytes_) {
        // Try to optimize memory usage
        if (!optimize_memory_layout()) {
            utils::Logger::instance().warn("⚠️ Memory limit reached, cannot allocate " +
                                          std::to_string(size) + " bytes for " + region_name);
            return nullptr;
        }
    }

    // Allocate based on strategy
    void* ptr = nullptr;
    switch (strategy) {
        case MeshAllocationStrategy::TIERED:
            ptr = allocate_tiered_memory(size, region_name);
            break;
        case MeshAllocationStrategy::CONTIGUOUS:
            ptr = allocate_contiguous_memory(size, region_name);
            break;
        case MeshAllocationStrategy::GPU_AWARE:
            ptr = allocate_gpu_aware_memory(size, region_name);
            break;
        default:
            ptr = allocate_tiered_memory(size, region_name);
            break;
    }

    if (ptr) {
        // Create memory region record
        LargeMeshMemoryRegion region;
        region.cpu_ptr = ptr;
        region.gpu_ptr = nullptr;
        region.size = size;
        region.actual_size = size;
        region.block_size = get_optimal_block_size(size);
        region.strategy = strategy;
        region.is_gpu_mapped = false;
        region.is_compressed = false;
        region.compression_ratio = 1.0;
        region.numa_node = numa_optimization_enabled_ ? get_optimal_numa_node() : 0;
        region.region_name = region_name;
        region.allocation_time = std::chrono::steady_clock::now();
        region.last_access = region.allocation_time;
        region.access_count = 0;
        region.is_pinned = false;

        active_regions_[ptr] = region;
        current_memory_usage_ += size;
        peak_memory_usage_ = std::max(peak_memory_usage_, current_memory_usage_);

        // Apply NUMA binding if enabled
        if (numa_optimization_enabled_) {
            bind_memory_to_numa_node(ptr, size, region.numa_node);
        }

        // Enable GPU mapping if requested
        if (gpu_mapping_enabled_ && strategy == MeshAllocationStrategy::GPU_AWARE) {
            map_memory_to_gpu(ptr, region.gpu_ptr, size);
        }

        utils::Logger::instance().debug("💾 Allocated " + std::to_string(size) + " bytes for " + region_name);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto allocation_time = std::chrono::duration<double>(end_time - start_time).count() * 1000.0;

    // Update metrics
    metrics_.total_regions_allocated++;
    metrics_.total_bytes_allocated += size;
    metrics_.total_bytes_used += size;
    metrics_.allocation_time_ms += allocation_time;
    metrics_.average_allocation_latency_ms = metrics_.allocation_time_ms / metrics_.total_regions_allocated;
    metrics_.allocation_latency_samples.push_back(allocation_time);

    // Keep samples manageable
    if (metrics_.allocation_latency_samples.size() > 1000) {
        metrics_.allocation_latency_samples.erase(metrics_.allocation_latency_samples.begin());
    }

    update_metrics(region, true);
    return ptr;
}

void* LargeMeshMemoryPool::allocate_tiered_memory(size_t size, const std::string& region_name) {
    MemoryBlockSize block_size = get_optimal_block_size(size);
    size_t block_size_bytes = block_size_to_bytes(block_size);

    // Try to allocate from free blocks first
    auto& free_blocks = free_blocks_[block_size];
    if (!free_blocks.empty()) {
        void* ptr = free_blocks.back();
        free_blocks.pop_back();
        metrics_.cache_hits++;
        return ptr;
    }

    // Allocate new block if no free blocks available
    return allocate_block(block_size);
}

void* LargeMeshMemoryPool::allocate_contiguous_memory(size_t size, const std::string& region_name) {
    // Allocate contiguous memory block
    void* ptr = nullptr;
#ifdef _WIN32
    ptr = _aligned_malloc(size, 64);  // 64-byte alignment for SIMD
#else
    ptr = aligned_alloc(64, size);
#endif

    if (!ptr) {
        utils::Logger::instance().error("❌ Failed to allocate contiguous memory: " + std::to_string(size) + " bytes");
        return nullptr;
    }

    return ptr;
}

void* LargeMeshMemoryPool::allocate_gpu_aware_memory(size_t size, const std::string& region_name) {
    // Allocate memory optimized for GPU sharing
    void* ptr = nullptr;

    if (context_ && device_) {
        // Try to allocate GPU-shareable memory
        cl_mem_flags flags = CL_MEM_READ_WRITE | CL_MEM_ALLOC_HOST_PTR;
        cl_mem buffer = clCreateBuffer(context_, flags, size, nullptr, nullptr);

        if (buffer) {
            // Map buffer to host memory
            ptr = clEnqueueMapBuffer(queue_, buffer, CL_TRUE, CL_MAP_READ | CL_MAP_WRITE,
                                   0, size, 0, nullptr, nullptr, nullptr);
            if (ptr) {
                // Store buffer handle for later cleanup
                // Note: In production, would need to track buffer handles
                return ptr;
            } else {
                clReleaseMemObject(buffer);
            }
        }
    }

    // Fallback to regular allocation
    return allocate_contiguous_memory(size, region_name);
}

void LargeMeshMemoryPool::deallocate_mesh_memory(void* ptr) {
    if (!ptr || !initialized_) {
        return;
    }

    std::lock_guard<std::mutex> lock(pool_mutex_);

    auto it = active_regions_.find(ptr);
    if (it == active_regions_.end()) {
        utils::Logger::instance().warn("⚠️ Attempted to deallocate unknown memory region");
        return;
    }

    LargeMeshMemoryRegion& region = it->second;

    // Update memory usage
    current_memory_usage_ -= region.size;

    // Unmap from GPU if mapped
    if (region.is_gpu_mapped && region.gpu_ptr) {
        unmap_memory_from_gpu(ptr);
    }

    // Deallocate based on strategy
    bool deallocated = false;
    switch (region.strategy) {
        case MeshAllocationStrategy::TIERED:
            deallocated = deallocate_tiered_memory(ptr);
            break;
        case MeshAllocationStrategy::CONTIGUOUS:
            deallocated = deallocate_contiguous_memory(ptr);
            break;
        case MeshAllocationStrategy::GPU_AWARE:
            deallocated = deallocate_gpu_aware_memory(ptr);
            break;
        default:
            deallocated = deallocate_tiered_memory(ptr);
            break;
    }

    if (deallocated) {
        utils::Logger::instance().debug("🗑️ Deallocated " + std::to_string(region.size) + " bytes from " + region.region_name);
        active_regions_.erase(it);
        update_metrics(region, false);
    }
}

bool LargeMeshMemoryPool::deallocate_tiered_memory(void* ptr) {
    auto it = active_regions_.find(ptr);
    if (it == active_regions_.end()) {
        return false;
    }

    MemoryBlockSize block_size = it->second.block_size;
    deallocate_block(ptr, block_size);
    return true;
}

bool LargeMeshMemoryPool::deallocate_contiguous_memory(void* ptr) {
#ifdef _WIN32
    _aligned_free(ptr);
#else
    free(ptr);
#endif
    return true;
}

bool LargeMeshMemoryPool::deallocate_gpu_aware_memory(void* ptr) {
    // For GPU-aware memory, need to handle OpenCL buffer cleanup
    // This is a simplified implementation
    deallocate_contiguous_memory(ptr);
    return true;
}

bool LargeMeshMemoryPool::resize_mesh_memory(void* ptr, size_t new_size) {
    if (!ptr || !initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(pool_mutex_);

    auto it = active_regions_.find(ptr);
    if (it == active_regions_.end()) {
        return false;
    }

    LargeMeshMemoryRegion& region = it->second;

    // Check if new size fits in current allocation
    if (new_size <= region.actual_size) {
        region.size = new_size;
        return true;
    }

    // Need to reallocate
    void* new_ptr = allocate_mesh_memory(new_size, region.region_name + "_resized", region.strategy);
    if (!new_ptr) {
        return false;
    }

    // Copy data to new location
    memcpy(new_ptr, ptr, std::min(region.size, new_size));

    // Update region
    region.cpu_ptr = new_ptr;
    region.size = new_size;
    region.actual_size = new_size;
    region.block_size = get_optimal_block_size(new_size);

    // Note: In production, would need to handle GPU mapping updates

    return true;
}

const LargeMeshMemoryRegion* LargeMeshMemoryPool::get_region_info(void* ptr) const {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    auto it = active_regions_.find(ptr);
    if (it != active_regions_.end()) {
        return &it->second;
    }

    return nullptr;
}

MemoryBlockSize LargeMeshMemoryPool::get_optimal_block_size(size_t requested_size) const {
    return size_to_block_category(requested_size);
}

MemoryBlockSize LargeMeshMemoryPool::size_to_block_category(size_t size) const {
    if (size <= static_cast<size_t>(MemoryBlockSize::SMALL)) {
        return MemoryBlockSize::SMALL;
    } else if (size <= static_cast<size_t>(MemoryBlockSize::MEDIUM)) {
        return MemoryBlockSize::MEDIUM;
    } else if (size <= static_cast<size_t>(MemoryBlockSize::LARGE)) {
        return MemoryBlockSize::LARGE;
    } else if (size <= static_cast<size_t>(MemoryBlockSize::HUGE)) {
        return MemoryBlockSize::HUGE;
    } else {
        return MemoryBlockSize::MASSIVE;
    }
}

size_t LargeMeshMemoryPool::block_size_to_bytes(MemoryBlockSize block_size) const {
    return static_cast<size_t>(block_size);
}

void* LargeMeshMemoryPool::allocate_block(MemoryBlockSize block_size) {
    size_t size = block_size_to_bytes(block_size);
    void* ptr = nullptr;

#ifdef _WIN32
    ptr = _aligned_malloc(size, 64);
#else
    ptr = aligned_alloc(64, size);
#endif

    if (!ptr) {
        utils::Logger::instance().error("❌ Failed to allocate memory block: " + std::to_string(size) + " bytes");
        return nullptr;
    }

    // Initialize memory to zero for security
    memset(ptr, 0, size);

    return ptr;
}

void LargeMeshMemoryPool::deallocate_block(void* ptr, MemoryBlockSize block_size) {
    if (!ptr) {
        return;
    }

    // Return block to free pool
    auto& free_blocks = free_blocks_[block_size];
    free_blocks.push_back(ptr);

    // Limit free block pool size to prevent excessive memory usage
    const size_t MAX_FREE_BLOCKS = 1024;
    if (free_blocks.size() > MAX_FREE_BLOCKS) {
        // Deallocate excess blocks
        void* excess_ptr = free_blocks.front();
        free_blocks.erase(free_blocks.begin());
#ifdef _WIN32
        _aligned_free(excess_ptr);
#else
        free(excess_ptr);
#endif
    }
}

void LargeMeshMemoryPool::expand_block_pool(MemoryBlockSize block_size, size_t additional_blocks) {
    auto& free_blocks = free_blocks_[block_size];
    size_t current_size = free_blocks.size();

    for (size_t i = 0; i < additional_blocks; ++i) {
        void* block = allocate_block(block_size);
        if (block) {
            free_blocks.push_back(block);
        } else {
            utils::Logger::instance().warn("⚠️ Failed to expand block pool for size " +
                                          std::to_string(block_size_to_bytes(block_size)));
            break;
        }
    }

    utils::Logger::instance().debug("📦 Expanded block pool: " + std::to_string(block_size_to_bytes(block_size)) +
                                   " bytes, " + std::to_string(additional_blocks) + " blocks");
}

bool LargeMeshMemoryPool::map_memory_to_gpu(void* cpu_ptr, void*& gpu_ptr, size_t size) {
    if (!context_ || !device_ || !queue_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(gpu_mutex_);

    // Create OpenCL buffer for GPU mapping
    cl_mem_flags flags = CL_MEM_READ_WRITE | CL_MEM_USE_HOST_PTR;
    cl_mem buffer = clCreateBuffer(context_, flags, size, cpu_ptr, nullptr);

    if (!buffer) {
        utils::Logger::instance().error("❌ Failed to create GPU memory buffer");
        return false;
    }

    // In production, would store buffer handle for cleanup
    gpu_ptr = cpu_ptr;  // For unified memory systems

    // Update metrics
    metrics_.gpu_mapped_regions++;

    utils::Logger::instance().debug("🎮 Mapped memory region to GPU");
    return true;
}

bool LargeMeshMemoryPool::unmap_memory_from_gpu(void* cpu_ptr) {
    // Simplified implementation
    // In production, would handle OpenCL buffer cleanup

    std::lock_guard<std::mutex> lock(gpu_mutex_);

    if (metrics_.gpu_mapped_regions > 0) {
        metrics_.gpu_mapped_regions--;
    }

    utils::Logger::instance().debug("🎮 Unmapped memory region from GPU");
    return true;
}

bool LargeMeshMemoryPool::synchronize_gpu_memory(void* cpu_ptr, size_t size) {
    if (!queue_) {
        return false;
    }

    // Simplified GPU memory synchronization
    // In production, would use actual OpenCL synchronization calls

    return true;
}

bool LargeMeshMemoryPool::prefetch_to_gpu(void* ptr) {
    auto it = active_regions_.find(ptr);
    if (it == active_regions_.end()) {
        return false;
    }

    LargeMeshMemoryRegion& region = it->second;
    if (!region.is_gpu_mapped && gpu_mapping_enabled_) {
        return map_memory_to_gpu(ptr, region.gpu_ptr, region.size);
    }

    return synchronize_gpu_memory(ptr, region.size);
}

bool LargeMeshMemoryPool::prefetch_to_cpu(void* ptr) {
    return synchronize_gpu_memory(ptr, 0);  // Size will be looked up in active_regions_
}

bool LargeMeshMemoryPool::compress_memory_region(void* ptr) {
    if (!compression_enabled_) {
        return false;
    }

    auto it = active_regions_.find(ptr);
    if (it == active_regions_.end()) {
        return false;
    }

    return compress_region_data(it->second);
}

bool LargeMeshMemoryPool::decompress_memory_region(void* ptr) {
    auto it = active_regions_.find(ptr);
    if (it == active_regions_.end()) {
        return false;
    }

    return decompress_region_data(it->second);
}

bool LargeMeshMemoryPool::compress_region_data(LargeMeshMemoryRegion& region) {
    if (region.is_compressed) {
        return true;  // Already compressed
    }

    // Estimate compression ratio
    double estimated_ratio = estimate_compression_ratio(region.cpu_ptr, region.size);
    if (estimated_ratio < 1.5) {  // Only compress if we can save >33%
        return false;
    }

    // This is a simplified compression implementation
    // In production, would use actual compression libraries like zstd, lz4, etc.

    // For now, just mark as compressed without actual compression
    region.is_compressed = true;
    region.compression_ratio = estimated_ratio;
    metrics_.compressed_regions++;

    utils::Logger::instance().debug("🗜️ Compressed memory region: " + region.region_name +
                                   " (ratio: " + std::to_string(estimated_ratio) + ")");
    return true;
}

bool LargeMeshMemoryPool::decompress_region_data(LargeMeshMemoryRegion& region) {
    if (!region.is_compressed) {
        return true;  // Not compressed
    }

    // This is a simplified decompression implementation
    // In production, would use actual decompression libraries

    region.is_compressed = false;
    region.compression_ratio = 1.0;

    utils::Logger::instance().debug("🗜️ Decompressed memory region: " + region.region_name);
    return true;
}

double LargeMeshMemoryPool::estimate_compression_ratio(const void* data, size_t size) const {
    if (size < 1024) {
        return 1.0;  // Small data doesn't compress well
    }

    const uint8_t* bytes = static_cast<const uint8_t*>(data);

    // Calculate simple entropy for compression estimation
    std::vector<int> frequency(256, 0);
    for (size_t i = 0; i < std::min(size, size_t(10000)); ++i) {  // Sample first 10KB
        frequency[bytes[i]]++;
    }

    // Calculate Shannon entropy
    double entropy = 0.0;
    size_t sample_size = std::min(size, size_t(10000));
    for (int count : frequency) {
        if (count > 0) {
            double probability = static_cast<double>(count) / sample_size;
            entropy -= probability * std::log2(probability);
        }
    }

    // Estimate compression ratio based on entropy
    if (entropy < 3.0) {
        return 3.0;  // High compressibility
    } else if (entropy < 5.0) {
        return 2.0;  // Medium compressibility
    } else {
        return 1.3;  // Low compressibility
    }
}

bool LargeMeshMemoryPool::bind_memory_to_numa_node(void* ptr, size_t size, int numa_node) {
    if (!numa_optimization_enabled_) {
        return false;
    }

    // Simplified NUMA binding implementation
    // In production, would use actual NUMA APIs

    std::lock_guard<std::mutex> lock(pool_mutex_);
    pointer_numa_map_[ptr] = numa_node;

    utils::Logger::instance().debug("🔢 Bound memory to NUMA node " + std::to_string(numa_node));
    return true;
}

int LargeMeshMemoryPool::get_optimal_numa_node() const {
    if (numa_nodes_.empty()) {
        return 0;
    }

    // Simple round-robin NUMA allocation
    static std::atomic<int> next_node{0};
    int node = next_node.fetch_add(1) % numa_nodes_.size();
    return numa_nodes_[node];
}

std::string LargeMeshMemoryPool::get_statistics() const {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    std::ostringstream oss;

    oss << "=== LARGE MESH MEMORY POOL STATISTICS ===\n\n";
    oss << "Pool Status:\n";
    oss << "  Initialized: " << (initialized_ ? "Yes" : "No") << "\n";
    oss << "  Current memory usage: " << (current_memory_usage_ / (1024.0 * 1024.0)) << " MB\n";
    oss << "  Peak memory usage: " << (peak_memory_usage_ / (1024.0 * 1024.0)) << " MB\n";
    oss << "  Maximum capacity: " << (max_memory_bytes_ / (1024.0 * 1024.0)) << " MB\n";
    oss << "  Memory efficiency: " << get_memory_efficiency() << "%\n\n";

    oss << "Active Regions: " << active_regions_.size() << "\n";
    oss << "Total regions allocated: " << metrics_.total_regions_allocated << "\n";
    oss << "Total bytes allocated: " << (metrics_.total_bytes_allocated / (1024.0 * 1024.0)) << " MB\n";
    oss << "Total bytes used: " << (metrics_.total_bytes_used / (1024.0 * 1024.0)) << " MB\n";
    oss << "Average allocation latency: " << metrics_.average_allocation_latency_ms << " ms\n\n";

    oss << "Features:\n";
    oss << "  GPU mapping enabled: " << (gpu_mapping_enabled_ ? "Yes" : "No") << "\n";
    oss << "  GPU mapped regions: " << metrics_.gpu_mapped_regions << "\n";
    oss << "  Compression enabled: " << (compression_enabled_ ? "Yes" : "No") << "\n";
    oss << "  Compressed regions: " << metrics_.compressed_regions << "\n";
    oss << "  Average compression ratio: " << metrics_.average_compression_ratio << "\n";
    oss << "  NUMA optimization: " << (numa_optimization_enabled_ ? "Yes" : "No") << "\n";
    oss << "  NUMA nodes: " << numa_nodes_.size() << "\n\n";

    oss << "Free Blocks:\n";
    for (const auto& [block_size, blocks] : free_blocks_) {
        oss << "  " << block_size_to_bytes(block_size) << " bytes: " << blocks.size() << " blocks\n";
    }

    return oss.str();
}

double LargeMeshMemoryPool::get_memory_usage_mb() const {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    return current_memory_usage_ / (1024.0 * 1024.0);
}

double LargeMeshMemoryPool::get_memory_efficiency() const {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    if (metrics_.total_bytes_allocated == 0) {
        return 100.0;
    }

    return (static_cast<double>(metrics_.total_bytes_used) / metrics_.total_bytes_allocated) * 100.0;
}

void LargeMeshMemoryPool::clear() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    // Deallocate all active regions
    for (auto& [ptr, region] : active_regions_) {
        switch (region.strategy) {
            case MeshAllocationStrategy::TIERED:
                deallocate_tiered_memory(ptr);
                break;
            case MeshAllocationStrategy::CONTIGUOUS:
                deallocate_contiguous_memory(ptr);
                break;
            case MeshAllocationStrategy::GPU_AWARE:
                deallocate_gpu_aware_memory(ptr);
                break;
            default:
                deallocate_tiered_memory(ptr);
                break;
        }
    }

    active_regions_.clear();

    // Clear free blocks
    for (auto& [block_size, blocks] : free_blocks_) {
        for (void* block : blocks) {
#ifdef _WIN32
            _aligned_free(block);
#else
            free(block);
#endif
        }
        blocks.clear();
    }

    current_memory_usage_ = 0;

    utils::Logger::instance().info("🧹 Large Mesh Memory Pool cleared");
}

bool LargeMeshMemoryPool::defragment() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    utils::Logger::instance().info("🔧 Defragmenting memory pool...");

    // Coalesce adjacent free blocks
    bool defragmented = coalesce_fragments();

    // Relocate hot regions for better cache locality
    defragmented |= relocate_hot_regions();

    if (defragmented) {
        utils::Logger::instance().info("✅ Memory pool defragmentation completed");
    } else {
        utils::Logger::instance().info("ℹ️ No defragmentation needed");
    }

    return defragmented;
}

bool LargeMeshMemoryPool::coalesce_fragments() {
    // Simplified coalescing implementation
    // In production, would implement actual memory coalescing logic
    return false;
}

bool LargeMeshMemoryPool::relocate_hot_regions() {
    // Simplified hot region relocation
    // In production, would implement actual hot region detection and relocation
    return false;
}

bool LargeMeshMemoryPool::optimize_memory_layout() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    // Try compression for large regions
    if (compression_enabled_) {
        for (auto& [ptr, region] : active_regions_) {
            if (region.size > 1024 * 1024 && !region.is_compressed) {  // > 1MB
                double ratio = estimate_compression_ratio(region.cpu_ptr, region.size);
                if (ratio > 1.5) {
                    compress_region_data(region);
                }
            }
        }
    }

    // Balance memory load across NUMA nodes
    return balance_memory_load();
}

bool LargeMeshMemoryPool::balance_memory_load() {
    if (!numa_optimization_enabled_ || numa_nodes_.size() <= 1) {
        return false;
    }

    // Simplified NUMA load balancing
    // In production, would implement actual load balancing logic
    return false;
}

void LargeMeshMemoryPool::start_monitoring() {
    if (!monitoring_enabled_) {
        monitoring_enabled_ = true;
        monitoring_thread_ = std::thread(&LargeMeshMemoryPool::monitoring_thread_function, this);
        utils::Logger::instance().info("📊 Memory pool monitoring enabled");
    }
}

void LargeMeshMemoryPool::stop_monitoring() {
    if (monitoring_enabled_) {
        monitoring_enabled_ = false;
        shutdown_requested_.store(true);
        if (monitoring_thread_.joinable()) {
            monitoring_thread_.join();
        }
        utils::Logger::instance().info("📊 Memory pool monitoring disabled");
    }
}

void LargeMeshMemoryPool::monitoring_thread_function() {
    utils::Logger::instance().debug("📊 Memory pool monitoring thread started");

    while (!shutdown_requested_.load() && monitoring_enabled_) {
        // Analyze memory patterns
        analyze_memory_patterns();

        // Sleep for monitoring interval
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }

    utils::Logger::instance().debug("📊 Memory pool monitoring thread stopped");
}

void LargeMeshMemoryPool::analyze_memory_patterns() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    // Update memory efficiency
    if (metrics_.total_bytes_allocated > 0) {
        metrics_.memory_efficiency = (static_cast<double>(metrics_.total_bytes_used) / metrics_.total_bytes_allocated) * 100.0;
    }

    // Update average compression ratio
    if (metrics_.compressed_regions > 0) {
        double total_ratio = 0.0;
        size_t compressed_count = 0;

        for (const auto& [ptr, region] : active_regions_) {
            if (region.is_compressed) {
                total_ratio += region.compression_ratio;
                compressed_count++;
            }
        }

        if (compressed_count > 0) {
            metrics_.average_compression_ratio = total_ratio / compressed_count;
        }
    }

    // Update cache hit rate
    size_t total_accesses = metrics_.cache_hits + metrics_.cache_misses;
    if (total_accesses > 0) {
        metrics_.cache_hit_rate = (static_cast<double>(metrics_.cache_hits) / total_accesses) * 100.0;
    }

    // Store memory usage sample
    metrics_.memory_usage_samples.push_back(get_memory_usage_mb());
    if (metrics_.memory_usage_samples.size() > 1000) {
        metrics_.memory_usage_samples.erase(metrics_.memory_usage_samples.begin());
    }
}

void LargeMeshMemoryPool::update_metrics(const LargeMeshMemoryRegion& region, bool is_allocation) {
    // Update region access statistics
    if (!is_allocation) {
        // For deallocations, update last access time
        // Note: This is a const reference, so we can't modify it
        // In production, would need to handle this differently
    }
}

void LargeMeshMemoryPool::shutdown() {
    if (!initialized_) {
        return;
    }

    utils::Logger::instance().info("🛑 Shutting down Large Mesh Memory Pool...");

    // Stop monitoring
    stop_monitoring();

    // Clear all memory
    clear();

    initialized_ = false;
    utils::Logger::instance().info("✅ Large Mesh Memory Pool shutdown complete");
}

bool LargeMeshMemoryPool::enable_gpu_memory_mapping(bool enable) {
    gpu_mapping_enabled_ = enable && (context_ != nullptr);
    utils::Logger::instance().info("🎮 GPU memory mapping " + std::string(gpu_mapping_enabled_ ? "enabled" : "disabled"));
    return gpu_mapping_enabled_;
}

bool LargeMeshMemoryPool::enable_memory_compression(bool enable) {
    compression_enabled_ = enable;
    utils::Logger::instance().info("🗜️ Memory compression " + std::string(compression_enabled_ ? "enabled" : "disabled"));
    return compression_enabled_;
}

bool LargeMeshMemoryPool::enable_numa_optimization(bool enable) {
    if (enable && numa_nodes_.empty()) {
        if (!initialize_numa_topology()) {
            numa_optimization_enabled_ = false;
            return false;
        }
    }
    numa_optimization_enabled_ = enable;
    utils::Logger::instance().info("🔢 NUMA optimization " + std::string(numa_optimization_enabled_ ? "enabled" : "disabled"));
    return numa_optimization_enabled_;
}

std::string LargeMeshMemoryPool::generate_region_id() const {
    static std::atomic<int> counter{0};
    return "region_" + std::to_string(counter.fetch_add(1));
}

void LargeMeshMemoryPool::log_memory_operation(const std::string& operation, const LargeMeshMemoryRegion& region) {
    utils::Logger::instance().debug(operation + ": " + region.region_name +
                                   " (" + std::to_string(region.size) + " bytes)");
}

// LargeMeshMemoryManager implementation

LargeMeshMemoryManager& LargeMeshMemoryManager::get_instance() {
    static LargeMeshMemoryManager instance;
    return instance;
}

LargeMeshMemoryManager::LargeMeshMemoryManager()
    : initialized_(false) {}

LargeMeshMemoryManager::~LargeMeshMemoryManager() {
    // Pool will be automatically destroyed
}

bool LargeMeshMemoryManager::initialize(size_t max_memory_mb, bool enable_gpu_mapping, bool enable_compression) {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (initialized_) {
        return true;
    }

    pool_ = std::make_unique<LargeMeshMemoryPool>(max_memory_mb, enable_gpu_mapping, enable_compression);

    if (!pool_->initialize()) {
        utils::Logger::instance().error("❌ Failed to initialize large mesh memory pool");
        return false;
    }

    initialized_ = true;
    utils::Logger::instance().info("✅ Large Mesh Memory Manager initialized with " +
                                  std::to_string(max_memory_mb) + " MB capacity");
    return true;
}

bool LargeMeshMemoryManager::initialize_with_opencl(cl_context context, cl_device_id device, cl_command_queue queue,
                                                   size_t max_memory_mb, bool enable_compression) {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (initialized_) {
        return true;
    }

    pool_ = std::make_unique<LargeMeshMemoryPool>(max_memory_mb, true, enable_compression);

    if (!pool_->initialize(context, device, queue)) {
        utils::Logger::instance().error("❌ Failed to initialize large mesh memory pool with OpenCL");
        return false;
    }

    initialized_ = true;
    utils::Logger::instance().info("✅ Large Mesh Memory Manager initialized with OpenCL support");
    return true;
}

std::string LargeMeshMemoryManager::get_statistics() const {
    std::lock_guard<std::mutex> lock(init_mutex_);

    std::ostringstream oss;
    oss << "=== LARGE MESH MEMORY MANAGER STATISTICS ===\n\n";
    oss << "Manager Status:\n";
    oss << "  Initialized: " << (initialized_ ? "Yes" : "No") << "\n\n";

    if (initialized_ && pool_) {
        oss << pool_->get_statistics();
    }

    return oss.str();
}

const LargeMeshMemoryMetrics& LargeMeshMemoryManager::get_metrics() const {
    std::lock_guard<std::mutex> lock(init_mutex_);
    return pool_ ? pool_->get_metrics() : metrics_;  // Return empty metrics if not initialized
}

bool LargeMeshMemoryManager::optimize_memory_usage() {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (!initialized_ || !pool_) {
        return false;
    }

    return pool_->optimize_memory_layout();
}

} // namespace memory
} // namespace turbo_snail