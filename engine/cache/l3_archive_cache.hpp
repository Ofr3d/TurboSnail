/**
 * @file l3_archive_cache.hpp
 * @brief L3 Archive cache implementation with tiered storage and long-term retention
 */

#pragma once

#include "cache_types.hpp"
#include "../../utils/logging.hpp"
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <queue>
#include <memory>
#include <chrono>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <optional>
#include <map>
#include <set>
#include <thread>
#include <condition_variable>

namespace turbo_snail {
namespace cache {

/**
 * @brief Archive storage tier configuration
 */
struct ArchiveTier {
    std::filesystem::path storage_path;
    size_t max_capacity_gb;
    double performance_factor;  // 0.0 (cold) to 1.0 (hot)
    size_t current_usage_gb;
    bool is_primary;
    std::string media_type;      // "ssd", "hdd", "tape", "network"
    std::chrono::seconds access_latency;
};

/**
 * @brief Archive entry metadata
 */
struct ArchiveEntryMetadata {
    std::string archive_id;
    std::string entry_id;
    std::filesystem::path storage_path;
    size_t original_size;
    size_t compressed_size;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_accessed;
    std::chrono::system_clock::time_point expires_at;
    uint32_t access_count;
    uint32_t access_frequency_score; // 0-1000
    CacheContentType content_type;
    int compression_level;
    std::string storage_tier;
    std::vector<std::string> tags;
    bool is_deduplicated;
    std::string hash_value; // For deduplication
};

/**
 * @brief Archive file format
 */
#pragma pack(push, 1)
struct ArchiveFileHeader {
    uint32_t magic_number;        // 'TSAR' (TurboSnail Archive)
    uint32_t version;            // Format version
    uint64_t creation_timestamp;
    uint64_t expiration_timestamp;
    uint32_t entry_count;
    uint32_t metadata_size;
    uint32_t compression_algorithm;
    uint32_t compression_level;
    uint32_t encryption_algorithm;
    uint16_t flags;
    uint16_t checksum;
    uint8_t tier_id;
    uint8_t reserved[7];
};
#pragma pack(pop)

/**
 * @brief Archive entry within an archive file
 */
struct ArchiveEntry {
    uint32_t entry_id;
    uint32_t original_size;
    uint32_t compressed_size;
    uint32_t data_offset;
    uint32_t metadata_size;
    CacheContentType content_type;
    uint16_t flags;
    uint16_t checksum;
    std::string key_hash;
    std::string content_hash;
};

/**
 * @brief L3 Archive cache with tiered storage and intelligent archiving
 *
 * Features:
 * - Multi-tier storage (hot, warm, cold)
 * - Intelligent data placement based on access patterns
 * - High compression ratios for long-term storage
 * - Content-based deduplication
 * - Automatic tier migration
 * - Archive lifecycle management
 */
template<typename T>
class L3ArchiveCache {
public:
    using EntryType = CacheEntry<T>;
    using EntryPtr = std::shared_ptr<EntryType>;
    using CacheKey = std::string;
    using ArchiveID = std::string;

    /**
     * @brief Archive manager for handling multiple archive files
     */
    class ArchiveManager {
    public:
        struct ArchiveFile {
            ArchiveID id;
            std::filesystem::path file_path;
            ArchiveFileHeader header;
            std::vector<ArchiveEntry> entries;
            std::chrono::system_clock::time_point last_accessed;
            size_t size_bytes;
            std::string storage_tier;
            bool is_loaded;
        };

        ArchiveManager(const std::filesystem::path& archive_dir);
        ~ArchiveManager();

        ArchiveID create_archive(const std::string& storage_tier);
        bool add_entry_to_archive(const ArchiveID& archive_id, const CacheKey& key,
                                 const EntryPtr& entry);
        EntryPtr get_entry_from_archive(const ArchiveID& archive_id, const std::string& entry_id);
        bool remove_entry_from_archive(const ArchiveID& archive_id, const std::string& entry_id);

        std::vector<ArchiveID> list_archives() const;
        std::vector<std::string> list_entries_in_archive(const ArchiveID& archive_id) const;
        void optimize_archive_layout();
        void consolidate_small_archives(size_t min_size_mb = 100);

    private:
        std::filesystem::path archive_dir_;
        mutable std::shared_mutex archives_mutex_;
        std::unordered_map<ArchiveID, std::unique_ptr<ArchiveFile>> archives_;

        void load_archive_index();
        void save_archive_index() const;
        ArchiveFile* load_archive_file(const ArchiveID& archive_id);
        void unload_archive_file(const ArchiveID& archive_id);
    };

    /**
     * @brief Tier management system for intelligent data placement
     */
    class TierManager {
    public:
        TierManager(const std::vector<ArchiveTier>& tiers);
        ~TierManager();

        std::string determine_optimal_tier(const CacheKey& key, const EntryPtr& entry) const;
        bool should_promote_tier(const std::string& current_tier, const ArchiveEntryMetadata& metadata) const;
        bool should_demote_tier(const std::string& current_tier, const ArchiveEntryMetadata& metadata) const;
        std::string get_next_tier(const std::string& current_tier, bool promote) const;

        void update_tier_usage(const std::string& tier_id, size_t size_change);
        void rebalance_tiers();
        std::vector<std::string> get_tiers_by_performance(bool descending = true) const;

        size_t get_tier_usage(const std::string& tier_id) const;
        size_t get_tier_capacity(const std::string& tier_id) const;
        double get_tier_utilization(const std::string& tier_id) const;

    private:
        std::unordered_map<std::string, ArchiveTier> tiers_;
        mutable std::shared_mutex tiers_mutex_;
        std::thread rebalance_thread_;
        std::atomic<bool> rebalance_running_{false};

        void start_rebalance_thread();
        void stop_rebalance_thread();
        void rebalance_worker();
    };

    /**
     * @brief Deduplication system for reducing storage overhead
     */
    class DeduplicationManager {
    public:
        DeduplicationManager();
        ~DeduplicationManager();

        std::string compute_content_hash(const T& data) const;
        bool is_duplicate(const std::string& content_hash) const;
        std::optional<std::string> find_duplicate(const std::string& content_hash) const;
        void register_content(const std::string& content_hash, const std::string& archive_id,
                             const std::string& entry_id, size_t size);
        void remove_content_reference(const std::string& content_hash);
        size_t estimate_space_saved() const;

        void rebuild_deduplication_index();
        void cleanup_unused_hashes();

    private:
        struct ContentReference {
            std::string archive_id;
            std::string entry_id;
            size_t size;
            std::chrono::system_clock::time_point created_at;
        };

        mutable std::shared_mutex dedup_mutex_;
        std::unordered_map<std::string, std::vector<ContentReference>> content_map_;
        std::unordered_map<std::string, size_t> ref_counts_;
    };

    /**
     * @brief Archive lifecycle management
     */
    class LifecycleManager {
    public:
        LifecycleManager(L3ArchiveCache& cache);
        ~LifecycleManager();

        void start_lifecycle_management();
        void stop_lifecycle_management();

        void archive_old_entries();
        void migrate_between_tiers();
        void cleanup_expired_archives();
        void optimize_storage_layout();

        void set_retention_policy(std::chrono::days default_retention,
                                 std::chrono::days cold_storage_retention);
        void set_access_thresholds(uint32_t hot_threshold, uint32_t cold_threshold);

    private:
        L3ArchiveCache& cache_;
        std::thread lifecycle_thread_;
        std::atomic<bool> lifecycle_running_{false};

        std::chrono::days default_retention_{std::chrono::days(365)};
        std::chrono::days cold_storage_retention_{std::chrono::days(1825)}; // 5 years
        uint32_t hot_access_threshold_{10};
        uint32_t cold_access_threshold_{2};

        void lifecycle_worker();
        void evaluate_entry_for_migration(const std::string& archive_id,
                                        const ArchiveEntryMetadata& metadata);
    };

    /**
     * @brief Construct a new L3 Archive Cache
     */
    L3ArchiveCache(const std::filesystem::path& archive_dir,
                   size_t max_total_size_gb = 100,
                   const std::vector<ArchiveTier>& tiers = {});

    /**
     * @brief Destroy the L3 Archive Cache
     */
    ~L3ArchiveCache();

    // Core operations
    EntryPtr get(const CacheKey& key);
    bool put(const CacheKey& key, EntryPtr entry);
    bool remove(const CacheKey& key);
    void clear();
    bool contains(const CacheKey& key) const;

    // Archive operations
    ArchiveID archive_entry(const CacheKey& key, const std::string& target_tier = "");
    bool restore_from_archive(const ArchiveID& archive_id, const CacheKey& key);
    std::vector<CacheKey> list_archived_entries() const;

    // Bulk operations
    std::vector<EntryPtr> get_bulk(const std::vector<CacheKey>& keys);
    bool archive_bulk(const std::vector<CacheKey>& keys);
    bool restore_bulk(const std::vector<std::pair<ArchiveID, CacheKey>>& entries);

    // Archive management
    size_t size() const;
    size_t size_bytes() const;
    size_t max_size_bytes() const;
    void resize(size_t new_max_size_gb);
    void optimize_storage();
    void defragment_archives();
    void rebalance_storage();

    // Tier management
    std::vector<std::string> get_available_tiers() const;
    std::string get_entry_tier(const CacheKey& key) const;
    bool move_entry_to_tier(const CacheKey& key, const std::string& target_tier);
    std::unordered_map<std::string, size_t> get_tier_usage() const;

    // Configuration
    void set_default_compression_level(int level);
    void set_retention_policy(std::chrono::days retention);
    void set_deduplication_enabled(bool enable);
    int get_default_compression_level() const;
    std::chrono::days get_retention_policy() const;
    bool is_deduplication_enabled() const;

    // Advanced features
    void enable_intelligent_tiering(bool enable);
    void set_migration_thresholds(uint32_t promote_threshold, uint32_t demote_threshold);
    void schedule_archive_cleanup(std::chrono::hours interval);
    void set_archive_warming(bool enable);

    // Statistics and monitoring
    size_t get_hit_count() const { return hit_count_.load(); }
    size_t get_miss_count() const { return miss_count_.load(); }
    size_t get_archive_count() const;
    size_t get_deduplication_ratio() const;
    double get_compression_ratio() const;
    double get_hit_rate() const;
    std::unordered_map<std::string, double> get_tier_hit_rates() const;
    void reset_statistics();

    // Diagnostics and maintenance
    bool validate_archive_integrity() const;
    std::vector<std::string> check_archive_corruption() const;
    void repair_corrupted_archives();
    std::string get_archive_info() const;
    void generate_archive_report(const std::filesystem::path& report_path) const;

    // Backup and recovery
    bool create_backup(const std::filesystem::path& backup_path) const;
    bool restore_from_backup(const std::filesystem::path& backup_path);
    void export_metadata(const std::filesystem::path& metadata_path) const;
    bool import_metadata(const std::filesystem::path& metadata_path);

private:
    // Cache configuration
    std::filesystem::path archive_dir_;
    size_t max_size_bytes_;
    int default_compression_level_;
    std::chrono::days retention_policy_;
    bool deduplication_enabled_;
    bool intelligent_tiering_enabled_;
    bool archive_warming_enabled_;

    // Archive metadata index
    mutable std::shared_mutex metadata_mutex_;
    std::unordered_map<CacheKey, ArchiveEntryMetadata> metadata_index_;

    // Managers
    std::unique_ptr<ArchiveManager> archive_manager_;
    std::unique_ptr<TierManager> tier_manager_;
    std::unique_ptr<DeduplicationManager> deduplication_manager_;
    std::unique_ptr<LifecycleManager> lifecycle_manager_;

    // Statistics
    std::atomic<size_t> hit_count_{0};
    std::atomic<size_t> miss_count_{0};
    std::atomic<size_t> archive_operations_{0};
    std::atomic<size_t> restore_operations_{0};
    std::atomic<size_t> current_size_bytes_{0};
    std::atomic<size_t> space_saved_deduplication_{0};

    // Background operations
    std::thread optimization_thread_;
    std::atomic<bool> optimization_running_{false};

    // Synchronization
    mutable std::shared_mutex cache_mutex_;

    // Private helper methods
    std::filesystem::path get_archive_path(const ArchiveID& archive_id) const;
    std::string generate_archive_id() const;
    std::string generate_entry_id(const CacheKey& key) const;

    EntryPtr retrieve_from_archive(const ArchiveID& archive_id, const std::string& entry_id);
    bool store_in_archive(const CacheKey& key, EntryPtr entry, const std::string& target_tier);

    void update_metadata(const CacheKey& key, const ArchiveEntryMetadata& metadata);
    void remove_metadata(const CacheKey& key);

    std::vector<unsigned char> serialize_for_archive(const T& data) const;
    T deserialize_from_archive(const std::vector<unsigned char>& data) const;

    void start_background_optimization();
    void stop_background_optimization();
    void optimization_worker();

    void perform_maintenance_tasks();
    void check_storage_limits();
    void update_access_statistics(const CacheKey& key);

    ArchiveEntryMetadata create_entry_metadata(const CacheKey& key, EntryPtr entry,
                                             const std::string& archive_id,
                                             const std::string& tier_id) const;
};

} // namespace cache
} // namespace turbo_snail

#include "l3_archive_cache.ipp" // Implementation file