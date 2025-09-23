/**
 * @file cache_manager.hpp
 * @brief Multi-level cache manager interface for TurboSnail
 */

#pragma once

#include "cache_types.hpp"
#include "../../utils/logging.hpp"
#include <memory>
#include <variant>
#include <future>
#include <shared_mutex>
#include <condition_variable>

namespace turbo_snail {
namespace cache {

/**
 * @brief Forward declarations for cache implementations
 */
template<typename T>
class L1MemoryCache;

template<typename T>
class L2DiskCache;

template<typename T>
class L3ArchiveCache;

/**
 * @brief Main multi-level cache manager
 *
 * Provides unified interface to L1 (memory), L2 (disk), and L3 (archive) caches
 * with intelligent promotion/demotion between tiers.
 */
template<typename T>
class CacheManager {
public:
    using EntryType = CacheEntry<T>;
    using EntryPtr = std::shared_ptr<EntryType>;
    using CacheKey = std::string;
    using FutureType = std::future<EntryPtr>;

    /**
     * @brief Construct a new Cache Manager
     */
    explicit CacheManager(const CacheConfig& config = CacheConfig{});

    /**
     * @brief Destroy the Cache Manager
     */
    ~CacheManager();

    // Core cache operations
    FutureType get_async(const CacheKey& key);
    CacheResult put(const CacheKey& key, T&& data, const CacheEntryMetadata& metadata = {});
    CacheResult put_async(const CacheKey& key, T&& data, const CacheEntryMetadata& metadata = {});
    bool contains(const CacheKey& key) const;
    CacheResult remove(const CacheKey& key);
    void clear();

    // Synchronous get with optional fallback
    std::pair<CacheResult, T> get(const CacheKey& key);
    std::pair<CacheResult, T> get_with_fallback(const CacheKey& key,
                                               std::function<T()> fallback_generator,
                                               bool cache_result = true);

    // Bulk operations
    std::vector<std::pair<CacheKey, T>> get_bulk(const std::vector<CacheKey>& keys);
    CacheResult put_bulk(const std::vector<std::pair<CacheKey, T>>& items);
    CacheResult remove_bulk(const std::vector<CacheKey>& keys);

    // Cache key management
    CacheKey generate_key(const CacheKeyParams& params) const;
    bool validate_key(const CacheKey& key) const;
    std::vector<CacheKey> find_keys_by_pattern(const std::string& pattern) const;

    // Cache statistics and monitoring
    CacheStatistics get_statistics() const;
    void reset_statistics();
    void dump_statistics_to_file(const std::filesystem::path& filepath) const;

    // Performance monitoring
    void start_performance_monitoring();
    void stop_performance_monitoring();
    std::vector<std::pair<std::string, double>> get_performance_metrics() const;

    // Cache management
    void cleanup_expired();
    void defragment();
    void optimize_for_memory(size_t target_memory_mb);
    void optimize_for_performance();

    // Predictive caching
    void enable_predictive_caching(bool enable);
    void train_usage_patterns();
    std::vector<CacheKey> get_predicted_accesses(size_t count = 10) const;

    // Cache warming
    void warm_up(const CacheWarmupConfig& config);
    void preload_patterns(const std::vector<std::string>& patterns);

    // Configuration management
    void update_config(const CacheConfig& new_config);
    CacheConfig get_config() const;
    void reload_config();

    // Dependency management
    void add_dependency(const CacheKey& dependent, const CacheKey& dependency);
    void remove_dependency(const CacheKey& dependent, const CacheKey& dependency);
    std::vector<CacheKey> get_dependents(const CacheKey& key) const;
    void invalidate_dependencies(const CacheKey& key);

    // Persistence and recovery
    bool save_state(const std::filesystem::path& filepath) const;
    bool load_state(const std::filesystem::path& filepath);
    bool backup_cache(const std::filesystem::path& backup_dir) const;
    bool restore_cache(const std::filesystem::path& backup_dir);

    // Cache debugging and diagnostics
    void enable_debug_mode(bool enable);
    std::string get_cache_state_info() const;
    std::vector<std::string> validate_cache_integrity() const;
    void run_diagnostics();

    // Event callbacks
    using CacheEventCallback = std::function<void(const CacheKey&, CacheResult)>;
    void set_event_callback(CacheEventCallback callback);
    void remove_event_callback();

    // Memory management
    size_t estimate_memory_usage() const;
    size_t get_available_memory() const;
    void set_memory_pressure_callback(std::function<void(double)> callback);

private:
    // Cache tiers
    std::unique_ptr<L1MemoryCache<T>> l1_cache_;
    std::unique_ptr<L2DiskCache<T>> l2_cache_;
    std::unique_ptr<L3ArchiveCache<T>> l3_cache_;

    // Configuration and state
    CacheConfig config_;
    mutable std::shared_mutex config_mutex_;
    mutable std::shared_mutex cache_mutex_;

    // Statistics
    CacheStatistics stats_;

    // Predictive caching
    bool predictive_caching_enabled_ = false;
    std::unordered_map<std::string, UsagePattern> usage_patterns_;
    std::thread predictive_caching_thread_;
    std::atomic<bool> predictive_caching_running_{false};

    // Background cleanup
    std::thread cleanup_thread_;
    std::atomic<bool> cleanup_running_{false};

    // Event callbacks
    CacheEventCallback event_callback_;
    mutable std::mutex callback_mutex_;

    // Memory pressure handling
    std::function<void(double)> memory_pressure_callback_;

    // Performance monitoring
    bool performance_monitoring_enabled_ = false;
    std::thread performance_monitoring_thread_;
    std::atomic<bool> performance_monitoring_running_{false};

    // Internal helper methods
    EntryPtr get_from_tier(const CacheKey& key, int tier);
    CacheResult promote_to_l1(const CacheKey& key);
    CacheResult demote_to_l2(const CacheKey& key);
    CacheResult archive_to_l3(const CacheKey& key);

    void start_background_tasks();
    void stop_background_tasks();

    void cleanup_worker();
    void predictive_caching_worker();
    void performance_monitoring_worker();

    void handle_cache_event(const CacheKey& key, CacheResult result);
    void update_usage_pattern(const CacheKey& key);

    // Cache key generation helper
    std::string compute_key_hash(const CacheKeyParams& params) const;

    // Dependency management
    std::unordered_map<CacheKey, std::set<CacheKey>> dependency_graph_;
    mutable std::shared_mutex dependency_mutex_;
};

/**
 * @brief Factory function to create specialized cache managers
 */
template<typename T>
std::unique_ptr<CacheManager<T>> create_cache_manager(
    const CacheConfig& config = CacheConfig{}
);

/**
 * @brief Type aliases for common cache types used in TurboSnail
 */
using MeshCacheManager = CacheManager<std::vector<geometry::Triangle>>;
using GeometricCacheManager = CacheManager<std::vector<geometry::Point2D>>;
using SliceCacheManager = CacheManager<std::vector<geometry::Polygon>>;
using ConfigCacheManager = CacheManager<std::unordered_map<std::string, std::variant<double, std::string, bool>>>;
using FileCacheManager = CacheManager<std::vector<char>>; // For raw file data

} // namespace cache
} // namespace turbo_snail

#include "cache_manager.ipp" // Implementation file