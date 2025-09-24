/**
 * @file cache_optimization_system.hpp
 * @brief Advanced Cache Optimization System for 3D Slicing Performance
 *
 * Comprehensive cache optimization system that intelligently manages memory caching
 * strategies for maximum performance in 3D mesh processing and slicing operations.
 * Features include adaptive caching algorithms, predictive loading, memory pressure
 * management, and performance-aware cache policies.
 *
 * Key Features:
 * - Multi-tier caching (CPU, GPU, compressed, network)
 * - Adaptive cache algorithms based on usage patterns
 * - Predictive caching with AI-driven content prediction
 * - Memory pressure-aware eviction policies
 * - Quality-of-service (QoS) for real-time responsiveness
 * - Hot/cold data separation for optimal memory usage
 * - Cross-system cache coordination and synchronization
 * - Performance monitoring and auto-optimization
 * - Zero-copy sharing between cache tiers
 * - NUMA-aware cache placement
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "large_mesh_memory_pool.hpp"
#include "progressive_loading_system.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <chrono>
#include <functional>
#include <queue>
#include <list>
#include <bitset>

namespace turbo_snail {
namespace performance {

/**
 * @brief Cache types and tiers
 */
enum class CacheType {
    COMPUTE_RESULT,      // Cached computation results (slicing, etc.)
    GEOMETRY_DATA,       // Raw geometry and mesh data
    SPATIAL_INDEX,       // BVH, octree, and spatial structures
    TEXTURE_MATERIAL,    // Textures and material properties
    GCODE_FRAGMENT,     // Partial G-code generation results
    DERIVED_DATA,        // Derived geometric properties
    USER_INTERACTION,    // User interaction state and history
    SYSTEM_STATE        // Application state and configuration
};

/**
 * @brief Cache tiers in the memory hierarchy
 */
enum class CacheTier {
    L1_CPU,             // CPU L1 cache (fastest, smallest)
    L2_CPU,             // CPU L2 cache
    L3_CPU,             // CPU L3 cache
    RAM,                // System RAM
    GPU_MEMORY,         // GPU VRAM
    COMPRESSED_RAM,     // Compressed in RAM
    SSD_CACHE,          // SSD-based cache
    NETWORK_CACHE       // Network/distributed cache
};

/**
 * @brief Cache eviction strategies
 */
enum class EvictionStrategy {
    LRU,                // Least Recently Used
    LFU,                // Least Frequently Used
    ARC,                // Adaptive Replacement Cache
    MQ,                 // Multi-Queue
    LIRS,               // Low Inter-reference Recency Set
    CLOCK,              // Clock algorithm
    RANDOM,             // Random replacement
    ADAPTIVE,           // Automatically selects best strategy
    CUSTOM             // Custom eviction policy
};

/**
 * @brief Cache access patterns
 */
enum class AccessPattern {
    SEQUENTIAL,         // Linear access pattern
    RANDOM,             // Random access pattern
    LOCALITY_TEMPORAL,   // Temporal locality
    LOCALITY_SPATIAL,   // Spatial locality
    BURST,             // Burst access pattern
    PERIODIC,          // Periodic access pattern
    UNKNOWN            // Unknown/unclassified pattern
};

/**
 * @brief Cache entry with comprehensive metadata
 */
template<typename T>
struct CacheEntry {
    // Core data
    std::shared_ptr<T> data;
    std::string key;
    CacheType type;
    CacheTier tier;

    // Size and memory information
    size_t data_size_bytes = 0;
    size_t memory_overhead = 0;
    double compression_ratio = 1.0;

    // Access patterns and statistics
    std::atomic<size_t> access_count{0};
    std::chrono::steady_clock::time_point creation_time;
    std::chrono::steady_clock::time_point last_access_time;
    std::chrono::steady_clock::time_point last_modified_time;

    // Access pattern tracking
    AccessPattern detected_pattern = AccessPattern::UNKNOWN;
    std::vector<std::chrono::steady_clock::time_point> access_history;
    std::bitset<64> access_bitmap{0};  // Bit pattern of recent accesses

    // Quality and performance
    double quality_score = 1.0;
    double access_frequency = 0.0;
    double reuse_distance = 0.0;
    double prefetch_score = 0.0;

    // Relationships and dependencies
    std::vector<std::string> dependencies;
    std::vector<std::string> dependents;
    bool is_compressed = false;
    bool is_gpu_resident = false;

    // Eviction metadata
    double eviction_score = 0.0;
    bool pinned = false;  // Prevents eviction
    bool dirty = false;   // Needs write-back
    bool shared = false;  // Shared across contexts

    // Cost and benefit analysis
    double computation_cost = 0.0;  // Cost to recompute
    double access_benefit = 0.0;     // Benefit of keeping in cache
    double eviction_cost = 0.0;     // Cost to evict and reload

    CacheEntry() : creation_time(std::chrono::steady_clock::now()),
                   last_access_time(std::chrono::steady_clock::now()),
                   last_modified_time(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Cache configuration parameters
 */
struct CacheConfig {
    // Size limits per tier (in MB)
    std::unordered_map<CacheTier, size_t> tier_limits = {
        {CacheTier::L1_CPU, 1},           // 1MB L1
        {CacheTier::L2_CPU, 4},           // 4MB L2
        {CacheTier::L3_CPU, 16},          // 16MB L3
        {CacheTier::RAM, 2048},           // 2GB RAM
        {CacheTier::GPU_MEMORY, 1024},    // 1GB GPU
        {CacheTier::COMPRESSED_RAM, 4096}, // 4GB compressed
        {CacheTier::SSD_CACHE, 16384},    // 16GB SSD
        {CacheTier::NETWORK_CACHE, 32768} // 32GB network
    };

    // Cache policies
    EvictionStrategy eviction_strategy = EvictionStrategy::ADAPTIVE;
    bool enable_compression = true;
    size_t compression_threshold_bytes = 1024;  // Compress entries larger than this
    double compression_level = 6;

    // Performance tuning
    bool enable_prefetching = true;
    double prefetch_threshold = 0.7;  // Prefetch when confidence > this
    size_t max_prefetch_per_second = 10;
    bool enable_adaptive_tiering = true;
    double tier_migration_threshold = 0.8;

    // Quality of service
    bool enable_qos = true;
    double max_cache_latency_ms = 2.0;  // Maximum acceptable cache latency
    double min_hit_rate = 0.85;         // Minimum acceptable hit rate

    // Monitoring and adaptation
    bool enable_auto_optimization = true;
    size_t optimization_interval_seconds = 60;
    double memory_pressure_threshold = 0.8;  // Start evicting at 80% memory usage
    bool enable_pattern_detection = true;
    size_t pattern_history_size = 1000;

    // NUMA and GPU optimization
    bool enable_numa_awareness = true;
    bool enable_gpu_aware_placement = true;
    double gpu_memory_ratio = 0.6;

    // Specialized caches
    bool enable_geometry_cache = true;
    bool enable_computation_cache = true;
    bool enable_spatial_index_cache = true;
};

/**
 * @brief Cache performance metrics
 */
struct CacheMetrics {
    // Basic statistics
    size_t total_entries = 0;
    size_t total_hits = 0;
    size_t total_misses = 0;
    double hit_rate = 0.0;
    double miss_rate = 0.0;

    // Performance metrics
    double average_access_time_ns = 0.0;
    double min_access_time_ns = std::numeric_limits<double>::max();
    double max_access_time_ns = 0.0;
    double average_eviction_time_ns = 0.0;

    // Memory usage
    size_t total_memory_usage = 0;
    size_t peak_memory_usage = 0;
    double memory_efficiency = 0.0;
    size_t compressed_entries = 0;
    double average_compression_ratio = 1.0;

    // Tier-specific metrics
    std::unordered_map<CacheTier, size_t> tier_entries;
    std::unordered_map<CacheTier, size_t> tier_memory_usage;
    std::unordered_map<CacheTier, double> tier_hit_rates;

    // Pattern analysis
    std::unordered_map<AccessPattern, size_t> pattern_counts;
    AccessPattern most_common_pattern = AccessPattern::UNKNOWN;
    double pattern_detection_accuracy = 0.0;

    // Prefetching metrics
    size_t prefetch_attempts = 0;
    size_t prefetch_hits = 0;
    double prefetch_accuracy = 0.0;
    double average_prefetch_time_ns = 0.0;

    // Quality metrics
    double average_quality_score = 0.0;
    size_t quality_upgrades = 0;
    size_t quality_downgrades = 0;

    // Adaptation metrics
    size_t strategy_changes = 0;
    size_t tier_migrations = 0;
    double adaptation_efficiency = 0.0;
};

/**
 * @brief Cache optimization system
 */
template<typename T>
class CacheOptimizationSystem {
public:
    /**
     * @brief Constructor
     * @param config Cache configuration
     */
    explicit CacheOptimizationSystem(const CacheConfig& config = CacheConfig{});

    /**
     * @brief Destructor
     */
    ~CacheOptimizationSystem();

    /**
     * @brief Initialize the cache system
     * @param memory_pool Memory pool for allocations
     * @param gpu_manager GPU acceleration manager
     * @return true if initialization successful
     */
    bool initialize(LargeMeshMemoryPool* memory_pool = nullptr,
                   gpu::GPUAccelerationManager* gpu_manager = nullptr);

    /**
     * @brief Insert data into cache
     * @param key Cache key
     * @param data Data to cache
     * @param type Cache type
     * @param preferred_tier Preferred cache tier
     * @return true if insertion successful
     */
    bool insert(const std::string& key,
                std::shared_ptr<T> data,
                CacheType type,
                CacheTier preferred_tier = CacheTier::RAM);

    /**
     * @brief Retrieve data from cache
     * @param key Cache key
     * @return Cached data or nullptr if not found
     */
    std::shared_ptr<T> get(const std::string& key);

    /**
     * @brief Check if key exists in cache
     * @param key Cache key
     * @return true if key exists
     */
    bool contains(const std::string& key) const;

    /**
     * @brief Remove entry from cache
     * @param key Cache key
     * @return true if removal successful
     */
    bool remove(const std::string& key);

    /**
     * @brief Clear entire cache
     */
    void clear();

    /**
     * @brief Pin entry in cache (prevent eviction)
     * @param key Cache key
     * @param pinned Whether to pin
     * @return true if successful
     */
    bool pin(const std::string& key, bool pinned = true);

    /**
     * @brief Prefetch data based on prediction
     * @param predicted_keys Keys likely to be needed soon
     * @param confidence Confidence level (0.0 to 1.0)
     */
    void prefetch(const std::vector<std::string>& predicted_keys, double confidence = 0.8);

    /**
     * @brief Update cache entry access patterns
     * @param key Cache key
     * @param access_time Time of access
     */
    void update_access_pattern(const std::string& key,
                              const std::chrono::steady_clock::time_point& access_time);

    /**
     * @brief Get cache performance metrics
     * @return Reference to metrics
     */
    const CacheMetrics& get_metrics() const { return metrics_; }

    /**
     * @brief Optimize cache configuration and policies
     */
    void optimize_cache();

    /**
     * @brief Handle memory pressure
     * @param required_memory_bytes Memory required in bytes
     * @return true if memory was freed successfully
     */
    bool handle_memory_pressure(size_t required_memory_bytes);

    /**
     * @brief Migrate entry between cache tiers
     * @param key Cache key
     * @param target_tier Target cache tier
     * @return true if migration successful
     */
    bool migrate_tier(const std::string& key, CacheTier target_tier);

    /**
     * @brief Get entries by type
     * @param type Cache type
     * @return Vector of cache entries
     */
    std::vector<std::string> get_keys_by_type(CacheType type) const;

    /**
     * @brief Get cache hit rate for specific type
     * @param type Cache type
     * @return Hit rate (0.0 to 1.0)
     */
    double get_hit_rate_by_type(CacheType type) const;

    /**
     * @brief Set cache configuration
     * @param config New configuration
     */
    void set_configuration(const CacheConfig& config);

    /**
     * @brief Get cache statistics as formatted string
     * @return Statistics string
     */
    std::string get_statistics_string() const;

    /**
     * @brief Validate cache integrity
     * @return true if cache is valid
     */
    bool validate_cache() const;

private:
    // Cache storage
    std::unordered_map<std::string, std::shared_ptr<CacheEntry<T>>> cache_;
    std::unordered_map<CacheType, std::list<std::string>> type_index_;
    std::unordered_map<CacheTier, std::list<std::string>> tier_index_;

    // Eviction policies
    std::list<std::string> lru_list_;
    std::unordered_map<std::string, typename std::list<std::string>::iterator> lru_iterators_;

    // Threading and synchronization
    mutable std::mutex cache_mutex_;
    std::thread optimization_thread_;
    std::thread prefetch_thread_;
    std::atomic<bool> shutdown_requested_{false};

    // Configuration and external dependencies
    CacheConfig config_;
    LargeMeshMemoryPool* memory_pool_;
    gpu::GPUAccelerationManager* gpu_manager_;

    // Performance monitoring
    CacheMetrics metrics_;
    std::thread monitoring_thread_;
    bool monitoring_enabled_;

    // Pattern detection
    std::unordered_map<std::string, std::vector<std::chrono::steady_clock::time_point>> access_patterns_;
    AccessPattern detect_access_pattern(const std::string& key) const;

    // Internal operations
    bool insert_to_tier(const std::string& key, CacheTier tier);
    void evict_from_tier(CacheTier tier, size_t required_space);
    std::shared_ptr<CacheEntry<T>> create_entry(const std::string& key,
                                               std::shared_ptr<T> data,
                                               CacheType type);
    void update_metrics(const std::string& key, bool hit, double access_time_ns);

    // Eviction strategies
    void evict_lru(size_t count);
    void evict_lfu(size_t count);
    void evict_adaptive(size_t count);
    double calculate_eviction_score(const std::shared_ptr<CacheEntry<T>>& entry) const;

    // Compression and optimization
    bool compress_entry(std::shared_ptr<CacheEntry<T>>& entry);
    bool decompress_entry(std::shared_ptr<CacheEntry<T>>& entry);
    void optimize_entry_placement(std::shared_ptr<CacheEntry<T>>& entry);

    // Prefetching and prediction
    void prefetch_worker_function();
    std::vector<std::string> predict_accesses(const std::string& current_key);
    double calculate_prefetch_confidence(const std::string& key) const;

    // Background processing
    void optimization_worker_function();
    void monitoring_worker_function();
    void periodic_cleanup();

    // Memory management
    size_t calculate_entry_size(const std::shared_ptr<CacheEntry<T>>& entry) const;
    void balance_tier_memory();
    void handle_memory_pressure_internal();

    // Utility functions
    std::string generate_tier_key(CacheTier tier, const std::string& key) const;
    CacheTier determine_optimal_tier(const std::shared_ptr<CacheEntry<T>>& entry) const;
    void log_cache_operation(const std::string& operation, const std::string& key, bool success);
};

/**
 * @brief Specialized cache for geometry data
 */
class GeometryCacheSystem {
public:
    /**
     * @brief Get singleton instance
     * @return Reference to geometry cache system
     */
    static GeometryCacheSystem& get_instance();

    /**
     * @brief Initialize geometry cache
     * @param config Cache configuration
     * @return true if initialization successful
     */
    bool initialize(const CacheConfig& config = CacheConfig{});

    /**
     * @brief Cache mesh data
     * @param mesh_id Unique mesh identifier
     * @param mesh Mesh data
     * @return true if cached successfully
     */
    bool cache_mesh(const std::string& mesh_id, std::shared_ptr<geometry::Mesh> mesh);

    /**
     * @brief Retrieve cached mesh
     * @param mesh_id Mesh identifier
     * @return Cached mesh or nullptr
     */
    std::shared_ptr<geometry::Mesh> get_mesh(const std::string& mesh_id);

    /**
     * @brief Cache spatial index
     * @param index_id Unique index identifier
     * @param index Spatial index data
     * @return true if cached successfully
     */
    bool cache_spatial_index(const std::string& index_id, std::shared_ptr<void> index);

    /**
     * @brief Get cache statistics
     * @return Formatted statistics string
     */
    std::string get_statistics() const;

private:
    GeometryCacheSystem();
    ~GeometryCacheSystem();

    std::unique_ptr<CacheOptimizationSystem<geometry::Mesh>> mesh_cache_;
    std::unique_ptr<CacheOptimizationSystem<void>> spatial_cache_;
    bool initialized_;
    mutable std::mutex init_mutex_;

    // Delete copy constructor and assignment operator
    GeometryCacheSystem(const GeometryCacheSystem&) = delete;
    GeometryCacheSystem& operator=(const GeometryCacheSystem&) = delete;
};

/**
 * @brief Computation result cache for expensive operations
 */
class ComputationCacheSystem {
public:
    /**
     * @brief Get singleton instance
     * @return Reference to computation cache system
     */
    static ComputationCacheSystem& get_instance();

    /**
     * @brief Initialize computation cache
     * @param config Cache configuration
     * @return true if initialization successful
     */
    bool initialize(const CacheConfig& config = CacheConfig{});

    /**
     * @brief Cache slicing result
     * @param computation_hash Unique hash of computation parameters
     * @param result Slicing result
     * @param computation_cost_ms Time taken for computation
     * @return true if cached successfully
     */
    bool cache_slicing_result(const std::string& computation_hash,
                             std::shared_ptr<void> result,
                             double computation_cost_ms);

    /**
     * @brief Retrieve cached slicing result
     * @param computation_hash Computation hash
     * @return Cached result or nullptr
     */
    std::shared_ptr<void> get_slicing_result(const std::string& computation_hash);

    /**
     * @brief Invalidate cache entries based on input changes
     * @param input_dependencies List of dependent input hashes
     */
    void invalidate_dependencies(const std::vector<std::string>& input_dependencies);

private:
    ComputationCacheSystem();
    ~ComputationCacheSystem();

    std::unique_ptr<CacheOptimizationSystem<void>> computation_cache_;
    std::unordered_map<std::string, std::vector<std::string>> dependency_graph_;
    bool initialized_;
    mutable std::mutex init_mutex_;

    // Delete copy constructor and assignment operator
    ComputationCacheSystem(const ComputationCacheSystem&) = delete;
    ComputationCacheSystem& operator=(const ComputationCacheSystem&) = delete;
};

} // namespace performance
} // namespace turbo_snail