/**
 * @file mesh_cache_system.hpp
 * @brief High-performance mesh processing result caching system
 *
 * Provides intelligent caching for mesh processing results including intersection
 * computations, BVH structures, slicing results, and geometric analyses.
 */

#pragma once

#include "../performance/performance_profiler.hpp"
#include "../geometry/geometry_types.hpp"
#include "../performance/geometric_memory_pools.hpp"
#include <unordered_map>
#include <memory>
#include <mutex>
#include <atomic>
#include <chrono>
#include <functional>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace performance {

/**
 * @brief Cache key for mesh operations
 */
struct MeshCacheKey {
    std::string operation_type;      // "intersection", "bvh_build", "slice", etc.
    size_t mesh_hash = 0;           // Hash of mesh geometry
    std::vector<double> parameters;  // Operation-specific parameters
    double z_height = 0.0;           // For slicing operations
    size_t precision_level = 0;      // Precision tolerance

    bool operator==(const MeshCacheKey& other) const {
        return operation_type == other.operation_type &&
               mesh_hash == other.mesh_hash &&
               parameters == other.parameters &&
               std::abs(z_height - other.z_height) < 1e-10 &&
               precision_level == other.precision_level;
    }
};

/**
 * @brief Hash function for MeshCacheKey
 */
struct MeshCacheKeyHash {
    size_t operator()(const MeshCacheKey& key) const {
        size_t hash = std::hash<std::string>{}(key.operation_type);
        hash ^= std::hash<size_t>{}(key.mesh_hash) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        hash ^= std::hash<double>{}(key.z_height) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        hash ^= std::hash<size_t>{}(key.precision_level) + 0x9e3779b9 + (hash << 6) + (hash >> 2);

        for (double param : key.parameters) {
            hash ^= std::hash<double>{}(param) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        }

        return hash;
    }
};

/**
 * @brief Cached mesh processing result
 */
struct MeshCacheEntry {
    std::chrono::system_clock::time_point creation_time;
    std::chrono::system_clock::time_point last_access_time;
    size_t access_count = 0;
    size_t memory_usage_bytes = 0;
    double computation_time_ms = 0.0;
    bool is_persistent = false;

    // Cached data variants
    std::variant<
        std::vector<geometry::Point2D>,          // Intersection points
        std::vector<geometry::LineSegment2D>,    // Line segments
        std::vector<std::vector<geometry::Point2D>>, // Polygons
        geometry::BoundingBox,                  // Bounding box
        double,                                  // Scalar results (area, volume, etc.)
        std::string                              // Serialized complex results
    > cached_data;

    // Serialization support
    json serialize() const;
    static std::unique_ptr<MeshCacheEntry> deserialize(const json& j);
};

/**
 * @brief Cache statistics
 */
struct MeshCacheStats {
    size_t total_entries = 0;
    size_t hit_count = 0;
    size_t miss_count = 0;
    size_t eviction_count = 0;
    double hit_rate() const { return hit_count + miss_count > 0 ? static_cast<double>(hit_count) / (hit_count + miss_count) : 0.0; }
    size_t total_memory_bytes = 0;
    double average_computation_time_saved_ms = 0.0;
};

/**
 * @brief High-performance mesh processing cache
 */
class MeshCacheSystem {
public:
    /**
     * @brief Cache configuration
     */
    struct Config {
        size_t max_memory_mb = 512;                     // Maximum memory usage
        size_t max_entries = 10000;                     // Maximum number of entries
        std::chrono::seconds default_ttl{3600};        // Default time-to-live (1 hour)
        bool enable_disk_cache = true;                  // Enable disk-based caching
        std::string disk_cache_path = "./mesh_cache";   // Disk cache directory
        double memory_pressure_threshold = 0.8;        // Trigger cleanup at 80% memory usage
        bool enable_compression = true;                 // Compress cached data
        size_t min_compression_size = 1024;             // Minimum size for compression
    };

    explicit MeshCacheSystem(const Config& config = Config{});
    ~MeshCacheSystem();

    /**
     * @brief Get cache instance (singleton)
     */
    static MeshCacheSystem& instance();

    /**
     * @brief Check if result is cached
     */
    bool is_cached(const MeshCacheKey& key) const;

    /**
     * @brief Retrieve cached result
     * @return nullptr if not found or expired
     */
    template<typename T>
    std::unique_ptr<T> get(const MeshCacheKey& key) {
        SCOPED_TIMER("MeshCacheSystem::get");
        auto& profiler = PerformanceProfiler::instance();

        std::lock_guard<std::mutex> lock(cache_mutex_);

        auto it = cache_.find(key);
        if (it != cache_.end()) {
            auto& entry = it->second;
            auto now = std::chrono::system_clock::now();

            // Check if entry is expired
            if (!entry->is_persistent &&
                (now - entry->creation_time) > config_.default_ttl) {
                evict_entry(it);
                CACHE_MISS("mesh_cache_ttl");
                return nullptr;
            }

            // Update access statistics
            entry->last_access_time = now;
            entry->access_count++;

            if (profiler.is_enabled()) {
                CACHE_HIT("mesh_cache");
                stats_.hit_count++;
            }

            // Extract and return cached data
            if (auto* data = std::get_if<T>(&entry->cached_data)) {
                return std::make_unique<T>(*data);
            }
        }

        if (profiler.is_enabled()) {
            CACHE_MISS("mesh_cache");
            stats_.miss_count++;
        }

        return nullptr;
    }

    /**
     * @brief Store computation result in cache
     */
    template<typename T>
    void put(const MeshCacheKey& key, const T& data, double computation_time_ms = 0.0) {
        SCOPED_TIMER("MeshCacheSystem::put");

        auto entry = std::make_unique<MeshCacheEntry>();
        entry->creation_time = std::chrono::system_clock::now();
        entry->last_access_time = entry->creation_time;
        entry->access_count = 1;
        entry->computation_time_ms = computation_time_ms;
        entry->cached_data = data;

        // Estimate memory usage
        entry->memory_usage_bytes = estimate_memory_usage(data);

        std::lock_guard<std::mutex> lock(cache_mutex_);

        // Check memory pressure and cleanup if needed
        check_memory_pressure();

        // Insert new entry
        cache_[key] = std::move(entry);
        stats_.total_entries = cache_.size();
        stats_.total_memory_bytes = calculate_total_memory_usage();

        // Update profiler
        auto& profiler = PerformanceProfiler::instance();
        if (profiler.is_enabled()) {
            PoolStats pool_stats;
            pool_stats.pool_name = "mesh_cache";
            pool_stats.total_objects = stats_.total_entries;
            pool_stats.active_objects = stats_.total_entries;
            pool_stats.total_memory_bytes = stats_.total_memory_bytes;
            pool_stats.active_memory_bytes = stats_.total_memory_bytes;
            pool_stats.hit_rate = stats_.hit_rate();
            profiler.update_pool_stats("mesh_cache", pool_stats);
        }
    }

    /**
     * @brief Cache a mesh intersection result
     */
    void cache_intersection_result(const geometry::Mesh& mesh,
                                   double z_height,
                                   const std::vector<geometry::Point2D>& intersections,
                                   double computation_time_ms = 0.0);

    /**
     * @brief Get cached intersection result
     */
    std::unique_ptr<std::vector<geometry::Point2D>> get_cached_intersection(
        const geometry::Mesh& mesh, double z_height);

    /**
     * @brief Cache BVH structure
     */
    void cache_bvh_structure(const geometry::Mesh& mesh,
                            const std::string& bvh_data,
                            double computation_time_ms = 0.0);

    /**
     * @brief Get cached BVH structure
     */
    std::unique_ptr<std::string> get_cached_bvh(const geometry::Mesh& mesh);

    /**
     * @brief Cache slicing result
     */
    void cache_slicing_result(const geometry::Mesh& mesh,
                            double z_height,
                            const std::vector<std::vector<geometry::Point2D>>& polygons,
                            double computation_time_ms = 0.0);

    /**
     * @brief Get cached slicing result
     */
    std::unique_ptr<std::vector<std::vector<geometry::Point2D>>> get_cached_slicing(
        const geometry::Mesh& mesh, double z_height);

    /**
     * @brief Clear all cache entries
     */
    void clear();

    /**
     * @brief Remove expired entries
     */
    void cleanup_expired();

    /**
     * @brief Get cache statistics
     */
    MeshCacheStats get_statistics() const;

    /**
     * @brief Export cache to disk
     */
    bool export_to_disk(const std::string& filename);

    /**
     * @brief Import cache from disk
     */
    bool import_from_disk(const std::string& filename);

    /**
     * @brief Enable/disable persistent caching
     */
    void set_persistent_caching(bool enabled) { persistent_caching_enabled_ = enabled; }

private:
    Config config_;
    std::unordered_map<MeshCacheKey, std::unique_ptr<MeshCacheEntry>, MeshCacheKeyHash> cache_;
    mutable std::mutex cache_mutex_;
    mutable MeshCacheStats stats_;
    bool persistent_caching_enabled_ = true;

    // Helper methods
    size_t calculate_mesh_hash(const geometry::Mesh& mesh) const;
    void check_memory_pressure();
    void evict_entry(auto it);
    size_t calculate_total_memory_usage() const;

    template<typename T>
    size_t estimate_memory_usage(const T& data) const {
        if constexpr (std::is_same_v<T, std::vector<geometry::Point2D>>) {
            return data.size() * sizeof(geometry::Point2D);
        } else if constexpr (std::is_same_v<T, std::vector<geometry::LineSegment2D>>) {
            return data.size() * sizeof(geometry::LineSegment2D);
        } else if constexpr (std::is_same_v<T, std::vector<std::vector<geometry::Point2D>>>) {
            size_t total = 0;
            for (const auto& polygon : data) {
                total += polygon.size() * sizeof(geometry::Point2D);
            }
            return total;
        } else if constexpr (std::is_same_v<T, geometry::BoundingBox>) {
            return sizeof(geometry::BoundingBox);
        } else if constexpr (std::is_same_v<T, double>) {
            return sizeof(double);
        } else if constexpr (std::is_same_v<T, std::string>) {
            return data.size();
        }
        return sizeof(T);
    }
};

/**
 * @brief Automatic mesh processing with caching
 */
class CachedMeshProcessor {
public:
    /**
     * @brief Process mesh with automatic caching
     * @tparam ResultType Type of processing result
     * @param mesh Input mesh
     * @param processor Function that processes the mesh
     * @param cache_key Cache key for the operation
     * @param force_recompute Force recomputation even if cached
     * @return Processing result
     */
    template<typename ResultType>
    static ResultType process_with_cache(
        const geometry::Mesh& mesh,
        std::function<ResultType(const geometry::Mesh&)> processor,
        const MeshCacheKey& cache_key,
        bool force_recompute = false) {

        auto& cache = MeshCacheSystem::instance();

        // Try to get from cache first
        if (!force_recompute) {
            if (auto cached_result = cache.get<ResultType>(cache_key)) {
                return *cached_result;
            }
        }

        // Compute result
        SCOPED_TIMER("CachedMeshProcessor::compute");
        auto start_time = std::chrono::high_resolution_clock::now();

        ResultType result = processor(mesh);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto computation_time = std::chrono::duration_cast<std::chrono::microseconds>(
            end_time - start_time).count() / 1000.0;

        // Cache the result
        cache.put(cache_key, result, computation_time);

        return result;
    }

    /**
     * @brief Create cache key for mesh intersection
     */
    static MeshCacheKey create_intersection_key(const geometry::Mesh& mesh, double z_height);

    /**
     * @brief Create cache key for BVH construction
     */
    static MeshCacheKey create_bvh_key(const geometry::Mesh& mesh);

    /**
     * @brief Create cache key for slicing operation
     */
    static MeshCacheKey create_slicing_key(const geometry::Mesh& mesh, double z_height);
};

/**
 * @brief Disk-based cache for large mesh processing results
 */
class DiskMeshCache {
public:
    /**
     * @brief Configuration for disk cache
     */
    struct Config {
        std::string cache_directory = "./disk_mesh_cache";
        size_t max_disk_usage_mb = 10240;  // 10GB default
        bool enable_compression = true;
        int compression_level = 6;          // Zstd compression level
        std::chrono::hours cleanup_interval{24}; // Cleanup every 24 hours
    };

    explicit DiskMeshCache(const Config& config = Config{});
    ~DiskMeshCache();

    /**
     * @brief Store large computation result on disk
     */
    template<typename T>
    bool store_to_disk(const std::string& key, const T& data) {
        SCOPED_TIMER("DiskMeshCache::store_to_disk");

        try {
            std::filesystem::path file_path = get_cache_file_path(key);
            std::filesystem::create_directories(file_path.parent_path());

            std::ofstream file(file_path, std::ios::binary);
            if (!file.is_open()) {
                return false;
            }

            // Serialize data
            json j;
            if constexpr (std::is_same_v<T, std::vector<geometry::Point2D>>) {
                j["type"] = "point2d_vector";
                j["data"] = data;
            } else if constexpr (std::is_same_v<T, std::vector<std::vector<geometry::Point2D>>>) {
                j["type"] = "polygon_vector";
                j["data"] = data;
            } else {
                j["type"] = "generic";
                j["data"] = data;
            }

            file << j.dump();
            return true;

        } catch (const std::exception& e) {
            std::cerr << "[DISK_CACHE] Error storing to disk: " << e.what() << std::endl;
            return false;
        }
    }

    /**
     * @brief Retrieve data from disk cache
     */
    template<typename T>
    std::unique_ptr<T> retrieve_from_disk(const std::string& key) {
        SCOPED_TIMER("DiskMeshCache::retrieve_from_disk");

        try {
            std::filesystem::path file_path = get_cache_file_path(key);
            if (!std::filesystem::exists(file_path)) {
                return nullptr;
            }

            std::ifstream file(file_path, std::ios::binary);
            if (!file.is_open()) {
                return nullptr;
            }

            json j;
            file >> j;

            auto result = std::make_unique<T>();
            if constexpr (std::is_same_v<T, std::vector<geometry::Point2D>>) {
                *result = j["data"].get<std::vector<geometry::Point2D>>();
            } else if constexpr (std::is_same_v<T, std::vector<std::vector<geometry::Point2D>>>) {
                *result = j["data"].get<std::vector<std::vector<geometry::Point2D>>>();
            } else {
                *result = j["data"].get<T>();
            }

            return result;

        } catch (const std::exception& e) {
            std::cerr << "[DISK_CACHE] Error retrieving from disk: " << e.what() << std::endl;
            return nullptr;
        }
    }

    /**
     * @brief Cleanup old cache files
     */
    void cleanup_old_files();

    /**
     * @brief Get disk usage statistics
     */
    struct DiskUsageStats {
        size_t total_files = 0;
        size_t total_bytes = 0;
        size_t oldest_file_age_hours = 0;
        std::chrono::system_clock::time_point oldest_file_time;
    };

    DiskUsageStats get_disk_usage_stats() const;

private:
    Config config_;

    std::filesystem::path get_cache_file_path(const std::string& key) const;
    void start_cleanup_thread();
    void cleanup_thread_function();

    std::atomic<bool> cleanup_running_{false};
    std::thread cleanup_thread_;
};

} // namespace performance
} // namespace turbo_snail