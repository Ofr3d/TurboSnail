#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <queue>
#include <list>
#include <functional>
#include <variant>
#include <array>
#include <zlib.h>

namespace TurboSnail {

enum class CompressionAlgorithm {
    NONE,
    ZLIB,
    GZIP,
    DEFLATE,
    LZ4,
    ZSTD,
    BROTLI
};

enum class CompressionLevel {
    NONE = 0,
    FASTEST = 1,
    DEFAULT = 6,
    BEST = 9,
    ULTRA = 12
};

enum class CacheStrategy {
    LRU,
    LFU,
    FIFO,
    ARC,
    TLRU
};

struct CompressionResult {
    std::vector<uint8_t> compressed_data;
    size_t original_size{0};
    size_t compressed_size{0};
    double compression_ratio{0.0};
    CompressionAlgorithm algorithm_used;
    std::chrono::milliseconds compression_time{0};
    bool success{false};
    std::string error_message;
};

struct CacheEntry {
    std::string key;
    std::vector<uint8_t> data;
    CompressionResult compression_result;
    std::chrono::system_clock::time_point access_time;
    std::chrono::system_clock::time_point creation_time;
    size_t access_count{0};
    std::map<std::string, std::string> metadata;
    double cost{0.0};
};

struct CacheStatistics {
    size_t total_entries{0};
    size_t total_hits{0};
    size_t total_misses{0};
    size_t total_evictions{0};
    size_t current_size_bytes{0};
    size_t max_size_bytes{0};
    double hit_rate{0.0};
    double avg_access_time_ms{0.0};
    std::map<CompressionAlgorithm, size_t> algorithm_usage;
    std::map<CompressionAlgorithm, double> avg_compression_ratios;
};

struct CacheConfig {
    size_t max_size_bytes{100 * 1024 * 1024}; // 100MB
    size_t max_entries{10000};
    CacheStrategy strategy{CacheStrategy::LRU};
    std::chrono::seconds default_ttl{3600}; // 1 hour
    CompressionAlgorithm default_algorithm{CompressionAlgorithm::ZLIB};
    CompressionLevel compression_level{CompressionLevel::DEFAULT};
    bool enable_compression{true};
    bool enable_preloading{false};
    bool enable_adaptive_compression{true};
};

class CompressionCache {
public:
    CompressionCache();
    explicit CompressionCache(const CacheConfig& config);
    ~CompressionCache();

    bool initialize();
    bool start_cache();
    bool stop_cache();

    CompressionResult compress_data(const std::vector<uint8_t>& data,
                                  CompressionAlgorithm algorithm = CompressionAlgorithm::AUTO,
                                  CompressionLevel level = CompressionLevel::DEFAULT);

    std::vector<uint8_t> decompress_data(const std::vector<uint8_t>& compressed_data,
                                        CompressionAlgorithm algorithm);

    bool put(const std::string& key, const std::vector<uint8_t>& data,
            const std::map<std::string, std::string>& metadata = {});

    std::optional<std::vector<uint8_t>> get(const std::string& key);
    bool remove(const std::string& key);
    bool contains(const std::string& key) const;

    void set_ttl(const std::string& key, std::chrono::seconds ttl);
    void set_metadata(const std::string& key, const std::map<std::string, std::string>& metadata);

    CacheStatistics get_statistics() const;
    void clear_cache();
    void cleanup_expired();

    void preload_data(const std::map<std::string, std::vector<uint8_t>>& data_map);
    void warm_up_cache(const std::vector<std::string>& keys);

    std::vector<std::string> get_keys() const;
    std::vector<CacheEntry> get_entries() const;

    void set_config(const CacheConfig& config);
    CacheConfig get_config() const;

    void optimize_cache();
    void analyze_compression_performance();
    void adapt_compression_strategy();

    std::string generate_cache_report() const;
    std::map<std::string, std::string> get_optimization_recommendations();

private:
    struct CompressionWorker {
        std::thread worker_thread;
        std::queue<std::function<void()>> task_queue;
        std::mutex queue_mutex;
        std::condition_variable queue_cv;
        std::atomic<bool> running{false};
    };

    struct CacheIndex {
        // O(1) access to all data structures
        std::unordered_map<std::string, CacheEntry> entries;
        std::list<std::string> lru_list;
        std::unordered_map<std::string, std::list<std::string>::iterator> lru_map;
        std::unordered_map<std::string, size_t> lfu_counts;

        // O(1) eviction candidates using priority queues
        std::priority_queue<std::pair<double, std::string>, std::vector<std::pair<double, std::string>>, std::greater<>> lru_queue;
        std::priority_queue<std::pair<size_t, std::string>, std::vector<std::pair<size_t, std::string>>, std::greater<>> lfu_queue;
        std::queue<std::string> fifo_queue;

        mutable std::shared_mutex mutex;
    };

    mutable std::shared_mutex cache_mutex_;
    std::atomic<bool> is_running_{false};
    std::thread maintenance_thread_;
    std::vector<std::unique_ptr<CompressionWorker>> compression_workers_;

    CacheConfig config_;
    CacheStatistics stats_;
    CacheIndex index_;
    std::chrono::system_clock::time_point last_optimization_;

    std::chrono::seconds maintenance_interval_{60};
    std::size_t num_workers_{4};

    void maintenance_worker();
    void compression_worker_main(CompressionWorker& worker);

    CompressionResult compress_zlib(const std::vector<uint8_t>& data, CompressionLevel level);
    CompressionResult compress_gzip(const std::vector<uint8_t>& data, CompressionLevel level);
    CompressionResult compress_lz4(const std::vector<uint8_t>& data, CompressionLevel level);
    CompressionResult compress_zstd(const std::vector<uint8_t>& data, CompressionLevel level);
    CompressionResult compress_brotli(const std::vector<uint8_t>& data, CompressionLevel level);

    std::vector<uint8_t> decompress_zlib(const std::vector<uint8_t>& compressed_data);
    std::vector<uint8_t> decompress_gzip(const std::vector<uint8_t>& compressed_data);
    std::vector<uint8_t> decompress_lz4(const std::vector<uint8_t>& compressed_data);
    std::vector<uint8_t> decompress_zstd(const std::vector<uint8_t>& compressed_data);
    std::vector<uint8_t> decompress_brotli(const std::vector<uint8_t>& compressed_data);

    CompressionResult compress_internal(const std::vector<uint8_t>& data,
                                       CompressionAlgorithm algorithm,
                                       CompressionLevel level);

    CompressionAlgorithm select_optimal_algorithm(const std::vector<uint8_t>& data);
    double estimate_compression_ratio(const std::vector<uint8_t>& data, CompressionAlgorithm algorithm);

    void evict_entries();
    void evict_lru();
    void evict_lfu();
    void evict_fifo();

    void update_access_statistics(const std::string& key);
    void update_compression_stats(const CompressionResult& result);

    bool is_entry_expired(const CacheEntry& entry) const;
    void cleanup_expired_entries();

    void calculate_hit_rate();
    void calculate_average_access_time();

    void start_compression_workers();
    void stop_compression_workers();

    template<typename Func>
    void enqueue_compression_task(Func&& task);

    std::vector<uint8_t> adaptive_compress(const std::vector<uint8_t>& data);
    std::vector<std::pair<CompressionAlgorithm, double>> analyze_data_characteristics(const std::vector<uint8_t>& data);

    void optimize_cache_size();
    void optimize_compression_levels();
    void balance_memory_usage();

    std::map<std::string, std::string> generate_recommendations_internal();
    void save_cache_state();
    void load_cache_state();
};

}