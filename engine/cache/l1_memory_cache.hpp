/**
 * @file l1_memory_cache.hpp
 * @brief L1 Memory cache implementation with advanced eviction policies
 */

#pragma once

#include "cache_types.hpp"
#include <list>
#include <unordered_map>
#include <queue>
#include <memory>
#include <shared_mutex>
#include <atomic>
#include <algorithm>

namespace turbo_snail {
namespace cache {

/**
 * @brief L1 Memory cache with multiple eviction policies
 *
 * Features:
 * - LRU/LFU/ARC eviction policies
 * - Priority-based eviction
 * - Thread-safe operations
 * - Memory pressure handling
 * - Concurrent access optimization
 */
template<typename T>
class L1MemoryCache {
public:
    using EntryType = CacheEntry<T>;
    using EntryPtr = std::shared_ptr<EntryType>;
    using CacheKey = std::string;
    using Clock = std::chrono::steady_clock;

    /**
     * @brief LRU cache node
     */
    struct LRUNode {
        CacheKey key;
        EntryPtr entry;
        Clock::time_point last_access;

        LRUNode(CacheKey k, EntryPtr e)
            : key(std::move(k)), entry(std::move(e)), last_access(Clock::now()) {}
    };

    /**
     * @brief LFU cache node with frequency tracking
     */
    struct LFUNode {
        CacheKey key;
        EntryPtr entry;
        uint64_t frequency;
        Clock::time_point last_access;

        LFUNode(CacheKey k, EntryPtr e)
            : key(std::move(k)), entry(std::move(e)), frequency(1), last_access(Clock::now()) {}
    };

    /**
     * @brief ARC (Adaptive Replacement Cache) node
     */
    struct ARCNode {
        CacheKey key;
        EntryPtr entry;
        bool in_t1; // true if in LRU list, false if in LFU list
        Clock::time_point last_access;

        ARCNode(CacheKey k, EntryPtr e, bool t1)
            : key(std::move(k)), entry(std::move(e)), in_t1(t1), last_access(Clock::now()) {}
    };

    /**
     * @brief Priority queue node for priority-based eviction
     */
    struct PriorityNode {
        CacheKey key;
        EntryPtr entry;
        int priority;
        Clock::time_point last_access;

        PriorityNode(CacheKey k, EntryPtr e, int p)
            : key(std::move(k)), entry(std::move(e)), priority(p), last_access(Clock::now()) {}

        bool operator<(const PriorityNode& other) const {
            if (priority != other.priority) {
                return priority < other.priority;
            }
            return last_access < other.last_access;
        }
    };

    /**
     * @brief Construct a new L1 Memory Cache
     *
     * @param max_size_mb Maximum memory size in MB
     * @param max_entries Maximum number of entries
     * @param policy Eviction policy
     */
    L1MemoryCache(size_t max_size_mb = 512, size_t max_entries = 10000,
                 EvictionPolicy policy = EvictionPolicy::ARC);

    /**
     * @brief Destroy the L1 Memory Cache
     */
    ~L1MemoryCache();

    // Core operations
    EntryPtr get(const CacheKey& key);
    bool put(const CacheKey& key, EntryPtr entry);
    bool remove(const CacheKey& key);
    void clear();
    bool contains(const CacheKey& key) const;

    // Size and capacity management
    size_t size() const;
    size_t size_bytes() const;
    size_t max_size_bytes() const;
    size_t max_entries() const;
    void resize(size_t new_max_size_mb, size_t new_max_entries);

    // Eviction management
    void set_eviction_policy(EvictionPolicy policy);
    EvictionPolicy get_eviction_policy() const;
    void set_eviction_threshold(double threshold);
    std::vector<CacheKey> get_eviction_candidates(size_t count) const;
    void force_eviction(size_t target_bytes_to_free = 0);

    // Priority management
    void set_priority(const CacheKey& key, int priority);
    int get_priority(const CacheKey& key) const;

    // Memory pressure handling
    void set_memory_pressure_callback(std::function<void(double)> callback);
    void handle_memory_pressure(double pressure_level);
    void register_memory_usage();

    // Statistics and monitoring
    size_t get_hit_count() const { return hit_count_.load(); }
    size_t get_miss_count() const { return miss_count_.load(); }
    size_t get_eviction_count() const { return eviction_count_.load(); }
    double get_hit_rate() const;
    void reset_statistics();

    // Diagnostics and debugging
    std::vector<CacheKey> get_all_keys() const;
    std::unordered_map<CacheKey, size_t> get_entry_sizes() const;
    std::string get_cache_info() const;
    bool validate_integrity() const;

    // Concurrent access optimization
    void enable_concurrent_access(bool enable);
    bool is_concurrent_access_enabled() const;

    // Content-based operations
    std::vector<CacheKey> find_by_content_type(CacheContentType type) const;
    std::vector<CacheKey> find_by_age_range(const Clock::time_point& start,
                                           const Clock::time_point& end) const;

    // Memory optimization
    void defragment();
    void compact();
    void optimize_access_patterns();

private:
    // Cache configuration
    size_t max_size_bytes_;
    size_t max_entries_;
    EvictionPolicy eviction_policy_;
    double eviction_threshold_;
    bool concurrent_access_enabled_;

    // Cache storage (policy-dependent)
    std::variant<
        std::unordered_map<CacheKey, std::shared_ptr<LRUNode>>, // LRU
        std::unordered_map<CacheKey, std::shared_ptr<LFUNode>>, // LFU
        std::unordered_map<CacheKey, std::shared_ptr<ARCNode>>, // ARC
        std::unordered_map<CacheKey, std::shared_ptr<PriorityNode>> // Priority
    > cache_storage_;

    // Access tracking for different policies
    std::list<CacheKey> lru_list_; // For LRU policy
    std::priority_queue<PriorityNode> priority_queue_; // For priority policy

    // ARC-specific data structures
    size_t arc_p_; // Target size for T1 (LRU list)
    size_t arc_c_; // Total cache size
    std::list<CacheKey> arc_t1_; // LRU list
    std::list<CacheKey> arc_t2_; // LFU list
    std::unordered_map<CacheKey, typename std::list<CacheKey>::iterator> arc_t1_map_;
    std::unordered_map<CacheKey, typename std::list<CacheKey>::iterator> arc_t2_map_;

    // Synchronization
    mutable std::shared_mutex cache_mutex_;
    mutable std::mutex stats_mutex_;

    // Statistics
    std::atomic<size_t> hit_count_{0};
    std::atomic<size_t> miss_count_{0};
    std::atomic<size_t> eviction_count_{0};
    std::atomic<size_t> current_size_bytes_{0};

    // Callbacks
    std::function<void(double)> memory_pressure_callback_;

    // Private helper methods
    template<typename NodeType>
    EntryPtr get_from_policy(const CacheKey& key, std::unordered_map<CacheKey, std::shared_ptr<NodeType>>& cache);

    template<typename NodeType>
    bool put_to_policy(const CacheKey& key, EntryPtr entry, std::unordered_map<CacheKey, std::shared_ptr<NodeType>>& cache);

    template<typename NodeType>
    bool remove_from_policy(const CacheKey& key, std::unordered_map<CacheKey, std::shared_ptr<NodeType>>& cache);

    void evict_if_needed();
    size_t estimate_entry_size(const EntryPtr& entry) const;

    // Policy-specific eviction methods
    void evict_lru();
    void evict_lfu();
    void evict_arc();
    void evict_priority();

    // ARC-specific methods
    void arc_replace(const CacheKey& key);
    void arc_on_hit(const CacheKey& key);
    void arc_on_miss(const CacheKey& key, bool cache_full);

    // Memory management helpers
    void update_memory_usage(int64_t size_change);
    bool check_memory_pressure() const;
};

} // namespace cache
} // namespace turbo_snail

#include "l1_memory_cache.ipp" // Implementation file