#ifndef MAKO_MEMORY_MANAGER_HPP
#define MAKO_MEMORY_MANAGER_HPP

#include <memory>
#include <vector>
#include <unordered_map>
#include <functional>
#include <atomic>
#include <mutex>
#include <string>
#include <chrono>

namespace mako::core::system {

/**
 * @brief Enterprise-level memory management system for large-scale 3D printing models
 * 
 * Features:
 * - Streaming processing for 1GB+ files
 * - Memory-mapped file access
 * - Progressive mesh loading
 * - Out-of-core algorithms for massive models
 * - Memory defragmentation and pool recycling
 * - Real-time memory pressure monitoring
 * - Automatic garbage collection and cleanup
 */
class MemoryManager {
public:
    enum class AllocationStrategy {
        STANDARD,           // Normal heap allocation
        MEMORY_MAPPED,      // Memory-mapped files for large data
        STREAMING,          // Stream processing with limited memory
        POOLED,            // Memory pool allocation for frequent allocations
        OUT_OF_CORE        // Disk-based processing for massive datasets
    };

    enum class MemoryPressureLevel {
        LOW = 0,           // < 50% memory usage
        MODERATE = 1,      // 50-70% memory usage  
        HIGH = 2,          // 70-85% memory usage
        CRITICAL = 3,      // 85-95% memory usage
        EMERGENCY = 4      // > 95% memory usage
    };

    struct MemoryStats {
        size_t total_system_memory_mb;
        size_t available_memory_mb;
        size_t used_memory_mb;
        size_t peak_memory_mb;
        size_t mako_allocated_mb;
        size_t memory_mapped_mb;
        size_t pool_allocated_mb;
        double fragmentation_ratio;
        MemoryPressureLevel pressure_level;
        size_t gc_collections_count;
        std::chrono::system_clock::time_point last_gc_time;
    };

    struct StreamingConfig {
        size_t chunk_size_mb = 64;         // Size of each streaming chunk
        size_t max_chunks_in_memory = 4;   // Maximum chunks to keep in memory
        size_t prefetch_chunks = 2;        // Number of chunks to prefetch
        bool enable_compression = true;    // Compress inactive chunks
        bool enable_caching = true;        // Cache frequently accessed chunks
    };

    template<typename T>
    class ManagedArray {
    public:
        ManagedArray(size_t size, AllocationStrategy strategy = AllocationStrategy::STANDARD);
        ~ManagedArray();

        T& operator[](size_t index);
        const T& operator[](size_t index) const;
        
        size_t size() const { return size_; }
        T* data() { return data_; }
        const T* data() const { return data_; }

        // Streaming operations
        void prefetch_range(size_t start, size_t count);
        void release_range(size_t start, size_t count);
        bool is_range_loaded(size_t start, size_t count) const;

    private:
        T* data_;
        size_t size_;
        AllocationStrategy strategy_;
        std::unique_ptr<class ManagedArrayImpl> impl_;
    };

    static MemoryManager& instance();

    // Core memory management
    void* allocate(size_t size_bytes, AllocationStrategy strategy = AllocationStrategy::STANDARD);
    void deallocate(void* ptr, size_t size_bytes);
    void* reallocate(void* ptr, size_t old_size, size_t new_size);

    // Memory-mapped file operations
    void* map_file(const std::string& file_path, size_t offset = 0, size_t length = 0);
    void unmap_file(void* mapped_ptr, size_t length);
    bool is_file_mapped(const std::string& file_path) const;

    // Memory pools
    void create_memory_pool(const std::string& pool_name, size_t block_size, size_t initial_blocks = 100);
    void* allocate_from_pool(const std::string& pool_name);
    void deallocate_to_pool(const std::string& pool_name, void* ptr);
    void destroy_memory_pool(const std::string& pool_name);

    // Streaming operations
    template<typename T>
    std::unique_ptr<ManagedArray<T>> create_streaming_array(size_t total_elements, const StreamingConfig& config = {});
    
    void set_streaming_config(const StreamingConfig& config);
    StreamingConfig get_streaming_config() const;

    // Memory monitoring and pressure management
    MemoryStats get_memory_stats() const;
    MemoryPressureLevel get_pressure_level() const;
    void register_pressure_callback(std::function<void(MemoryPressureLevel)> callback);
    void force_garbage_collection();

    // Out-of-core operations
    class OutOfCoreProcessor {
    public:
        template<typename InputType, typename OutputType>
        void process_large_dataset(
            const std::string& input_path,
            const std::string& output_path,
            std::function<OutputType(const InputType&)> processor,
            size_t max_memory_mb = 1024
        );

        template<typename DataType>
        void sort_large_dataset(
            const std::string& file_path,
            std::function<bool(const DataType&, const DataType&)> comparator,
            size_t max_memory_mb = 1024
        );
    };

    OutOfCoreProcessor& get_out_of_core_processor();

    // Memory optimization
    void defragment_memory();
    void optimize_memory_layout();
    void set_memory_limit(size_t max_memory_mb);
    void enable_auto_cleanup(bool enabled);

    // Diagnostics and profiling
    std::string generate_memory_report() const;
    void start_memory_profiling(const std::string& operation_name);
    void end_memory_profiling(const std::string& operation_name);
    void export_profiling_data(const std::string& file_path) const;

    // Large model handling
    struct LargeModelConfig {
        size_t max_triangles_in_memory = 1000000;  // 1M triangles max in memory
        size_t triangle_chunk_size = 100000;       // 100K triangles per chunk
        bool enable_mesh_simplification = true;   // Simplify for memory pressure
        bool enable_level_of_detail = true;       // Use LOD for distant geometry
        double simplification_ratio = 0.8;        // Reduce to 80% triangles under pressure
    };

    void configure_large_model_handling(const LargeModelConfig& config);
    bool can_handle_model_size(size_t triangle_count, size_t estimated_memory_mb) const;
    AllocationStrategy recommend_strategy_for_model(size_t triangle_count) const;

private:
    MemoryManager();
    ~MemoryManager();
    MemoryManager(const MemoryManager&) = delete;
    MemoryManager& operator=(const MemoryManager&) = delete;

    // Internal state
    mutable std::mutex mutex_;
    std::atomic<size_t> total_allocated_{0};
    std::atomic<size_t> peak_allocated_{0};
    
    // Memory tracking
    std::unordered_map<void*, size_t> allocation_sizes_;
    std::unordered_map<std::string, void*> mapped_files_;
    std::unordered_map<std::string, std::unique_ptr<class MemoryPool>> memory_pools_;
    
    // Configuration
    StreamingConfig streaming_config_;
    LargeModelConfig large_model_config_;
    size_t memory_limit_mb_ = 8192; // 8GB default
    bool auto_cleanup_enabled_ = true;
    
    // Monitoring
    std::vector<std::function<void(MemoryPressureLevel)>> pressure_callbacks_;
    std::unordered_map<std::string, std::vector<size_t>> profiling_data_;
    
    // Out-of-core processor
    std::unique_ptr<OutOfCoreProcessor> out_of_core_processor_;

    // Internal methods
    void update_pressure_level();
    void trigger_cleanup_if_needed();
    void check_memory_limits();
    size_t get_system_available_memory() const;
    void defragment_pools();
};

// RAII memory scope guard
class MemoryScope {
public:
    explicit MemoryScope(const std::string& name);
    ~MemoryScope();

    void checkpoint(const std::string& description = "");
    size_t get_allocated_in_scope() const;

private:
    std::string name_;
    size_t initial_allocated_;
    std::chrono::system_clock::time_point start_time_;
};

// Convenience macros
#define MAKO_MEMORY_SCOPE(name) \
    mako::core::system::MemoryScope __memory_scope(name)

#define MAKO_MEMORY_CHECKPOINT(desc) \
    __memory_scope.checkpoint(desc)

} // namespace mako::core::system

#endif // MAKO_MEMORY_MANAGER_HPP