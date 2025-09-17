#include "compression_caching.hpp"
#include <algorithm>
#include <numeric>
#include <cstring>
#include <fstream>
#include <sstream>
#include <random>
#include <filesystem>

#ifdef USE_LZ4
extern "C" {
#include <lz4.h>
}
#endif

#ifdef USE_ZSTD
#include <zstd.h>
#endif

namespace TurboSnail {

CompressionCache::CompressionCache() : CompressionCache(CacheConfig{}) {}

CompressionCache::CompressionCache(const CacheConfig& config) : config_(config) {}

CompressionCache::~CompressionCache() {
    stop_cache();
}

bool CompressionCache::initialize() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    // Initialize compression libraries
    if (config_.enable_compression) {
        // Test compression algorithms availability
        // This would typically check for library availability
    }

    return true;
}

bool CompressionCache::start_cache() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    if (is_running_) {
        return true;
    }

    is_running_ = true;
    maintenance_thread_ = std::thread(&CompressionCache::maintenance_worker, this);

    if (config_.enable_compression) {
        start_compression_workers();
    }

    return true;
}

bool CompressionCache::stop_cache() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    if (!is_running_) {
        return true;
    }

    is_running_ = false;
    if (maintenance_thread_.joinable()) {
        maintenance_thread_.join();
    }

    if (config_.enable_compression) {
        stop_compression_workers();
    }

    save_cache_state();
    return true;
}

CompressionResult CompressionCache::compress_data(
    const std::vector<uint8_t>& data,
    CompressionAlgorithm algorithm,
    CompressionLevel level) {

    CompressionResult result;
    result.original_size = data.size();

    if (data.empty()) {
        result.success = true;
        result.compression_ratio = 1.0;
        return result;
    }

    auto start_time = std::chrono::steady_clock::now();

    try {
        if (algorithm == CompressionAlgorithm::AUTO || algorithm == CompressionAlgorithm::NONE) {
            if (config_.enable_adaptive_compression) {
                algorithm = select_optimal_algorithm(data);
            } else {
                algorithm = config_.default_algorithm;
            }
        }

        if (level == CompressionLevel::NONE) {
            level = config_.compression_level;
        }

        result = compress_internal(data, algorithm, level);

        auto end_time = std::chrono::steady_clock::now();
        result.compression_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        if (result.success) {
            update_compression_stats(result);
        }

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = e.what();
    }

    return result;
}

std::vector<uint8_t> CompressionCache::decompress_data(
    const std::vector<uint8_t>& compressed_data,
    CompressionAlgorithm algorithm) {

    if (compressed_data.empty()) {
        return {};
    }

    try {
        switch (algorithm) {
            case CompressionAlgorithm::ZLIB:
            case CompressionAlgorithm::GZIP:
            case CompressionAlgorithm::DEFLATE:
                return decompress_zlib(compressed_data);
            case CompressionAlgorithm::LZ4:
                return decompress_lz4(compressed_data);
            case CompressionAlgorithm::ZSTD:
                return decompress_zstd(compressed_data);
            case CompressionAlgorithm::BROTLI:
                return decompress_brotli(compressed_data);
            case CompressionAlgorithm::NONE:
                return compressed_data;
            default:
                throw std::runtime_error("Unsupported compression algorithm");
        }
    } catch (const std::exception& e) {
        // Log error and return empty vector
        return {};
    }
}

bool CompressionCache::put(const std::string& key, const std::vector<uint8_t>& data,
                          const std::map<std::string, std::string>& metadata) {

    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    // Check if we need to evict entries
    if (index_.entries.size() >= config_.max_entries ||
        stats_.current_size_bytes + data.size() > config_.max_size_bytes) {
        evict_entries();
    }

    CacheEntry entry;
    entry.key = key;
    entry.data = data;
    entry.creation_time = std::chrono::system_clock::now();
    entry.access_time = entry.creation_time;
    entry.access_count = 1;
    entry.metadata = metadata;

    // Compress data if enabled
    if (config_.enable_compression) {
        entry.compression_result = compress_data(data);
        if (entry.compression_result.success) {
            entry.data = entry.compression_result.compressed_data;
        }
    }

    // Calculate cost (simple implementation)
    entry.cost = data.size() * 0.001; // Cost based on size

    // Add to cache
    index_.entries[key] = entry;

    // Update eviction queues
    double timestamp = std::chrono::duration<double>(
        entry.access_time.time_since_epoch()).count();
    index_.lru_queue.emplace(timestamp, key);
    index_.lfu_queue.emplace(entry.access_count, key);
    index_.fifo_queue.push(key);

    // Update LRU structures (for compatibility)
    index_.lru_list.push_front(key);
    index_.lru_map[key] = index_.lru_list.begin();
    index_.lfu_counts[key] = entry.access_count;

    // Update statistics
    stats_.total_entries++;
    stats_.current_size_bytes += entry.data.size();

    return true;
}

std::optional<std::vector<uint8_t>> CompressionCache::get(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    auto it = index_.entries.find(key);
    if (it == index_.entries.end()) {
        stats_.total_misses++;
        return std::nullopt;
    }

    CacheEntry& entry = it->second;

    // Check if entry is expired
    if (is_entry_expired(entry)) {
        remove(key);
        stats_.total_misses++;
        return std::nullopt;
    }

    // Update access statistics
    entry.access_time = std::chrono::system_clock::now();
    entry.access_count++;

    // Update eviction queues with new metrics
    double timestamp = std::chrono::duration<double>(
        entry.access_time.time_since_epoch()).count();
    index_.lru_queue.emplace(timestamp, key);
    index_.lfu_queue.emplace(entry.access_count, key);

    update_access_statistics(key);

    // Decompress data if needed
    std::vector<uint8_t> result_data;
    if (entry.compression_result.success) {
        result_data = decompress_data(entry.data, entry.compression_result.algorithm_used);
    } else {
        result_data = entry.data;
    }

    stats_.total_hits++;
    return result_data;
}

bool CompressionCache::remove(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    auto it = index_.entries.find(key);
    if (it == index_.entries.end()) {
        return false;
    }

    // Update statistics
    stats_.current_size_bytes -= it->second.data.size();

    // Remove from LRU structures
    auto lru_it = index_.lru_map.find(key);
    if (lru_it != index_.lru_map.end()) {
        index_.lru_list.erase(lru_it->second);
        index_.lru_map.erase(lru_it);
    }

    // Remove from entries
    index_.entries.erase(it);

    return true;
}

bool CompressionCache::contains(const std::string& key) const {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    auto it = index_.entries.find(key);
    if (it == index_.entries.end()) {
        return false;
    }

    return !is_entry_expired(it->second);
}

CacheStatistics CompressionCache::get_statistics() const {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    CacheStatistics stats = stats_;
    calculate_hit_rate();
    calculate_average_access_time();

    return stats;
}

void CompressionCache::clear_cache() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    index_.entries.clear();
    index_.lru_list.clear();
    index_.lru_map.clear();

    stats_.current_size_bytes = 0;
    stats_.total_entries = 0;
}

void CompressionCache::cleanup_expired() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    std::vector<std::string> expired_keys;
    for (const auto& [key, entry] : index_.entries) {
        if (is_entry_expired(entry)) {
            expired_keys.push_back(key);
        }
    }

    for (const auto& key : expired_keys) {
        remove(key);
    }
}

void CompressionCache::maintenance_worker() {
    while (is_running_) {
        {
            std::unique_lock<std::shared_mutex> lock(cache_mutex_);
            cleanup_expired_entries();
            optimize_cache();
            analyze_compression_performance();
        }

        std::this_thread::sleep_for(maintenance_interval_);
    }
}

CompressionResult CompressionCache::compress_internal(
    const std::vector<uint8_t>& data,
    CompressionAlgorithm algorithm,
    CompressionLevel level) {

    CompressionResult result;

    try {
        switch (algorithm) {
            case CompressionAlgorithm::ZLIB:
                result = compress_zlib(data, level);
                break;
            case CompressionAlgorithm::GZIP:
                result = compress_gzip(data, level);
                break;
            case CompressionAlgorithm::LZ4:
                result = compress_lz4(data, level);
                break;
            case CompressionAlgorithm::ZSTD:
                result = compress_zstd(data, level);
                break;
            case CompressionAlgorithm::BROTLI:
                result = compress_brotli(data, level);
                break;
            default:
                throw std::runtime_error("Unsupported compression algorithm");
        }

        result.algorithm_used = algorithm;

        if (result.success) {
            result.compression_ratio = static_cast<double>(result.original_size) / result.compressed_size;
        }

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = e.what();
    }

    return result;
}

CompressionResult CompressionCache::compress_zlib(const std::vector<uint8_t>& data, CompressionLevel level) {
    CompressionResult result;
    result.original_size = data.size();

    if (data.empty()) {
        result.success = true;
        result.compressed_size = 0;
        return result;
    }

    // Calculate buffer size
    uLongf compressed_size = compressBound(data.size());
    std::vector<uint8_t> compressed_data(compressed_size);

    // Set compression level
    int zlib_level = Z_DEFAULT_COMPRESSION;
    switch (level) {
        case CompressionLevel::FASTEST: zlib_level = Z_BEST_SPEED; break;
        case CompressionLevel::DEFAULT: zlib_level = Z_DEFAULT_COMPRESSION; break;
        case CompressionLevel::BEST: zlib_level = Z_BEST_COMPRESSION; break;
        default: zlib_level = Z_DEFAULT_COMPRESSION; break;
    }

    // Compress data
    int ret = compress2(compressed_data.data(), &compressed_size,
                       data.data(), data.size(), zlib_level);

    if (ret == Z_OK) {
        compressed_data.resize(compressed_size);
        result.compressed_data = compressed_data;
        result.compressed_size = compressed_size;
        result.success = true;
    } else {
        result.success = false;
        result.error_message = "ZLIB compression failed";
    }

    return result;
}

CompressionResult CompressionCache::compress_gzip(const std::vector<uint8_t>& data, CompressionLevel level) {
    // For simplicity, using ZLIB with gzip header
    // In a real implementation, you'd use gzip-specific functions
    return compress_zlib(data, level);
}

CompressionResult CompressionCache::compress_lz4(const std::vector<uint8_t>& data, CompressionLevel level) {
    CompressionResult result;
    result.original_size = data.size();

    if (data.empty()) {
        result.success = true;
        result.compressed_size = 0;
        return result;
    }

#ifdef USE_LZ4
    // Calculate compressed size
    int compressed_size = LZ4_compressBound(data.size());
    std::vector<uint8_t> compressed_data(compressed_size);

    // Set compression level
    int lz4_level = static_cast<int>(level);
    if (lz4_level > LZ4HC_CLEVEL_MAX) {
        lz4_level = LZ4HC_CLEVEL_MAX;
    }

    // Compress data
    int result_size = LZ4_compress_HC(reinterpret_cast<const char*>(data.data()),
                                      reinterpret_cast<char*>(compressed_data.data()),
                                      data.size(), compressed_size, lz4_level);

    if (result_size > 0) {
        compressed_data.resize(result_size);
        result.compressed_data = compressed_data;
        result.compressed_size = result_size;
        result.success = true;
    } else {
        result.success = false;
        result.error_message = "LZ4 compression failed";
    }
#else
    // Fallback to ZLIB if LZ4 is not available
    result = compress_zlib(data, level);
#endif

    return result;
}

CompressionResult CompressionCache::compress_zstd(const std::vector<uint8_t>& data, CompressionLevel level) {
    CompressionResult result;
    result.original_size = data.size();

    if (data.empty()) {
        result.success = true;
        result.compressed_size = 0;
        return result;
    }

#ifdef USE_ZSTD
    // Set compression level
    int zstd_level = static_cast<int>(level);
    if (zstd_level > ZSTD_maxCLevel()) {
        zstd_level = ZSTD_maxCLevel();
    }

    // Calculate compressed size
    size_t compressed_size = ZSTD_compressBound(data.size());
    std::vector<uint8_t> compressed_data(compressed_size);

    // Compress data
    size_t result_size = ZSTD_compress(compressed_data.data(), compressed_size,
                                      data.data(), data.size(), zstd_level);

    if (!ZSTD_isError(result_size)) {
        compressed_data.resize(result_size);
        result.compressed_data = compressed_data;
        result.compressed_size = result_size;
        result.success = true;
    } else {
        result.success = false;
        result.error_message = ZSTD_getErrorName(result_size);
    }
#else
    // Fallback to ZLIB if ZSTD is not available
    result = compress_zlib(data, level);
#endif

    return result;
}

CompressionResult CompressionCache::compress_brotli(const std::vector<uint8_t>& data, CompressionLevel level) {
    // Brotli implementation would go here
    // For now, fallback to ZLIB
    return compress_zlib(data, level);
}

std::vector<uint8_t> CompressionCache::decompress_zlib(const std::vector<uint8_t>& compressed_data) {
    if (compressed_data.empty()) {
        return {};
    }

    // Estimate decompressed size (4x original as a guess)
    size_t estimated_size = compressed_data.size() * 4;
    std::vector<uint8_t> decompressed_data(estimated_size);

    uLongf decompressed_size = estimated_size;
    int ret = uncompress(decompressed_data.data(), &decompressed_size,
                        compressed_data.data(), compressed_data.size());

    if (ret == Z_OK) {
        decompressed_data.resize(decompressed_size);
        return decompressed_data;
    } else {
        // Try with larger buffer if needed
        estimated_size *= 2;
        decompressed_data.resize(estimated_size);
        decompressed_size = estimated_size;

        ret = uncompress(decompressed_data.data(), &decompressed_size,
                        compressed_data.data(), compressed_data.size());

        if (ret == Z_OK) {
            decompressed_data.resize(decompressed_size);
            return decompressed_data;
        }
    }

    throw std::runtime_error("ZLIB decompression failed");
}

std::vector<uint8_t> CompressionCache::decompress_lz4(const std::vector<uint8_t>& compressed_data) {
    if (compressed_data.empty()) {
        return {};
    }

#ifdef USE_LZ4
    // Estimate decompressed size (use header if available, otherwise guess)
    size_t estimated_size = compressed_data.size() * 4;
    std::vector<uint8_t> decompressed_data(estimated_size);

    int result_size = LZ4_decompress_safe(reinterpret_cast<const char*>(compressed_data.data()),
                                          reinterpret_cast<char*>(decompressed_data.data()),
                                          compressed_data.size(), estimated_size);

    if (result_size > 0) {
        decompressed_data.resize(result_size);
        return decompressed_data;
    }
#endif

    throw std::runtime_error("LZ4 decompression failed");
}

std::vector<uint8_t> CompressionCache::decompress_zstd(const std::vector<uint8_t>& compressed_data) {
    if (compressed_data.empty()) {
        return {};
    }

#ifdef USE_ZSTD
    // Get decompressed size from frame header
    size_t decompressed_size = ZSTD_getFrameContentSize(compressed_data.data(), compressed_data.size());
    if (decompressed_size == ZSTD_CONTENTSIZE_ERROR || decompressed_size == ZSTD_CONTENTSIZE_UNKNOWN) {
        // Estimate size
        decompressed_size = compressed_data.size() * 4;
    }

    std::vector<uint8_t> decompressed_data(decompressed_size);

    size_t result_size = ZSTD_decompress(decompressed_data.data(), decompressed_size,
                                         compressed_data.data(), compressed_data.size());

    if (!ZSTD_isError(result_size)) {
        decompressed_data.resize(result_size);
        return decompressed_data;
    }
#endif

    throw std::runtime_error("ZSTD decompression failed");
}

std::vector<uint8_t> CompressionCache::decompress_brotli(const std::vector<uint8_t>& compressed_data) {
    // Brotli decompression would go here
    throw std::runtime_error("Brotli decompression not implemented");
}

CompressionAlgorithm CompressionCache::select_optimal_algorithm(const std::vector<uint8_t>& data) {
    auto characteristics = analyze_data_characteristics(data);

    // Select algorithm based on data characteristics
    if (characteristics.empty()) {
        return config_.default_algorithm;
    }

    // Find algorithm with best estimated ratio
    auto best_it = std::max_element(characteristics.begin(), characteristics.end(),
                                   [](const auto& a, const auto& b) {
                                       return a.second < b.second;
                                   });

    return best_it->first;
}

std::vector<std::pair<CompressionAlgorithm, double>> CompressionCache::analyze_data_characteristics(
    const std::vector<uint8_t>& data) {

    std::vector<std::pair<CompressionAlgorithm, double>> characteristics;

    // Simple analysis - in a real implementation, you'd do more sophisticated analysis
    double entropy = calculate_entropy(data);
    double repetition_score = calculate_repetition_score(data);

    // Estimate compression ratios based on data characteristics
    characteristics.emplace_back(CompressionAlgorithm::ZLIB, estimate_compression_ratio(data, CompressionAlgorithm::ZLIB));
    characteristics.emplace_back(CompressionAlgorithm::LZ4, estimate_compression_ratio(data, CompressionAlgorithm::LZ4));
    characteristics.emplace_back(CompressionAlgorithm::ZSTD, estimate_compression_ratio(data, CompressionAlgorithm::ZSTD));

    return characteristics;
}

double CompressionCache::calculate_entropy(const std::vector<uint8_t>& data) {
    if (data.empty()) {
        return 0.0;
    }

    std::array<int, 256> frequency{0};
    for (uint8_t byte : data) {
        frequency[byte]++;
    }

    double entropy = 0.0;
    double size = data.size();

    for (int count : frequency) {
        if (count > 0) {
            double probability = count / size;
            entropy -= probability * std::log2(probability);
        }
    }

    return entropy;
}

double CompressionCache::calculate_repetition_score(const std::vector<uint8_t>& data) {
    if (data.size() < 2) {
        return 0.0;
    }

    int repetitions = 0;
    for (size_t i = 1; i < data.size(); ++i) {
        if (data[i] == data[i - 1]) {
            repetitions++;
        }
    }

    return static_cast<double>(repetitions) / (data.size() - 1);
}

double CompressionCache::estimate_compression_ratio(const std::vector<uint8_t>& data, CompressionAlgorithm algorithm) {
    // Simple estimation based on data characteristics
    double entropy = calculate_entropy(data);
    double repetition = calculate_repetition_score(data);

    // Different algorithms have different strengths
    switch (algorithm) {
        case CompressionAlgorithm::ZLIB:
        case CompressionAlgorithm::GZIP:
            return 1.0 + (8.0 - entropy) * 0.3 + repetition * 2.0;
        case CompressionAlgorithm::LZ4:
            return 1.0 + repetition * 3.0; // LZ4 is good with repetitive data
        case CompressionAlgorithm::ZSTD:
            return 1.0 + (8.0 - entropy) * 0.4 + repetition * 2.5;
        default:
            return 1.0;
    }
}

void CompressionCache::evict_entries() {
    switch (config_.strategy) {
        case CacheStrategy::LRU:
            evict_lru();
            break;
        case CacheStrategy::LFU:
            evict_lfu();
            break;
        case CacheStrategy::FIFO:
            evict_fifo();
            break;
        default:
            evict_lru(); // Default to LRU
            break;
    }
}

void CompressionCache::evict_lru() {
    while ((index_.entries.size() >= config_.max_entries ||
            stats_.current_size_bytes >= config_.max_size_bytes) &&
           !index_.lru_queue.empty()) {

        auto [timestamp, key_to_evict] = index_.lru_queue.top();
        index_.lru_queue.pop();

        // Verify the entry still exists and matches our timestamp
        auto it = index_.entries.find(key_to_evict);
        if (it != index_.entries.end()) {
            double current_timestamp = std::chrono::duration<double>(
                it->second.access_time.time_since_epoch()).count();
            if (std::abs(current_timestamp - timestamp) < 1.0) { // Within 1 second
                remove(key_to_evict);
                stats_.total_evictions++;
            }
        }
    }
}

void CompressionCache::evict_lfu() {
    while ((index_.entries.size() >= config_.max_entries ||
            stats_.current_size_bytes >= config_.max_size_bytes) &&
           !index_.lfu_queue.empty()) {

        auto [access_count, key_to_evict] = index_.lfu_queue.top();
        index_.lfu_queue.pop();

        // Verify the entry still exists and matches our access count
        auto it = index_.entries.find(key_to_evict);
        if (it != index_.entries.end() && it->second.access_count == access_count) {
            remove(key_to_evict);
            stats_.total_evictions++;
        }
    }
}

void CompressionCache::evict_fifo() {
    while ((index_.entries.size() >= config_.max_entries ||
            stats_.current_size_bytes >= config_.max_size_bytes) &&
           !index_.fifo_queue.empty()) {

        std::string key_to_evict = index_.fifo_queue.front();
        index_.fifo_queue.pop();

        // Verify the entry still exists
        auto it = index_.entries.find(key_to_evict);
        if (it != index_.entries.end()) {
            remove(key_to_evict);
            stats_.total_evictions++;
        }
    }
}

void CompressionCache::update_access_statistics(const std::string& key) {
    // Update LRU list
    auto lru_it = index_.lru_map.find(key);
    if (lru_it != index_.lru_map.end()) {
        index_.lru_list.erase(lru_it->second);
        index_.lru_list.push_front(key);
        index_.lru_map[key] = index_.lru_list.begin();
    }
}

void CompressionCache::update_compression_stats(const CompressionResult& result) {
    if (result.success) {
        stats_.algorithm_usage[result.algorithm_used]++;
        stats_.avg_compression_ratios[result.algorithm_used] =
            (stats_.avg_compression_ratios[result.algorithm_used] * 0.9 + result.compression_ratio * 0.1);
    }
}

bool CompressionCache::is_entry_expired(const CacheEntry& entry) const {
    auto now = std::chrono::system_clock::now();
    return (now - entry.creation_time) > config_.default_ttl;
}

void CompressionCache::cleanup_expired_entries() {
    std::vector<std::string> expired_keys;
    for (const auto& [key, entry] : index_.entries) {
        if (is_entry_expired(entry)) {
            expired_keys.push_back(key);
        }
    }

    for (const auto& key : expired_keys) {
        remove(key);
    }
}

void CompressionCache::calculate_hit_rate() {
    size_t total_accesses = stats_.total_hits + stats_.total_misses;
    if (total_accesses > 0) {
        stats_.hit_rate = static_cast<double>(stats_.total_hits) / total_accesses;
    }
}

void CompressionCache::calculate_average_access_time() {
    // Simple implementation - would need actual timing data
    stats_.avg_access_time_ms = 1.0; // Placeholder
}

void CompressionCache::start_compression_workers() {
    num_workers_ = std::min(4u, std::thread::hardware_concurrency());

    for (size_t i = 0; i < num_workers_; ++i) {
        auto worker = std::make_unique<CompressionWorker>();
        worker->running = true;
        worker->worker_thread = std::thread(&CompressionCache::compression_worker_main, this, std::ref(*worker));
        compression_workers_.push_back(std::move(worker));
    }
}

void CompressionCache::stop_compression_workers() {
    for (auto& worker : compression_workers_) {
        worker->running = false;
        worker->queue_cv.notify_all();
        if (worker->worker_thread.joinable()) {
            worker->worker_thread.join();
        }
    }
    compression_workers_.clear();
}

void CompressionCache::compression_worker_main(CompressionWorker& worker) {
    while (worker.running) {
        std::function<void()> task;

        {
            std::unique_lock<std::mutex> lock(worker.queue_mutex);
            worker.queue_cv.wait(lock, [&]() {
                return !worker.task_queue.empty() || !worker.running;
            });

            if (!worker.running) {
                break;
            }

            if (!worker.task_queue.empty()) {
                task = std::move(worker.task_queue.front());
                worker.task_queue.pop();
            }
        }

        if (task) {
            try {
                task();
            } catch (const std::exception& e) {
                // Log error
            }
        }
    }
}

void CompressionCache::optimize_cache() {
    optimize_cache_size();
    optimize_compression_levels();
    balance_memory_usage();
}

void CompressionCache::analyze_compression_performance() {
    // Analyze compression performance and adapt strategies
    if (config_.enable_adaptive_compression) {
        adapt_compression_strategy();
    }
}

void CompressionCache::optimize_cache_size() {
    // Adjust cache size based on performance
    if (stats_.hit_rate < 0.5) {
        // Low hit rate, consider increasing cache size
        config_.max_size_bytes = static_cast<size_t>(config_.max_size_bytes * 1.1);
    } else if (stats_.hit_rate > 0.9) {
        // High hit rate, consider reducing cache size
        config_.max_size_bytes = static_cast<size_t>(config_.max_size_bytes * 0.95);
    }
}

void CompressionCache::optimize_compression_levels() {
    // Adjust compression levels based on performance
    // This would involve analyzing compression ratios and speeds
}

void CompressionCache::balance_memory_usage() {
    // Balance memory usage between compressed and uncompressed data
}

void CompressionCache::adapt_compression_strategy() {
    // Adapt compression strategy based on recent performance
}

std::string CompressionCache::generate_cache_report() const {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    std::stringstream report;
    report << "Compression Cache Report\n";
    report << "=======================\n\n";

    report << "Configuration:\n";
    report << "  Max Size: " << config_.max_size_bytes << " bytes\n";
    report << "  Max Entries: " << config_.max_entries << "\n";
    report << "  Strategy: " << static_cast<int>(config_.strategy) << "\n";
    report << "  Compression: " << (config_.enable_compression ? "Enabled" : "Disabled") << "\n\n";

    report << "Statistics:\n";
    report << "  Current Entries: " << index_.entries.size() << "\n";
    report << "  Current Size: " << stats_.current_size_bytes << " bytes\n";
    report << "  Total Hits: " << stats_.total_hits << "\n";
    report << "  Total Misses: " << stats_.total_misses << "\n";
    report << "  Hit Rate: " << (stats_.hit_rate * 100) << "%\n";
    report << "  Total Evictions: " << stats_.total_evictions << "\n\n";

    report << "Algorithm Usage:\n";
    for (const auto& [algorithm, usage] : stats_.algorithm_usage) {
        report << "  " << static_cast<int>(algorithm) << ": " << usage << " uses\n";
    }

    return report.str();
}

std::map<std::string, std::string> CompressionCache::get_optimization_recommendations() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    std::map<std::string, std::string> recommendations;

    if (stats_.hit_rate < 0.3) {
        recommendations["cache_size"] = "Consider increasing cache size to improve hit rate";
    }

    if (stats_.hit_rate > 0.95) {
        recommendations["cache_size"] = "Cache is performing well, could reduce size";
    }

    if (config_.enable_compression) {
        recommendations["compression"] = "Compression is enabled and working";
    } else {
        recommendations["compression"] = "Consider enabling compression to save memory";
    }

    return recommendations;
}

void CompressionCache::save_cache_state() {
    // Implementation would save cache state to persistent storage
}

void CompressionCache::load_cache_state() {
    // Implementation would load cache state from persistent storage
}

}