/**
 * @file cache_optimization_system.cpp
 * @brief Implementation of Cache Optimization System
 */

#include "cache_optimization_system.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace performance {

// CacheOptimizationSystem implementation
template<typename T>
CacheOptimizationSystem<T>::CacheOptimizationSystem(const CacheConfig& config)
    : config_(config)
    , memory_pool_(nullptr)
    , gpu_manager_(nullptr)
    , monitoring_enabled_(false) {

    // Initialize metrics
    metrics_.total_memory_usage = 0;
    metrics_.peak_memory_usage = 0;
    metrics_.hit_rate = 0.0;
    metrics_.miss_rate = 1.0;
}

template<typename T>
CacheOptimizationSystem<T>::~CacheOptimizationSystem() {
    shutdown_requested_ = true;

    // Stop background threads
    if (monitoring_enabled_) {
        monitoring_thread_.join();
    }
    if (optimization_thread_.joinable()) {
        optimization_thread_.join();
    }
    if (prefetch_thread_.joinable()) {
        prefetch_thread_.join();
    }

    // Clean up cache
    clear();
    LOG_INFO("CacheOptimizationSystem destroyed");
}

template<typename T>
bool CacheOptimizationSystem<T>::initialize(LargeMeshMemoryPool* memory_pool,
                                           gpu::GPUAccelerationManager* gpu_manager) {
    try {
        memory_pool_ = memory_pool;
        gpu_manager_ = gpu_manager;

        // Start background threads
        if (config_.enable_auto_optimization) {
            optimization_thread_ = std::thread(&CacheOptimizationSystem::optimization_worker_function, this);
        }

        if (config_.enable_prefetching) {
            prefetch_thread_ = std::thread(&CacheOptimizationSystem::prefetch_worker_function, this);
        }

        // Start monitoring
        monitoring_enabled_ = true;
        monitoring_thread_ = std::thread(&CacheOptimizationSystem::monitoring_worker_function, this);

        LOG_INFO("CacheOptimizationSystem initialized successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize CacheOptimizationSystem: {}", e.what());
        return false;
    }
}

template<typename T>
bool CacheOptimizationSystem<T>::insert(const std::string& key,
                                        std::shared_ptr<T> data,
                                        CacheType type,
                                        CacheTier preferred_tier) {
    try {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        // Check if key already exists
        if (cache_.find(key) != cache_.end()) {
            LOG_DEBUG("Cache entry {} already exists, updating", key);
            remove(key);
        }

        // Create cache entry
        auto entry = create_entry(key, data, type);

        // Determine optimal tier
        CacheTier optimal_tier = determine_optimal_tier(entry);
        if (preferred_tier != CacheTier::RAM) {
            optimal_tier = preferred_tier;
        }

        // Insert into cache
        cache_[key] = entry;
        type_index_[type].push_back(key);

        // Insert to appropriate tier
        if (!insert_to_tier(key, optimal_tier)) {
            // If tier insertion fails, try RAM as fallback
            insert_to_tier(key, CacheTier::RAM);
        }

        // Update LRU list
        lru_list_.push_front(key);
        lru_iterators_[key] = lru_list_.begin();

        // Compress if beneficial
        if (config_.enable_compression && entry->data_size_bytes > config_.compression_threshold_bytes) {
            compress_entry(entry);
        }

        LOG_DEBUG("Inserted cache entry {} ({} bytes, tier {})",
                  key, entry->data_size_bytes, static_cast<int>(optimal_tier));

        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to insert cache entry {}: {}", key, e.what());
        return false;
    }
}

template<typename T>
std::shared_ptr<T> CacheOptimizationSystem<T>::get(const std::string& key) {
    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        auto it = cache_.find(key);
        if (it == cache_.end()) {
            // Cache miss
            auto access_time = std::chrono::duration<double, std::nano>(
                std::chrono::high_resolution_clock::now() - start_time).count();
            update_metrics(key, false, access_time);
            return nullptr;
        }

        auto entry = it->second;

        // Update access information
        entry->access_count++;
        entry->last_access_time = std::chrono::steady_clock::now();
        entry->access_history.push_back(entry->last_access_time);

        // Update access pattern
        update_access_pattern(key, entry->last_access_time);

        // Update LRU list
        auto lru_it = lru_iterators_[key];
        lru_list_.erase(lru_it);
        lru_list_.push_front(key);
        lru_iterators_[key] = lru_list_.begin();

        // Decompress if necessary
        if (entry->is_compressed) {
            decompress_entry(entry);
        }

        // Move to faster tier if frequently accessed
        if (entry->access_count > 10 && config_.enable_adaptive_tiering) {
            CacheTier current_tier = entry->tier;
            CacheTier better_tier = get_better_tier(current_tier);
            if (better_tier != current_tier) {
                migrate_tier(key, better_tier);
            }
        }

        // Calculate access time
        auto access_time = std::chrono::duration<double, std::nano>(
            std::chrono::high_resolution_clock::now() - start_time).count();
        update_metrics(key, true, access_time);

        return entry->data;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to get cache entry {}: {}", key, e.what());
        return nullptr;
    }
}

template<typename T>
bool CacheOptimizationSystem<T>::contains(const std::string& key) const {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    return cache_.find(key) != cache_.end();
}

template<typename T>
bool CacheOptimizationSystem<T>::remove(const std::string& key) {
    try {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        auto it = cache_.find(key);
        if (it == cache_.end()) {
            return false;
        }

        auto entry = it->second;

        // Remove from type index
        auto& type_list = type_index_[entry->type];
        type_list.erase(std::remove(type_list.begin(), type_list.end(), key), type_list.end());

        // Remove from tier index
        auto& tier_list = tier_index_[entry->tier];
        tier_list.erase(std::remove(tier_list.begin(), tier_list.end(), key), tier_list.end());

        // Remove from LRU list
        auto lru_it = lru_iterators_[key];
        lru_list_.erase(lru_it);
        lru_iterators_.erase(key);

        // Remove from main cache
        cache_.erase(it);

        // Free GPU memory if used
        if (entry->is_gpu_resident && gpu_manager_) {
            gpu_manager_->free_gpu_memory(entry->data.get());
        }

        LOG_DEBUG("Removed cache entry {}", key);
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to remove cache entry {}: {}", key, e.what());
        return false;
    }
}

template<typename T>
void CacheOptimizationSystem<T>::clear() {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    // Free GPU memory
    if (gpu_manager_) {
        for (const auto& pair : cache_) {
            if (pair.second->is_gpu_resident) {
                gpu_manager_->free_gpu_memory(pair.second->data.get());
            }
        }
    }

    // Clear all data structures
    cache_.clear();
    type_index_.clear();
    tier_index_.clear();
    lru_list_.clear();
    lru_iterators_.clear();
    access_patterns_.clear();

    // Reset metrics
    metrics_ = CacheMetrics{};

    LOG_INFO("Cache cleared");
}

template<typename T>
bool CacheOptimizationSystem<T>::pin(const std::string& key, bool pinned) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return false;
    }

    it->second->pinned = pinned;
    LOG_DEBUG("Cache entry {} {}", key, pinned ? "pinned" : "unpinned");
    return true;
}

template<typename T>
void CacheOptimizationSystem<T>::prefetch(const std::vector<std::string>& predicted_keys,
                                          double confidence) {
    if (!config_.enable_prefetching || confidence < config_.prefetch_threshold) {
        return;
    }

    std::lock_guard<std::mutex> lock(cache_mutex_);

    for (const auto& key : predicted_keys) {
        if (cache_.find(key) == cache_.end()) {
            // Log prefetch request (actual prefetching done by worker thread)
            LOG_DEBUG("Prefetch requested for {} (confidence: {:.2f})", key, confidence);
            metrics_.prefetch_attempts++;
        }
    }
}

template<typename T>
void CacheOptimizationSystem<T>::update_access_pattern(const std::string& key,
                                                      const std::chrono::steady_clock::time_point& access_time) {
    if (!config_.enable_pattern_detection) {
        return;
    }

    auto& pattern = access_patterns_[key];
    pattern.push_back(access_time);

    // Keep only recent history
    if (pattern.size() > config_.pattern_history_size) {
        pattern.erase(pattern.begin());
    }

    // Detect pattern if we have enough history
    if (pattern.size() >= 10) {
        CacheEntry<T>* entry = nullptr;
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            entry = it->second.get();
            entry->detected_pattern = detect_access_pattern(key);
        }
    }
}

template<typename T>
void CacheOptimizationSystem<T>::optimize_cache() {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    // Update cache metrics
    metrics_.total_entries = cache_.size();
    metrics_.hit_rate = metrics_.total_hits > 0 ?
        static_cast<double>(metrics_.total_hits) / (metrics_.total_hits + metrics_.total_misses) : 0.0;
    metrics_.miss_rate = 1.0 - metrics_.hit_rate;

    // Analyze access patterns
    if (config_.enable_pattern_detection) {
        std::unordered_map<AccessPattern, size_t> pattern_counts;
        for (const auto& pair : cache_) {
            pattern_counts[pair.second->detected_pattern]++;
        }

        // Update most common pattern
        auto most_common = std::max_element(pattern_counts.begin(), pattern_counts.end(),
            [](const auto& a, const auto& b) { return a.second < b.second; });

        if (most_common != pattern_counts.end()) {
            metrics_.most_common_pattern = most_common->first;
            metrics_.pattern_counts = pattern_counts;
        }
    }

    // Optimize tier memory distribution
    balance_tier_memory();

    // Evict if under memory pressure
    if (metrics_.total_memory_usage > metrics_.peak_memory_usage * config_.memory_pressure_threshold) {
        handle_memory_pressure_internal();
    }

    LOG_DEBUG("Cache optimization completed (hit rate: {:.2f}%)", metrics_.hit_rate * 100);
}

template<typename T>
bool CacheOptimizationSystem<T>::handle_memory_pressure(size_t required_memory_bytes) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    size_t current_usage = metrics_.total_memory_usage;
    if (current_usage + required_memory_bytes <= metrics_.peak_memory_usage) {
        return true;  // No pressure
    }

    size_t need_to_free = (current_usage + required_memory_bytes) - metrics_.peak_memory_usage;

    // Try eviction strategies
    switch (config_.eviction_strategy) {
        case EvictionStrategy::LRU:
            evict_lru(need_to_free / 1024 / 1024);  // Convert to MB
            break;
        case EvictionStrategy::ADAPTIVE:
            evict_adaptive(need_to_free / 1024 / 1024);
            break;
        default:
            evict_lru(need_to_free / 1024 / 1024);
            break;
    }

    return metrics_.total_memory_usage + required_memory_bytes <= metrics_.peak_memory_usage;
}

template<typename T>
bool CacheOptimizationSystem<T>::migrate_tier(const std::string& key, CacheTier target_tier) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return false;
    }

    auto entry = it->second;
    CacheTier current_tier = entry->tier;

    if (current_tier == target_tier) {
        return true;  // Already in target tier
    }

    // Remove from current tier
    auto& current_tier_list = tier_index_[current_tier];
    current_tier_list.erase(std::remove(current_tier_list.begin(), current_tier_list.end(), key),
                           current_tier_list.end());

    // Add to target tier
    tier_index_[target_tier].push_back(key);
    entry->tier = target_tier;

    // Handle GPU migration
    if (target_tier == CacheTier::GPU_MEMORY && gpu_manager_) {
        // Upload to GPU
        size_t buffer_size = entry->data_size_bytes;
        void* gpu_ptr = gpu_manager_->allocate_gpu_memory(buffer_size);
        if (gpu_ptr) {
            gpu_manager_->copy_to_gpu(gpu_ptr, entry->data.get(), buffer_size);
            entry->is_gpu_resident = true;
        }
    } else if (current_tier == CacheTier::GPU_MEMORY && entry->is_gpu_resident) {
        // Remove from GPU
        gpu_manager_->free_gpu_memory(entry->data.get());
        entry->is_gpu_resident = false;
    }

    metrics_.tier_migrations++;
    LOG_DEBUG("Migrated {} from tier {} to {}", key,
              static_cast<int>(current_tier), static_cast<int>(target_tier));

    return true;
}

template<typename T>
std::vector<std::string> CacheOptimizationSystem<T>::get_keys_by_type(CacheType type) const {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = type_index_.find(type);
    if (it == type_index_.end()) {
        return {};
    }

    return std::vector<std::string>(it->second.begin(), it->second.end());
}

template<typename T>
double CacheOptimizationSystem<T>::get_hit_rate_by_type(CacheType type) const {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    size_t type_hits = 0;
    size_t type_misses = 0;

    auto it = type_index_.find(type);
    if (it == type_index_.end()) {
        return 0.0;
    }

    for (const auto& key : it->second) {
        auto cache_it = cache_.find(key);
        if (cache_it != cache_.end()) {
            type_hits += cache_it->second->access_count;
            // This is simplified - in reality we'd track misses per type too
        }
    }

    size_t total_accesses = type_hits + type_misses;
    return total_accesses > 0 ? static_cast<double>(type_hits) / total_accesses : 0.0;
}

template<typename T>
void CacheOptimizationSystem<T>::set_configuration(const CacheConfig& config) {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    config_ = config;
    LOG_INFO("Cache configuration updated");
}

template<typename T>
std::string CacheOptimizationSystem<T>::get_statistics_string() const {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    std::ostringstream oss;
    oss << "=== Cache Optimization System Statistics ===\n";
    oss << "Total Entries: " << metrics_.total_entries << "\n";
    oss << "Hit Rate: " << std::fixed << std::setprecision(2) << (metrics_.hit_rate * 100) << "%\n";
    oss << "Miss Rate: " << std::fixed << std::setprecision(2) << (metrics_.miss_rate * 100) << "%\n";
    oss << "Total Memory Usage: " << (metrics_.total_memory_usage / 1024 / 1024) << " MB\n";
    oss << "Peak Memory Usage: " << (metrics_.peak_memory_usage / 1024 / 1024) << " MB\n";
    oss << "Average Access Time: " << std::fixed << std::setprecision(2) << metrics_.average_access_time_ns << " ns\n";
    oss << "Compressed Entries: " << metrics_.compressed_entries << "\n";
    oss << "Prefetch Accuracy: " << std::fixed << std::setprecision(2) << (metrics_.prefetch_accuracy * 100) << "%\n";
    oss << "Tier Migrations: " << metrics_.tier_migrations << "\n";
    oss << "Strategy Changes: " << metrics_.strategy_changes << "\n";

    return oss.str();
}

template<typename T>
bool CacheOptimizationSystem<T>::validate_cache() const {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    // Check consistency between cache and indices
    for (const auto& pair : cache_) {
        const auto& key = pair.first;
        const auto& entry = pair.second;

        // Check type index
        auto type_it = type_index_.find(entry->type);
        if (type_it == type_index_.end() ||
            std::find(type_it->second.begin(), type_it->second.end(), key) == type_it->second.end()) {
            LOG_ERROR("Cache validation failed: entry {} not found in type index", key);
            return false;
        }

        // Check tier index
        auto tier_it = tier_index_.find(entry->tier);
        if (tier_it == tier_index_.end() ||
            std::find(tier_it->second.begin(), tier_it->second.end(), key) == tier_it->second.end()) {
            LOG_ERROR("Cache validation failed: entry {} not found in tier index", key);
            return false;
        }

        // Check LRU iterator
        auto lru_it = lru_iterators_.find(key);
        if (lru_it == lru_iterators_.end() || *lru_it->second != key) {
            LOG_ERROR("Cache validation failed: entry {} has invalid LRU iterator", key);
            return false;
        }
    }

    LOG_INFO("Cache validation passed");
    return true;
}

// Private helper methods
template<typename T>
bool CacheOptimizationSystem<T>::insert_to_tier(const std::string& key, CacheTier tier) {
    auto entry = cache_[key];
    size_t entry_size = calculate_entry_size(entry);

    // Check tier capacity
    auto tier_it = config_.tier_limits.find(tier);
    if (tier_it != config_.tier_limits.end()) {
        size_t tier_limit = tier_it->second * 1024 * 1024;  // Convert MB to bytes
        size_t current_usage = 0;

        for (const auto& tier_key : tier_index_[tier]) {
            if (auto tier_entry = cache_[tier_key]) {
                current_usage += calculate_entry_size(tier_entry);
            }
        }

        if (current_usage + entry_size > tier_limit) {
            evict_from_tier(tier, entry_size);
        }
    }

    // Add to tier
    tier_index_[tier].push_back(key);
    entry->tier = tier;

    // Update total memory usage
    metrics_.total_memory_usage += entry_size;
    metrics_.peak_memory_usage = std::max(metrics_.peak_memory_usage, metrics_.total_memory_usage);

    return true;
}

template<typename T>
void CacheOptimizationSystem<T>::evict_from_tier(CacheTier tier, size_t required_space) {
    auto& tier_list = tier_index_[tier];
    std::vector<std::pair<double, std::string>> eviction_candidates;

    // Calculate eviction scores
    for (const auto& key : tier_list) {
        auto entry = cache_[key];
        if (!entry->pinned) {  // Don't evict pinned entries
            double score = calculate_eviction_score(entry);
            eviction_candidates.emplace_back(score, key);
        }
    }

    // Sort by eviction score (ascending = best candidates for eviction)
    std::sort(eviction_candidates.begin(), eviction_candidates.end());

    // Evict until we have enough space
    size_t freed_space = 0;
    for (const auto& candidate : eviction_candidates) {
        if (freed_space >= required_space) {
            break;
        }

        const auto& key = candidate.second;
        auto entry = cache_[key];
        freed_space += calculate_entry_size(entry);

        remove(key);
    }
}

template<typename T>
std::shared_ptr<CacheEntry<T>> CacheOptimizationSystem<T>::create_entry(
    const std::string& key, std::shared_ptr<T> data, CacheType type) {

    auto entry = std::make_shared<CacheEntry<T>>();
    entry->key = key;
    entry->data = data;
    entry->type = type;
    entry->creation_time = std::chrono::steady_clock::now();
    entry->last_access_time = entry->creation_time;
    entry->last_modified_time = entry->creation_time;

    // Calculate data size (simplified)
    entry->data_size_bytes = sizeof(T);  // This is approximate
    if (type == CacheType::GEOMETRY_DATA) {
        // For geometry, estimate based on typical mesh sizes
        entry->data_size_bytes = 1024 * 1024;  // 1MB default for geometry
    }

    // Calculate initial quality score
    entry->quality_score = 1.0;
    entry->computation_cost = 100.0;  // Default cost

    return entry;
}

template<typename T>
void CacheOptimizationSystem<T>::update_metrics(const std::string& key, bool hit, double access_time_ns) {
    if (hit) {
        metrics_.total_hits++;
    } else {
        metrics_.total_misses++;
    }

    // Update access time metrics
    metrics_.average_access_time_ns = (metrics_.average_access_time_ns * (metrics_.total_hits + metrics_.total_misses - 1) + access_time_ns) / (metrics_.total_hits + metrics_.total_misses);
    metrics_.min_access_time_ns = std::min(metrics_.min_access_time_ns, access_time_ns);
    metrics_.max_access_time_ns = std::max(metrics_.max_access_time_ns, access_time_ns);

    // Update hit rate
    size_t total_accesses = metrics_.total_hits + metrics_.total_misses;
    metrics_.hit_rate = static_cast<double>(metrics_.total_hits) / total_accesses;
    metrics_.miss_rate = 1.0 - metrics_.hit_rate;
}

template<typename T>
AccessPattern CacheOptimizationSystem<T>::detect_access_pattern(const std::string& key) const {
    auto it = access_patterns_.find(key);
    if (it == access_patterns_.end() || it->second.size() < 5) {
        return AccessPattern::UNKNOWN;
    }

    const auto& access_times = it->second;
    if (access_times.size() < 2) {
        return AccessPattern::UNKNOWN;
    }

    // Calculate intervals between accesses
    std::vector<double> intervals;
    for (size_t i = 1; i < access_times.size(); ++i) {
        auto interval = std::chrono::duration<double>(access_times[i] - access_times[i-1]).count();
        intervals.push_back(interval);
    }

    // Analyze interval patterns
    double mean_interval = std::accumulate(intervals.begin(), intervals.end(), 0.0) / intervals.size();
    double variance = 0.0;
    for (double interval : intervals) {
        variance += (interval - mean_interval) * (interval - mean_interval);
    }
    variance /= intervals.size();
    double std_dev = std::sqrt(variance);

    // Classify pattern based on variance
    double cv = std_dev / mean_interval;  // Coefficient of variation

    if (cv < 0.1) {
        return AccessPattern::PERIODIC;
    } else if (cv < 0.5) {
        return AccessPattern::LOCALITY_TEMPORAL;
    } else if (intervals.size() > 10 && mean_interval < 1.0) {
        return AccessPattern::BURST;
    } else {
        return AccessPattern::RANDOM;
    }
}

template<typename T>
void CacheOptimizationSystem<T>::evict_lru(size_t count) {
    std::vector<std::string> to_evict;

    // Collect LRU candidates (excluding pinned entries)
    for (auto it = lru_list_.rbegin(); it != lru_list_.rend() && to_evict.size() < count; ++it) {
        const auto& key = *it;
        auto cache_it = cache_.find(key);
        if (cache_it != cache_.end() && !cache_it->second->pinned) {
            to_evict.push_back(key);
        }
    }

    // Evict selected entries
    for (const auto& key : to_evict) {
        remove(key);
    }
}

template<typename T>
void CacheOptimizationSystem<T>::evict_adaptive(size_t count) {
    // Use LRU as base strategy, but could be enhanced with other criteria
    evict_lru(count);
}

template<typename T>
double CacheOptimizationSystem<T>::calculate_eviction_score(const std::shared_ptr<CacheEntry<T>>& entry) const {
    double score = 0.0;

    // Factor in access frequency (lower frequency = higher eviction score)
    score -= std::log1p(entry->access_count) * 10.0;

    // Factor in recency (older = higher eviction score)
    auto age = std::chrono::steady_clock::now() - entry->last_access_time;
    double age_hours = std::chrono::duration<double>(age).count() / 3600.0;
    score += age_hours * 5.0;

    // Factor in size (larger = higher eviction score)
    score += entry->data_size_bytes / (1024.0 * 1024.0);  // Score per MB

    // Factor in recomputation cost (higher cost = lower eviction score)
    score -= entry->computation_cost * 0.1;

    // Factor in quality (lower quality = higher eviction score)
    score -= entry->quality_score * 20.0;

    return score;
}

template<typename T>
size_t CacheOptimizationSystem<T>::calculate_entry_size(const std::shared_ptr<CacheEntry<T>>& entry) const {
    size_t size = entry->data_size_bytes;

    // Add overhead for metadata
    size += entry->key.size() * sizeof(char);
    size += entry->access_history.size() * sizeof(std::chrono::steady_clock::time_point);
    size += entry->dependencies.size() * sizeof(std::string) * 2;

    // Account for compression
    if (entry->is_compressed) {
        size = static_cast<size_t>(size * entry->compression_ratio);
    }

    return size;
}

template<typename T>
void CacheOptimizationSystem<T>::balance_tier_memory() {
    // Simplified tier balancing - could be much more sophisticated
    for (const auto& tier_pair : config_.tier_limits) {
        CacheTier tier = tier_pair.first;
        size_t limit = tier_pair.second * 1024 * 1024;  // Convert to bytes

        size_t current_usage = 0;
        for (const auto& key : tier_index_[tier]) {
            auto entry = cache_[key];
            current_usage += calculate_entry_size(entry);
        }

        if (current_usage > limit * 0.9) {  // 90% threshold
            evict_from_tier(tier, current_usage - limit * 0.8);
        }
    }
}

template<typename T>
void CacheOptimizationSystem<T>::handle_memory_pressure_internal() {
    // Handle system-wide memory pressure
    size_t total_limit = 0;
    for (const auto& tier_pair : config_.tier_limits) {
        total_limit += tier_pair.second * 1024 * 1024;
    }

    if (metrics_.total_memory_usage > total_limit * config_.memory_pressure_threshold) {
        size_t need_to_free = metrics_.total_memory_usage - total_limit * 0.8;
        evict_adaptive(need_to_free / 1024 / 1024);
    }
}

template<typename T>
CacheTier CacheOptimizationSystem<T>::determine_optimal_tier(const std::shared_ptr<CacheEntry<T>>& entry) const {
    // Simple heuristic - could be much more sophisticated
    if (entry->type == CacheType::GEOMETRY_DATA && config_.enable_gpu_aware_placement) {
        return CacheTier::GPU_MEMORY;
    } else if (entry->type == CacheType::COMPUTE_RESULT) {
        return CacheTier::L3_CPU;  // Fast access for computation results
    } else {
        return CacheTier::RAM;  // Default
    }
}

template<typename T>
CacheTier CacheOptimizationSystem<T>::get_better_tier(CacheTier current_tier) const {
    switch (current_tier) {
        case CacheTier::SSD_CACHE:
            return CacheTier::COMPRESSED_RAM;
        case CacheTier::COMPRESSED_RAM:
            return CacheTier::RAM;
        case CacheTier::RAM:
            return CacheTier::L3_CPU;
        case CacheTier::L3_CPU:
            return CacheTier::L2_CPU;
        case CacheTier::L2_CPU:
            return CacheTier::L1_CPU;
        default:
            return current_tier;
    }
}

template<typename T>
void CacheOptimizationSystem<T>::log_cache_operation(const std::string& operation,
                                                     const std::string& key,
                                                     bool success) {
    LOG_DEBUG("Cache {} {} {}", operation, key, success ? "SUCCESS" : "FAILED");
}

template<typename T>
void CacheOptimizationSystem<T>::optimization_worker_function() {
    while (!shutdown_requested_) {
        try {
            optimize_cache();
            std::this_thread::sleep_for(std::chrono::seconds(config_.optimization_interval_seconds));
        } catch (const std::exception& e) {
            LOG_ERROR("Cache optimization worker error: {}", e.what());
        }
    }
}

template<typename T>
void CacheOptimizationSystem<T>::prefetch_worker_function() {
    while (!shutdown_requested_) {
        try {
            // Simple prefetching based on recent access patterns
            // In a real implementation, this would be much more sophisticated
            std::this_thread::sleep_for(std::chrono::seconds(1));
        } catch (const std::exception& e) {
            LOG_ERROR("Cache prefetch worker error: {}", e.what());
        }
    }
}

template<typename T>
void CacheOptimizationSystem<T>::monitoring_worker_function() {
    while (monitoring_enabled_) {
        try {
            // Update monitoring metrics
            // This would typically include performance counters, memory usage, etc.
            std::this_thread::sleep_for(std::chrono::seconds(5));
        } catch (const std::exception& e) {
            LOG_ERROR("Cache monitoring worker error: {}", e.what());
        }
    }
}

template<typename T>
bool CacheOptimizationSystem<T>::compress_entry(std::shared_ptr<CacheEntry<T>>& entry) {
    // Simplified compression - in reality would use actual compression algorithms
    entry->is_compressed = true;
    entry->compression_ratio = 0.6;  // 40% compression
    metrics_.compressed_entries++;
    return true;
}

template<typename T>
bool CacheOptimizationSystem<T>::decompress_entry(std::shared_ptr<CacheEntry<T>>& entry) {
    // Simplified decompression
    entry->is_compressed = false;
    return true;
}

template<typename T>
void CacheOptimizationSystem<T>::optimize_entry_placement(std::shared_ptr<CacheEntry<T>>& entry) {
    if (config_.enable_adaptive_tiering) {
        CacheTier optimal_tier = determine_optimal_tier(entry);
        if (optimal_tier != entry->tier) {
            migrate_tier(entry->key, optimal_tier);
        }
    }
}

// GeometryCacheSystem implementation
GeometryCacheSystem& GeometryCacheSystem::get_instance() {
    static GeometryCacheSystem instance;
    return instance;
}

GeometryCacheSystem::GeometryCacheSystem() : initialized_(false) {
}

GeometryCacheSystem::~GeometryCacheSystem() {
    mesh_cache_.reset();
    spatial_cache_.reset();
}

bool GeometryCacheSystem::initialize(const CacheConfig& config) {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (initialized_) {
        return true;
    }

    try {
        mesh_cache_ = std::make_unique<CacheOptimizationSystem<geometry::Mesh>>(config);
        spatial_cache_ = std::make_unique<CacheOptimizationSystem<void>>(config);

        initialized_ = mesh_cache_->initialize() && spatial_cache_->initialize();

        if (initialized_) {
            LOG_INFO("GeometryCacheSystem initialized successfully");
        }

        return initialized_;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize GeometryCacheSystem: {}", e.what());
        return false;
    }
}

bool GeometryCacheSystem::cache_mesh(const std::string& mesh_id, std::shared_ptr<geometry::Mesh> mesh) {
    if (!initialized_) {
        return false;
    }

    return mesh_cache_->insert(mesh_id, mesh, CacheType::GEOMETRY_DATA);
}

std::shared_ptr<geometry::Mesh> GeometryCacheSystem::get_mesh(const std::string& mesh_id) {
    if (!initialized_) {
        return nullptr;
    }

    return mesh_cache_->get(mesh_id);
}

bool GeometryCacheSystem::cache_spatial_index(const std::string& index_id, std::shared_ptr<void> index) {
    if (!initialized_) {
        return false;
    }

    return spatial_cache_->insert(index_id, index, CacheType::SPATIAL_INDEX);
}

std::string GeometryCacheSystem::get_statistics() const {
    if (!initialized_) {
        return "GeometryCacheSystem not initialized";
    }

    std::ostringstream oss;
    oss << "=== Geometry Cache System Statistics ===\n";
    oss << "Mesh Cache:\n" << mesh_cache_->get_statistics_string() << "\n";
    oss << "Spatial Cache:\n" << spatial_cache_->get_statistics_string();
    return oss.str();
}

// ComputationCacheSystem implementation
ComputationCacheSystem& ComputationCacheSystem::get_instance() {
    static ComputationCacheSystem instance;
    return instance;
}

ComputationCacheSystem::ComputationCacheSystem() : initialized_(false) {
}

ComputationCacheSystem::~ComputationCacheSystem() {
    computation_cache_.reset();
}

bool ComputationCacheSystem::initialize(const CacheConfig& config) {
    std::lock_guard<std::mutex> lock(init_mutex_);

    if (initialized_) {
        return true;
    }

    try {
        computation_cache_ = std::make_unique<CacheOptimizationSystem<void>>(config);
        initialized_ = computation_cache_->initialize();

        if (initialized_) {
            LOG_INFO("ComputationCacheSystem initialized successfully");
        }

        return initialized_;

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize ComputationCacheSystem: {}", e.what());
        return false;
    }
}

bool ComputationCacheSystem::cache_slicing_result(const std::string& computation_hash,
                                                std::shared_ptr<void> result,
                                                double computation_cost_ms) {
    if (!initialized_) {
        return false;
    }

    auto success = computation_cache_->insert(computation_hash, result, CacheType::COMPUTE_RESULT);
    if (success) {
        // Store computation cost for eviction decisions
        // This would require extending the cache entry system
    }

    return success;
}

std::shared_ptr<void> ComputationCacheSystem::get_slicing_result(const std::string& computation_hash) {
    if (!initialized_) {
        return nullptr;
    }

    return computation_cache_->get(computation_hash);
}

void ComputationCacheSystem::invalidate_dependencies(const std::vector<std::string>& input_dependencies) {
    if (!initialized_) {
        return;
    }

    // Invalidate all computation results that depend on the changed inputs
    for (const auto& input_hash : input_dependencies) {
        auto dependent_it = dependency_graph_.find(input_hash);
        if (dependent_it != dependency_graph_.end()) {
            for (const auto& dependent_hash : dependent_it->second) {
                computation_cache_->remove(dependent_hash);
            }
        }
    }
}

// Explicit template instantiations
template class CacheOptimizationSystem<geometry::Mesh>;
template class CacheOptimizationSystem<void>;

} // namespace performance
} // namespace turbo_snail