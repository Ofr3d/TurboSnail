/**
 * @file cache_manager.ipp
 * @brief Implementation of the multi-level cache manager
 */

#pragma once

#include "cache_manager.hpp"
#include "l1_memory_cache.hpp"
#include "l2_disk_cache.hpp"
#include "l3_archive_cache.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>

namespace turbo_snail {
namespace cache {

template<typename T>
CacheManager<T>::CacheManager(const CacheConfig& config)
    : config_(config),
      l1_cache_(std::make_unique<L1MemoryCache<T>>(config.l1_max_size_mb, EvictionPolicy::ARC)),
      l2_cache_(std::make_unique<L2DiskCache<T>>(config.l2_max_size_gb, config.cache_directory)),
      l3_cache_(std::make_unique<L3ArchiveCache<T>>(config.l3_max_size_gb, config.archive_directory)) {

    // Validate configuration
    validate_config();

    // Initialize cache directories
    initialize_cache_directories();

    utils::Logger::instance().info("CacheManager initialized with L1: {}MB, L2: {}GB, L3: {}GB",
                                   config.l1_max_size_mb, config.l2_max_size_gb, config.l3_max_size_gb);
}

template<typename T>
CacheManager<T>::~CacheManager() {
    stop_performance_monitoring();

    // Flush any pending operations
    if (config_.enable_background_cleanup) {
        cleanup_expired_entries();
    }

    utils::Logger::instance().info("CacheManager shutdown complete");
}

template<typename T>
void CacheManager<T>::validate_config() {
    if (config_.l1_max_size_mb == 0) {
        config_.l1_max_size_mb = 512; // Default 512MB
    }

    if (config_.l2_max_size_gb == 0) {
        config_.l2_max_size_gb = 10; // Default 10GB
    }

    if (config_.l3_max_size_gb == 0) {
        config_.l3_max_size_gb = 100; // Default 100GB
    }

    if (config_.cache_directory.empty()) {
        config_.cache_directory = std::filesystem::temp_directory_path() / "turbo_snail_cache";
    }

    if (config_.archive_directory.empty()) {
        config_.archive_directory = config_.cache_directory / "archive";
    }
}

template<typename T>
void CacheManager<T>::initialize_cache_directories() {
    try {
        std::filesystem::create_directories(config_.cache_directory);
        std::filesystem::create_directories(config_.archive_directory);

        // Set proper permissions
        std::filesystem::permissions(config_.cache_directory,
                                    std::filesystem::perms::owner_all |
                                    std::filesystem::perms::group_read |
                                    std::filesystem::perms::group_exec);

        utils::Logger::instance().info("Cache directories initialized: {}, {}",
                                       config_.cache_directory.string(),
                                       config_.archive_directory.string());
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to initialize cache directories: {}", e.what());
        throw;
    }
}

template<typename T>
std::future<CacheResult> CacheManager<T>::get_async(const CacheKey& key) {
    return std::async(std::launch::async, [this, key]() {
        return get(key);
    });
}

template<typename T>
std::pair<CacheResult, T> CacheManager<T>::get_with_fallback(std::function<T()> fallback_generator, bool cache_result) {
    utils::PerformanceTimer timer("cache_get_with_fallback");

    // Try to get from cache
    auto result = get("");
    if (result.first == CacheResult::HIT) {
        return result;
    }

    // Generate fallback value
    timer.start();
    T fallback_value = fallback_generator();
    timer.stop();

    // Cache the result if requested
    if (cache_result) {
        put("", std::move(fallback_value));
    }

    return {CacheResult::MISS, fallback_value};
}

template<typename T>
CacheResult CacheManager<T>::put(const CacheKey& key, T&& data, const CacheEntryMetadata& metadata) {
    utils::PerformanceTimer timer("cache_put");
    timer.start();

    CacheResult result = CacheResult::ERROR;

    try {
        // Determine optimal cache level based on data size and priority
        size_t data_size = estimate_data_size(data);
        CacheLevel optimal_level = determine_optimal_cache_level(data_size, metadata.priority);

        switch (optimal_level) {
            case CacheLevel::L1:
                result = l1_cache_->put(key, std::forward<T>(data), metadata);
                break;
            case CacheLevel::L2:
                result = l2_cache_->put(key, std::forward<T>(data), metadata);
                // Also try to put in L1 if there's space
                if (result == CacheResult::INSERTED && data_size < config_.l1_max_size_mb * 1024 * 1024 / 10) {
                    l1_cache_->put(key, data, metadata);
                }
                break;
            case CacheLevel::L3:
                result = l3_cache_->put(key, std::forward<T>(data), metadata);
                // Try L2 for frequently accessed data
                if (result == CacheResult::INSERTED && metadata.priority >= CachePriority::HIGH) {
                    l2_cache_->put(key, data, metadata);
                }
                break;
        }

        // Record the operation
        record_operation(CacheOperation::PUT, result, timer.elapsed_ms());

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Cache put operation failed: {}", e.what());
        result = CacheResult::ERROR;
    }

    return result;
}

template<typename T>
std::pair<CacheResult, T> CacheManager<T>::get(const CacheKey& key) {
    utils::PerformanceTimer timer("cache_get");
    timer.start();

    CacheResult result = CacheResult::MISS;
    T data;

    try {
        // Try L1 cache first (fastest)
        auto l1_result = l1_cache_->get(key);
        if (l1_result.first == CacheResult::HIT) {
            result = CacheResult::HIT;
            data = std::move(l1_result.second);
            record_operation(CacheOperation::GET_L1, result, timer.elapsed_ms());
            return {result, std::move(data)};
        }

        // Try L2 cache
        auto l2_result = l2_cache_->get(key);
        if (l2_result.first == CacheResult::HIT) {
            result = CacheResult::HIT;
            data = std::move(l2_result.second);

            // Promote to L1 cache for future access
            if (should_promote_to_l1(data)) {
                l1_cache_->put(key, data);
            }

            record_operation(CacheOperation::GET_L2, result, timer.elapsed_ms());
            return {result, std::move(data)};
        }

        // Try L3 cache (slowest)
        auto l3_result = l3_cache_->get(key);
        if (l3_result.first == CacheResult::HIT) {
            result = CacheResult::HIT;
            data = std::move(l3_result.second);

            // Promote to L2 cache for future access
            if (should_promote_to_l2(data)) {
                l2_cache_->put(key, data);
            }

            record_operation(CacheOperation::GET_L3, result, timer.elapsed_ms());
            return {result, std::move(data)};
        }

        record_operation(CacheOperation::GET_MISS, result, timer.elapsed_ms());

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Cache get operation failed: {}", e.what());
        result = CacheResult::ERROR;
    }

    return {result, T()};
}

template<typename T>
bool CacheManager<T>::exists(const CacheKey& key) const {
    // Check all cache levels
    return l1_cache_->exists(key) || l2_cache_->exists(key) || l3_cache_->exists(key);
}

template<typename T>
void CacheManager<T>::remove(const CacheKey& key) {
    try {
        l1_cache_->remove(key);
        l2_cache_->remove(key);
        l3_cache_->remove(key);

        utils::Logger::instance().debug("Removed key {} from all cache levels", key);
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to remove key {}: {}", key, e.what());
    }
}

template<typename T>
void CacheManager<T>::clear() {
    try {
        l1_cache_->clear();
        l2_cache_->clear();
        l3_cache_->clear();

        utils::Logger::instance().info("All cache levels cleared");
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to clear caches: {}", e.what());
    }
}

template<typename T>
void CacheManager<T>::cleanup_expired_entries() {
    try {
        l1_cache_->cleanup_expired_entries();
        l2_cache_->cleanup_expired_entries();
        l3_cache_->cleanup_expired_entries();

        utils::Logger::instance().info("Expired entries cleaned up from all cache levels");
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to cleanup expired entries: {}", e.what());
    }
}

template<typename T>
CacheStatistics CacheManager<T>::get_statistics() const {
    CacheStatistics stats;

    // Aggregate statistics from all cache levels
    auto l1_stats = l1_cache_->get_statistics();
    auto l2_stats = l2_cache_->get_statistics();
    auto l3_stats = l3_cache_->get_statistics();

    // Total operations
    stats.total_operations = l1_stats.total_operations + l2_stats.total_operations + l3_stats.total_operations;

    // Hit counts
    stats.l1_hits = l1_stats.total_hits;
    stats.l2_hits = l2_stats.total_hits;
    stats.l3_hits = l3_stats.total_hits;

    // Miss counts
    stats.l1_misses = l1_stats.total_misses;
    stats.l2_misses = l2_stats.total_misses;
    stats.l3_misses = l3_stats.total_misses;

    // Overall statistics
    stats.total_hits = stats.l1_hits + stats.l2_hits + stats.l3_hits;
    stats.total_misses = stats.l1_misses + stats.l2_misses + stats.l3_misses;
    stats.total_evictions = l1_stats.evictions + l2_stats.evictions + l3_stats.evictions;

    // Memory usage
    stats.l1_memory_used_bytes = l1_stats.memory_used_bytes;
    stats.l2_memory_used_bytes = l2_stats.memory_used_bytes;
    stats.l3_memory_used_bytes = l3_stats.memory_used_bytes;

    // Disk usage
    stats.l2_disk_used_bytes = l2_stats.disk_used_bytes;
    stats.l3_disk_used_bytes = l3_stats.disk_used_bytes;

    // Compression statistics
    stats.compression_ratio_numerator = l2_stats.compression_ratio_numerator + l3_stats.compression_ratio_numerator;
    stats.compression_ratio_denominator = l2_stats.compression_ratio_denominator + l3_stats.compression_ratio_denominator;

    // Deduplication statistics
    stats.deduplication_hits = l2_stats.deduplication_hits + l3_stats.deduplication_hits;
    stats.deduplication_space_saved_bytes = l2_stats.deduplication_space_saved_bytes + l3_stats.deduplication_space_saved_bytes;

    // Predictive caching statistics
    stats.predictive_hits = l1_stats.predictive_hits + l2_stats.predictive_hits + l3_stats.predictive_hits;
    stats.predictive_misses = l1_stats.predictive_misses + l2_stats.predictive_misses + l3_stats.predictive_misses;

    // Performance tracking
    {
        std::lock_guard<std::mutex> lock(performance_mutex_);
        stats.average_access_time_ms = total_access_time_ms_ > 0 ?
            total_access_time_ms_ / total_access_count_ : 0.0;
        stats.last_access_time = last_access_time_;
    }

    return stats;
}

template<typename T>
void CacheManager<T>::reset_statistics() {
    l1_cache_->reset_statistics();
    l2_cache_->reset_statistics();
    l3_cache_->reset_statistics();

    std::lock_guard<std::mutex> lock(performance_mutex_);
    total_access_time_ms_ = 0.0;
    total_access_count_ = 0;
    last_access_time_ = std::chrono::steady_clock::time_point{};
    operation_stats_.clear();

    utils::Logger::instance().info("Cache statistics reset");
}

template<typename T>
void CacheManager<T>::dump_statistics_to_file(const std::filesystem::path& filepath) const {
    try {
        auto stats = get_statistics();
        std::ofstream file(filepath);

        if (!file.is_open()) {
            throw std::runtime_error("Failed to open file: " + filepath.string());
        }

        file << "TurboSnail Cache Statistics\n";
        file << "===========================\n\n";
        file << "Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";

        file << "Overall Statistics:\n";
        file << "  Total Operations: " << stats.total_operations << "\n";
        file << "  Overall Hit Rate: " << (stats.overall_hit_rate() * 100) << "%\n";
        file << "  Average Access Time: " << stats.average_access_time_ms << " ms\n\n";

        file << "Cache Level Statistics:\n";
        file << "  L1 Hit Rate: " << (stats.l1_hit_rate() * 100) << "%\n";
        file << "  L2 Hit Rate: " << (stats.l2_hit_rate() * 100) << "%\n";
        file << "  L3 Hit Rate: " << (stats.l3_hit_rate() * 100) << "%\n\n";

        file << "Memory Usage:\n";
        file << "  L1 Memory: " << (stats.l1_memory_used_bytes / 1024.0 / 1024.0) << " MB\n";
        file << "  L2 Memory: " << (stats.l2_memory_used_bytes / 1024.0 / 1024.0) << " MB\n";
        file << "  L3 Memory: " << (stats.l3_memory_used_bytes / 1024.0 / 1024.0) << " MB\n\n";

        file << "Disk Usage:\n";
        file << "  L2 Disk: " << (stats.l2_disk_used_bytes / 1024.0 / 1024.0 / 1024.0) << " GB\n";
        file << "  L3 Disk: " << (stats.l3_disk_used_bytes / 1024.0 / 1024.0 / 1024.0) << " GB\n\n";

        file << "Efficiency Metrics:\n";
        file << "  Compression Ratio: " << stats.compression_ratio() << "\n";
        file << "  Deduplication Hits: " << stats.deduplication_hits << "\n";
        file << "  Space Saved: " << (stats.deduplication_space_saved_bytes / 1024.0 / 1024.0) << " MB\n";
        file << "  Predictive Hit Rate: " << (stats.predictive_hit_rate() * 100) << "%\n";

        file.close();

        utils::Logger::instance().info("Cache statistics dumped to {}", filepath.string());
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to dump statistics: {}", e.what());
    }
}

template<typename T>
void CacheManager<T>::start_performance_monitoring() {
    if (!performance_monitoring_enabled_) {
        performance_monitoring_enabled_ = true;
        performance_monitoring_running_ = true;
        performance_monitoring_thread_ = std::thread(&CacheManager<T>::performance_monitoring_worker, this);

        utils::Logger::instance().info("Cache performance monitoring started");
    }
}

template<typename T>
void CacheManager<T>::stop_performance_monitoring() {
    if (performance_monitoring_enabled_) {
        performance_monitoring_enabled_ = false;
        performance_monitoring_running_ = false;

        if (performance_monitoring_thread_.joinable()) {
            performance_monitoring_thread_.join();
        }

        utils::Logger::instance().info("Cache performance monitoring stopped");
    }
}

template<typename T>
std::vector<std::pair<std::string, double>> CacheManager<T>::get_performance_metrics() const {
    std::vector<std::pair<std::string, double>> metrics;

    auto stats = get_statistics();

    metrics.emplace_back("overall_hit_rate", stats.overall_hit_rate() * 100);
    metrics.emplace_back("l1_hit_rate", stats.l1_hit_rate() * 100);
    metrics.emplace_back("l2_hit_rate", stats.l2_hit_rate() * 100);
    metrics.emplace_back("l3_hit_rate", stats.l3_hit_rate() * 100);
    metrics.emplace_back("average_access_time_ms", stats.average_access_time_ms);
    metrics.emplace_back("compression_ratio", stats.compression_ratio());
    metrics.emplace_back("predictive_hit_rate", stats.predictive_hit_rate() * 100);
    metrics.emplace_back("l1_memory_usage_mb", stats.l1_memory_used_bytes / 1024.0 / 1024.0);
    metrics.emplace_back("l2_disk_usage_gb", stats.l2_disk_used_bytes / 1024.0 / 1024.0 / 1024.0);
    metrics.emplace_back("l3_disk_usage_gb", stats.l3_disk_used_bytes / 1024.0 / 1024.0 / 1024.0);

    return metrics;
}

template<typename T>
void CacheManager<T>::optimize_for_performance() {
    utils::Logger::instance().info("Starting cache performance optimization");

    auto stats = get_statistics();

    // Optimize based on hit rates
    if (stats.l1_hit_rate() < 0.3) {
        // L1 is too small, increase size if possible
        config_.l1_max_size_mb = std::min(config_.l1_max_size_mb * 2, static_cast<size_t>(2048));
        utils::Logger::instance().info("Increased L1 cache size to {}MB due to low hit rate", config_.l1_max_size_mb);
    }

    if (stats.l2_hit_rate() < 0.5) {
        // L2 might need optimization
        l2_cache_->optimize_storage();
        utils::Logger::instance().info("Optimized L2 cache storage");
    }

    // Cleanup expired entries
    cleanup_expired_entries();

    // Rebalance L3 archive if needed
    if (stats.l3_hit_rate() < 0.7) {
        l3_cache_->rebalance_tiers();
        utils::Logger::instance().info("Rebalanced L3 archive tiers");
    }

    utils::Logger::instance().info("Cache performance optimization complete");
}

template<typename T>
void CacheManager<T>::performance_monitoring_worker() {
    utils::Logger::instance().info("Cache performance monitoring worker started");

    while (performance_monitoring_running_) {
        try {
            // Collect performance metrics
            auto metrics = get_performance_metrics();

            // Log important metrics
            if (metrics[0].second < 50.0) { // Overall hit rate below 50%
                utils::Logger::instance().warn("Low cache hit rate detected: {:.1f}%", metrics[0].second);
            }

            // Check for high access times
            if (metrics[3].second > 10.0) { // Average access time > 10ms
                utils::Logger::instance().warn("High average access time detected: {:.2f}ms", metrics[3].second);
            }

            // Check disk usage
            double total_disk_gb = metrics[7].second + metrics[8].second;
            if (total_disk_gb > (config_.l2_max_size_gb + config_.l3_max_size_gb) * 0.9) {
                utils::Logger::instance().warn("High disk usage detected: {:.1f}GB", total_disk_gb);
            }

            // Sleep for monitoring interval
            std::this_thread::sleep_for(std::chrono::seconds(30));

        } catch (const std::exception& e) {
            utils::Logger::instance().error("Performance monitoring error: {}", e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    utils::Logger::instance().info("Cache performance monitoring worker stopped");
}

template<typename T>
CacheLevel CacheManager<T>::determine_optimal_cache_level(size_t data_size, CachePriority priority) const {
    size_t l1_limit = config_.l1_max_size_mb * 1024 * 1024;

    // High priority items go to L1 if they fit
    if (priority >= CachePriority::HIGH && data_size < l1_limit / 4) {
        return CacheLevel::L1;
    }

    // Medium items go to L2
    if (data_size < l1_limit) {
        return CacheLevel::L2;
    }

    // Large items go to L3
    return CacheLevel::L3;
}

template<typename T>
bool CacheManager<T>::should_promote_to_l1(const T& data) const {
    size_t data_size = estimate_data_size(data);
    size_t l1_limit = config_.l1_max_size_mb * 1024 * 1024;

    // Promote if it's small enough and we have space
    return data_size < l1_limit / 8; // Promote items < 1/8 of L1 size
}

template<typename T>
bool CacheManager<T>::should_promote_to_l2(const T& data) const {
    size_t data_size = estimate_data_size(data);
    size_t l1_limit = config_.l1_max_size_mb * 1024 * 1024;

    // Promote if it's larger than L1 but fits in L2
    return data_size >= l1_limit / 4 && data_size < l1_limit * 2;
}

template<typename T>
size_t CacheManager<T>::estimate_data_size(const T& data) const {
    // This is a simplified estimation
    // In a real implementation, you'd need to customize this based on T
    if constexpr (std::is_same_v<T, std::vector<char>>) {
        return data.size();
    } else if constexpr (std::is_same_v<T, std::string>) {
        return data.size();
    } else {
        // Default estimation - this should be customized for specific types
        return sizeof(T) * 2; // Rough estimate
    }
}

template<typename T>
void CacheManager<T>::record_operation(CacheOperation operation, CacheResult result, double time_ms) {
    std::lock_guard<std::mutex> lock(performance_mutex_);

    // Update access statistics
    total_access_time_ms_ += time_ms;
    total_access_count_++;
    last_access_time_ = std::chrono::steady_clock::now();

    // Update operation-specific statistics
    std::string op_key = get_operation_name(operation) + "_" + get_result_name(result);
    operation_stats_[op_key]++;

    // Log slow operations
    if (time_ms > 100.0) { // > 100ms
        utils::Logger::instance().warn("Slow cache operation: {} {} took {:.2f}ms",
                                       get_operation_name(operation), get_result_name(result), time_ms);
    }
}

template<typename T>
std::string CacheManager<T>::get_operation_name(CacheOperation operation) const {
    switch (operation) {
        case CacheOperation::GET_L1: return "GET_L1";
        case CacheOperation::GET_L2: return "GET_L2";
        case CacheOperation::GET_L3: return "GET_L3";
        case CacheOperation::GET_MISS: return "GET_MISS";
        case CacheOperation::PUT: return "PUT";
        case CacheOperation::REMOVE: return "REMOVE";
        case CacheOperation::CLEAR: return "CLEAR";
        case CacheOperation::EVICT: return "EVICT";
        default: return "UNKNOWN";
    }
}

template<typename T>
std::string CacheManager<T>::get_result_name(CacheResult result) const {
    switch (result) {
        case CacheResult::HIT: return "HIT";
        case CacheResult::MISS: return "MISS";
        case CacheResult::INSERTED: return "INSERTED";
        case CacheResult::UPDATED: return "UPDATED";
        case CacheResult::EVICTED: return "EVICTED";
        case CacheResult::EXPIRED: return "EXPIRED";
        case CacheResult::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

} // namespace cache
} // namespace turbo_snail