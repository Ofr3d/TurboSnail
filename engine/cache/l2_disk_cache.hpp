/**
 * @file l2_disk_cache.hpp
 * @brief L2 Disk cache implementation with compression and encryption
 */

#pragma once

#include "cache_types.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <filesystem>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <unordered_map>
#include <queue>
#include <condition_variable>
#include <thread>
#include <future>
#include <array>
#include <cstring>
#include <optional>

// Compression libraries (would be linked via vcpkg)
// Forward declarations for compression functions
namespace zstd {
    size_t compress(const void* src, size_t src_size, void* dst, size_t dst_capacity, int level);
    size_t decompress(const void* src, size_t src_size, void* dst, size_t dst_capacity);
    size_t compress_bound(size_t src_size);
}

// Forward declarations for encryption
namespace crypto {
    struct Key;
    struct Nonce;
    Key derive_key(const std::string& password, const std::string& salt, int iterations);
    std::vector<unsigned char> encrypt(const std::vector<unsigned char>& data, const Key& key, const Nonce& nonce);
    std::vector<unsigned char> decrypt(const std::vector<unsigned char>& data, const Key& key, const Nonce& nonce);
    Nonce generate_nonce();
}

namespace turbo_snail {
namespace cache {

/**
 * @brief L2 Disk cache entry on-disk format
 */
#pragma pack(push, 1)
struct DiskCacheEntry {
    // Header
    uint32_t magic_number;          // 'TSC2' (TurboSnail Cache v2)
    uint32_t version;              // Format version
    uint64_t timestamp;            // Unix timestamp
    uint64_t expiration;           // Unix timestamp
    uint32_t key_size;             // Size of key
    uint32_t original_size;        // Uncompressed data size
    uint32_t compressed_size;      // Compressed data size
    uint32_t metadata_size;        // Size of metadata
    uint16_t flags;                // Compression, encryption, etc.
    uint16_t checksum;             // CRC16 of header

    // Variable-length data follows:
    // char[key_size] key;
    // char[metadata_size] metadata;
    // char[compressed_size] data;
};
#pragma pack(pop)

/**
 * @brief L2 Disk cache index entry for fast lookup
 */
struct DiskCacheIndex {
    CacheKey key;
    std::filesystem::path file_path;
    size_t file_size;
    size_t original_size;
    std::chrono::system_clock::time_point last_accessed;
    std::chrono::system_clock::time_point expires_at;
    uint32_t access_count;
    bool compressed;
    bool encrypted;
    CacheContentType content_type;
};

/**
 * @brief L2 Disk cache with compression, encryption, and intelligent storage
 *
 * Features:
 * - High-performance disk storage with compression
 * - Optional encryption for sensitive data
 * - Memory-mapped file support for fast access
 * - Asynchronous write operations
 * - Intelligent file organization
 * - Automatic cleanup and maintenance
 */
template<typename T>
class L2DiskCache {
public:
    using EntryType = CacheEntry<T>;
    using EntryPtr = std::shared_ptr<EntryType>;
    using CacheKey = std::string;
    using FutureType = std::future<EntryPtr>;

    /**
     * @brief Disk cache file organizer for efficient storage
     */
    class FileOrganizer {
    public:
        std::filesystem::path get_file_path(const CacheKey& key,
                                          CacheContentType content_type,
                                          const std::filesystem::path& base_dir) const;
        std::filesystem::path get_directory_for_content_type(CacheContentType content_type,
                                                             const std::filesystem::path& base_dir) const;
        void organize_files(const std::filesystem::path& base_dir);
        void cleanup_empty_directories(const std::filesystem::path& base_dir);
    };

    /**
     * @brief Background operations manager
     */
    class BackgroundOperations {
    public:
        BackgroundOperations(L2DiskCache& cache);
        ~BackgroundOperations();

        void start();
        void stop();
        void enqueue_write(const CacheKey& key, EntryPtr entry);
        void enqueue_cleanup();
        void enqueue_optimization();

    private:
        L2DiskCache& cache_;
        std::thread worker_thread_;
        std::atomic<bool> running_{false};
        std::queue<std::pair<CacheKey, EntryPtr>> write_queue_;
        std::queue<std::function<void()>> task_queue_;
        mutable std::mutex queue_mutex_;
        std::condition_variable queue_cv_;

        void worker_loop();
        void process_write(const CacheKey& key, EntryPtr entry);
        void process_cleanup();
        void process_optimization();
    };

    /**
     * @brief Compression and encryption handler
     */
    class CompressionEncryptionHandler {
    public:
        CompressionEncryptionHandler(const CompressionOptions& comp_options,
                                    const EncryptionOptions& enc_options);

        std::vector<unsigned char> compress_and_encrypt(const std::vector<unsigned char>& data);
        std::vector<unsigned char> decompress_and_decrypt(const std::vector<unsigned char>& data,
                                                           const DiskCacheEntry& entry);
        size_t estimate_compressed_size(size_t original_size) const;
        bool is_enabled() const;

    private:
        CompressionOptions comp_options_;
        EncryptionOptions enc_options_;
        std::optional<crypto::Key> encryption_key_;

        std::vector<unsigned char> compress_data(const std::vector<unsigned char>& data);
        std::vector<unsigned char> encrypt_data(const std::vector<unsigned char>& data);
        std::vector<unsigned char> decompress_data(const std::vector<unsigned char>& data, size_t original_size);
        std::vector<unsigned char> decrypt_data(const std::vector<unsigned char>& data);
    };

    /**
     * @brief Construct a new L2 Disk Cache
     */
    L2DiskCache(const std::filesystem::path& cache_dir,
                size_t max_size_gb = 10,
                const CompressionOptions& comp_options = {},
                const EncryptionOptions& enc_options = {});

    /**
     * @brief Destroy the L2 Disk Cache
     */
    ~L2DiskCache();

    // Core operations
    FutureType get_async(const CacheKey& key);
    EntryPtr get(const CacheKey& key);
    bool put(const CacheKey& key, EntryPtr entry);
    bool put_async(const CacheKey& key, EntryPtr entry);
    bool remove(const CacheKey& key);
    void clear();
    bool contains(const CacheKey& key) const;

    // Bulk operations
    std::vector<EntryPtr> get_bulk(const std::vector<CacheKey>& keys);
    bool put_bulk(const std::vector<std::pair<CacheKey, EntryPtr>>& items);
    bool remove_bulk(const std::vector<CacheKey>& keys);

    // Cache management
    size_t size() const;
    size_t size_bytes() const;
    size_t max_size_bytes() const;
    void resize(size_t new_max_size_gb);
    void cleanup_expired();
    void cleanup_old_files(size_t max_age_days = 30);
    void optimize_storage();
    void defragment_files();

    // Configuration
    void set_compression_options(const CompressionOptions& options);
    void set_encryption_options(const EncryptionOptions& options);
    CompressionOptions get_compression_options() const;
    EncryptionOptions get_encryption_options() const;

    // Performance optimization
    void enable_memory_mapping(bool enable);
    void set_cache_warming(bool enable);
    void prefetch_keys(const std::vector<CacheKey>& keys);
    void set_read_ahead(bool enable);

    // Statistics and monitoring
    size_t get_hit_count() const { return hit_count_.load(); }
    size_t get_miss_count() const { return miss_count_.load(); }
    size_t get_write_count() const { return write_count_.load(); }
    double get_hit_rate() const;
    double get_compression_ratio() const;
    size_t get_disk_usage() const;
    std::vector<std::pair<CacheKey, size_t>> get_largest_files() const;
    void reset_statistics();

    // Diagnostics and debugging
    bool validate_integrity() const;
    std::vector<std::string> check_file_corruption() const;
    void repair_corrupted_files();
    std::string get_cache_info() const;
    std::vector<CacheKey> get_all_keys() const;

    // Maintenance and recovery
    bool backup(const std::filesystem::path& backup_dir) const;
    bool restore(const std::filesystem::path& backup_dir);
    void rebuild_index();
    void migrate_from_legacy_cache(const std::filesystem::path& legacy_dir);

private:
    // Cache configuration
    std::filesystem::path cache_dir_;
    size_t max_size_bytes_;
    CompressionOptions comp_options_;
    EncryptionOptions enc_options_;
    bool memory_mapping_enabled_;
    bool cache_warming_enabled_;
    bool read_ahead_enabled_;

    // Cache index for fast lookup
    mutable std::shared_mutex index_mutex_;
    std::unordered_map<CacheKey, DiskCacheIndex> index_;

    // Background operations
    std::unique_ptr<BackgroundOperations> background_ops_;
    std::unique_ptr<CompressionEncryptionHandler> comp_enc_handler_;
    std::unique_ptr<FileOrganizer> file_organizer_;

    // Statistics
    std::atomic<size_t> hit_count_{0};
    std::atomic<size_t> miss_count_{0};
    std::atomic<size_t> write_count_{0};
    std::atomic<size_t> eviction_count_{0};
    std::atomic<size_t> current_size_bytes_{0};
    std::atomic<size_t> compression_ratio_num_{0};
    std::atomic<size_t> compression_ratio_den_{0};

    // Synchronization
    mutable std::shared_mutex cache_mutex_;
    std::mutex write_mutex_;

    // Private helper methods
    std::filesystem::path get_file_path_for_key(const CacheKey& key, CacheContentType content_type) const;
    bool write_entry_to_disk(const CacheKey& key, EntryPtr entry);
    EntryPtr read_entry_from_disk(const std::filesystem::path& file_path) const;
    bool remove_entry_from_disk(const CacheKey& key);

    DiskCacheEntry serialize_entry(const CacheKey& key, EntryPtr entry, std::vector<unsigned char>& data) const;
    EntryPtr deserialize_entry(const DiskCacheEntry& entry, const std::vector<unsigned char>& data) const;

    void load_index();
    void save_index() const;
    void update_index_entry(const CacheKey& key, const DiskCacheIndex& index_entry);
    void remove_from_index(const CacheKey& key);

    void perform_cleanup();
    void perform_optimization();
    void check_and_evict();

    std::vector<unsigned char> serialize_data(const T& data) const;
    T deserialize_data(const std::vector<unsigned char>& data) const;

    uint16_t calculate_checksum(const DiskCacheEntry& entry) const;
    bool validate_checksum(const DiskCacheEntry& entry) const;

    // Memory mapping (if supported)
    void* memory_map_file(const std::filesystem::path& file_path, size_t size) const;
    void memory_unmap_file(void* mapped_memory, size_t size) const;
};

} // namespace cache
} // namespace turbo_snail

#include "l2_disk_cache.ipp" // Implementation file