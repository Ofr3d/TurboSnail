/**
 * @file cache_types.hpp
 * @brief Core caching system types and definitions for TurboSnail
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <variant>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <filesystem>
#include <sstream>
#include <functional>
#include <map>
#include <set>
#include <list>
#include <queue>

namespace turbo_snail {
namespace cache {

/**
 * @brief Cache entry metadata and statistics
 */
struct CacheEntryMetadata {
    std::string key;
    size_t size_bytes = 0;
    std::chrono::steady_clock::time_point created_at;
    std::chrono::steady_clock::time_point last_accessed;
    std::chrono::steady_clock::time_point expires_at;
    uint64_t access_count = 0;
    double hit_rate = 0.0;
    std::string content_type;
    std::set<std::string> dependencies;
    int priority = 0; // Higher priority = less likely to be evicted
    bool compressed = false;
    bool encrypted = false;

    // Additional metadata for different content types
    std::unordered_map<std::string, std::string> attributes;
};

/**
 * @brief Cache entry containing data and metadata
 */
template<typename T>
struct CacheEntry {
    T data;
    CacheEntryMetadata metadata;

    CacheEntry(T&& data, CacheEntryMetadata meta)
        : data(std::move(data)), metadata(std::move(meta)) {}
};

/**
 * @brief Cache configuration parameters
 */
struct CacheConfig {
    // L1 (Memory) Cache Settings
    size_t l1_max_size_mb = 512;    // 512MB default
    size_t l1_max_entries = 10000;
    double l1_eviction_threshold = 0.9; // Start eviction at 90% capacity

    // L2 (Disk) Cache Settings
    size_t l2_max_size_gb = 10;     // 10GB default
    std::filesystem::path l2_cache_dir = "cache/l2";
    bool l2_enable_compression = true;
    bool l2_enable_encryption = false;
    std::string l2_encryption_key = "";

    // L3 (Archive) Cache Settings
    size_t l3_max_size_gb = 100;    // 100GB default
    std::filesystem::path l3_cache_dir = "cache/l3";
    bool l3_enable_compression = true;
    std::string l3_compression_level = "medium"; // fast, medium, best

    // General Settings
    bool enable_predictive_caching = true;
    bool enable_background_cleanup = true;
    int cleanup_interval_seconds = 3600; // 1 hour
    int default_ttl_hours = 24; // Time to live
    bool enable_deduplication = true;

    // Performance Settings
    int max_concurrent_operations = 8;
    bool enable_parallel_access = true;
    double prefetch_threshold = 0.8; // Prefetch when hit rate > 80%

    // Cache Key Settings
    bool include_file_timestamps = true;
    bool include_parameter_hashes = true;
    std::string key_salt = "turbo_snail_cache_v1";
};

/**
 * @brief Cache statistics and performance metrics
 */
struct CacheStatistics {
    // Overall Statistics
    std::atomic<uint64_t> total_requests{0};
    std::atomic<uint64_t> total_hits{0};
    std::atomic<uint64_t> total_misses{0};
    std::atomic<uint64_t> total_evictions{0};
    std::atomic<uint64_t> total_insertions{0};
    std::atomic<uint64_t> total_deletions{0};

    // L1 Statistics
    std::atomic<uint64_t> l1_hits{0};
    std::atomic<uint64_t> l1_misses{0};
    std::atomic<uint64_t> l1_evictions{0};
    std::atomic<size_t> l1_current_entries{0};
    std::atomic<size_t> l1_current_bytes{0};

    // L2 Statistics
    std::atomic<uint64_t> l2_hits{0};
    std::atomic<uint64_t> l2_misses{0};
    std::atomic<uint64_t> l2_evictions{0};
    std::atomic<size_t> l2_current_entries{0};
    std::atomic<size_t> l2_current_bytes{0};

    // L3 Statistics
    std::atomic<uint64_t> l3_hits{0};
    std::atomic<uint64_t> l3_misses{0};
    std::atomic<uint64_t> l3_evictions{0};
    std::atomic<size_t> l3_current_entries{0};
    std::atomic<size_t> l3_current_bytes{0};

    // Performance Metrics
    std::atomic<double> average_access_time_ms{0.0};
    std::atomic<double> total_saved_time_ms{0.0}; // Time saved by cache hits
    std::atomic<uint64_t> bytes_served_from_cache{0};
    std::atomic<uint64_t> compression_ratio_numerator{0};
    std::atomic<uint64_t> compression_ratio_denominator{0};

    // Predictive Caching Stats
    std::atomic<uint64_t> predictive_hits{0};
    std::atomic<uint64_t> predictive_misses{0};
    std::atomic<uint64_t> prefetch_operations{0};

    // Reset statistics
    void reset() {
        total_requests.store(0);
        total_hits.store(0);
        total_misses.store(0);
        total_evictions.store(0);
        total_insertions.store(0);
        total_deletions.store(0);

        l1_hits.store(0);
        l1_misses.store(0);
        l1_evictions.store(0);
        l1_current_entries.store(0);
        l1_current_bytes.store(0);

        l2_hits.store(0);
        l2_misses.store(0);
        l2_evictions.store(0);
        l2_current_entries.store(0);
        l2_current_bytes.store(0);

        l3_hits.store(0);
        l3_misses.store(0);
        l3_evictions.store(0);
        l3_current_entries.store(0);
        l3_current_bytes.store(0);

        average_access_time_ms.store(0.0);
        total_saved_time_ms.store(0.0);
        bytes_served_from_cache.store(0);
        compression_ratio_numerator.store(0);
        compression_ratio_denominator.store(0);

        predictive_hits.store(0);
        predictive_misses.store(0);
        prefetch_operations.store(0);
    }

    // Calculate hit rates
    double overall_hit_rate() const {
        uint64_t total = total_requests.load();
        return total > 0 ? static_cast<double>(total_hits.load()) / total : 0.0;
    }

    double l1_hit_rate() const {
        uint64_t l1_total = l1_hits.load() + l1_misses.load();
        return l1_total > 0 ? static_cast<double>(l1_hits.load()) / l1_total : 0.0;
    }

    double l2_hit_rate() const {
        uint64_t l2_total = l2_hits.load() + l2_misses.load();
        return l2_total > 0 ? static_cast<double>(l2_hits.load()) / l2_total : 0.0;
    }

    double l3_hit_rate() const {
        uint64_t l3_total = l3_hits.load() + l3_misses.load();
        return l3_total > 0 ? static_cast<double>(l3_hits.load()) / l3_total : 0.0;
    }

    double predictive_hit_rate() const {
        uint64_t pred_total = predictive_hits.load() + predictive_misses.load();
        return pred_total > 0 ? static_cast<double>(predictive_hits.load()) / pred_total : 0.0;
    }

    double compression_ratio() const {
        uint64_t denom = compression_ratio_denominator.load();
        return denom > 0 ? static_cast<double>(compression_ratio_numerator.load()) / denom : 0.0;
    }
};

/**
 * @brief Cache eviction policies
 */
enum class EvictionPolicy {
    LRU,    // Least Recently Used
    LFU,    // Least Frequently Used
    ARC,    // Adaptive Replacement Cache
    FIFO,   // First In First Out
    PRIORITY // Priority-based eviction
};

/**
 * @brief Cache priority levels
 */
enum class CachePriority {
    LOW = 0,
    NORMAL = 1,
    HIGH = 2,
    CRITICAL = 3
};

/**
 * @brief Cache levels
 */
enum class CacheLevel {
    L1, // Memory cache
    L2, // Disk cache
    L3  // Archive cache
};

/**
 * @brief Cache operations for performance tracking
 */
enum class CacheOperation {
    GET_L1,
    GET_L2,
    GET_L3,
    GET_MISS,
    PUT,
    REMOVE,
    CLEAR,
    EVICT
};

/**
 * @brief Cache content types for specialized handling
 */
enum class CacheContentType {
    MESH_DATA,           // 3D mesh processing results
    GEOMETRIC_COMPUTE,   // Geometric calculations
    FILE_I_O,           // File loading/parsing results
    GPU_COMPUTE,        // GPU computation results
    TOOLPATH_DATA,      // Toolpath optimization
    SLICING_RESULTS,    // Slicing layer data
    CONFIG_DATA,        // Configuration access
    INFILL_PATTERNS,    // Infill generation
    SUPPORT_STRUCTURES, // Support generation
    RENDER_DATA,        // Rendering/visualization
    GENERIC            // Default generic type
};

/**
 * @brief Cache operation result
 */
enum class CacheResult {
    HIT,               // Found in cache
    MISS,              // Not found
    INSERTED,          // Successfully inserted
    UPDATED,           // Successfully updated
    EVICTED,           // Entry was evicted
    EXPIRED,           // Entry expired
    ERROR,             // General error
    ACCESS_DENIED,     // Permission/access error
    INSUFFICIENT_SPACE,// Not enough space
    INVALID_KEY        // Invalid cache key
};

/**
 * @brief Cache key generation parameters
 */
struct CacheKeyParams {
    std::string operation_name;
    std::vector<std::string> input_parameters;
    std::vector<std::pair<std::string, double>> numeric_parameters;
    std::filesystem::path file_path;
    std::chrono::system_clock::time_point file_timestamp;
    std::string version_hash;
    CacheContentType content_type = CacheContentType::GENERIC;

    // Additional metadata for key generation
    std::unordered_map<std::string, std::string> metadata;
};

/**
 * @brief Cache dependency tracking
 */
struct CacheDependency {
    std::string dependent_key;
    std::string dependency_key;
    std::string dependency_type; // "file", "parameter", "computed"
    std::chrono::steady_clock::time_point created_at;

    bool operator==(const CacheDependency& other) const {
        return dependent_key == other.dependent_key &&
               dependency_key == other.dependency_key;
    }
};

/**
 * @brief Usage pattern for predictive caching
 */
struct UsagePattern {
    std::string key_pattern;
    double access_frequency = 0.0;
    double temporal_locality = 0.0; // How clustered in time
    std::chrono::steady_clock::time_point last_access;
    std::chrono::steady_clock::time_point predicted_next_access;
    double confidence_score = 0.0;
};

/**
 * @brief Cache compression options
 */
struct CompressionOptions {
    std::string algorithm = "zstd"; // zstd, lz4, gzip, brotli
    int level = 3; // 1-9 for most algorithms
    bool enable_dictionary = true;
    size_t chunk_size = 64 * 1024; // 64KB chunks

    // For ZSTD specifically
    bool enable_multithreaded = true;
    int compression_threads = 4;
    int window_log = 22; // 4MB window
};

/**
 * @brief Cache encryption options
 */
struct EncryptionOptions {
    bool enabled = false;
    std::string algorithm = "aes-256-gcm";
    std::string key_derivation = "pbkdf2"; // pbkdf2, scrypt, argon2
    int key_iterations = 100000;
    std::string salt;
    bool include_hmac = true;
};

/**
 * @brief Cache warm-up configuration
 */
struct CacheWarmupConfig {
    bool enabled = false;
    std::vector<std::string> preload_patterns;
    int max_concurrent_loads = 4;
    double memory_limit_ratio = 0.5; // Use at most 50% of cache memory
    bool prioritize_frequent_access = true;
    std::chrono::seconds timeout{30};
};

} // namespace cache
} // namespace turbo_snail