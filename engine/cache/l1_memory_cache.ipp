/**
 * @file l1_memory_cache.ipp
 * @brief Implementation of L1 memory cache
 */

namespace turbo_snail {
namespace cache {

// Constructor
template<typename T>
L1MemoryCache<T>::L1MemoryCache(size_t max_size_mb, size_t max_entries, EvictionPolicy policy)
    : max_size_bytes_(max_size_mb * 1024 * 1024),
      max_entries_(max_entries),
      eviction_policy_(policy),
      eviction_threshold_(0.9),
      concurrent_access_enabled_(true),
      arc_p_(0),
      arc_c_(max_entries) {

    // Initialize cache storage based on policy
    switch (eviction_policy_) {
        case EvictionPolicy::LRU:
            cache_storage_ = std::unordered_map<CacheKey, std::shared_ptr<LRUNode>>{};
            break;
        case EvictionPolicy::LFU:
            cache_storage_ = std::unordered_map<CacheKey, std::shared_ptr<LFUNode>>{};
            break;
        case EvictionPolicy::ARC:
            cache_storage_ = std::unordered_map<CacheKey, std::shared_ptr<ARCNode>>{};
            break;
        case EvictionPolicy::FIFO:
            cache_storage_ = std::unordered_map<CacheKey, std::shared_ptr<LRUNode>>{};
            break;
        case EvictionPolicy::PRIORITY:
            cache_storage_ = std::unordered_map<CacheKey, std::shared_ptr<PriorityNode>>{};
            break;
    }

    utils::Logger::instance().info("L1 Memory cache initialized: " +
                                   std::to_string(max_size_mb) + "MB, " +
                                   std::to_string(max_entries) + " entries, " +
                                   "policy: " + std::to_string(static_cast<int>(policy)));
}

// Destructor
template<typename T>
L1MemoryCache<T>::~L1MemoryCache() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);
    clear();
}

// Get operation
template<typename T>
typename L1MemoryCache<T>::EntryPtr L1MemoryCache<T>::get(const CacheKey& key) {
    if (!concurrent_access_enabled_) {
        std::unique_lock<std::shared_mutex> lock(cache_mutex_);
        return std::visit([&](auto& cache) -> EntryPtr {
            return this->get_from_policy(key, cache);
        }, cache_storage_);
    }

    std::shared_lock<std::shared_mutex> lock(cache_mutex_);
    return std::visit([&](auto& cache) -> EntryPtr {
        return this->get_from_policy(key, cache);
    }, cache_storage_);
}

// Put operation
template<typename T>
bool L1MemoryCache<T>::put(const CacheKey& key, EntryPtr entry) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    // Estimate entry size
    size_t entry_size = estimate_entry_size(entry);

    // Check if we need to evict
    if (current_size_bytes_.load() + entry_size > max_size_bytes_ * eviction_threshold_ ||
        std::visit([](const auto& cache) { return cache.size(); }, cache_storage_) >= max_entries_ * eviction_threshold_) {
        evict_if_needed();
    }

    // Add to cache
    bool success = std::visit([&](auto& cache) -> bool {
        return this->put_to_policy(key, entry, cache);
    }, cache_storage_);

    if (success) {
        update_memory_usage(static_cast<int64_t>(entry_size));
    }

    return success;
}

// Remove operation
template<typename T>
bool L1MemoryCache<T>::remove(const CacheKey& key) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    size_t entry_size = 0;
    bool success = std::visit([&](auto& cache) -> bool {
        auto it = cache.find(key);
        if (it != cache.end()) {
            entry_size = estimate_entry_size(it->second->entry);
            cache.erase(it);
            return true;
        }
        return false;
    }, cache_storage_);

    if (success) {
        update_memory_usage(-static_cast<int64_t>(entry_size));
    }

    return success;
}

// Clear cache
template<typename T>
void L1MemoryCache<T>::clear() {
    std::visit([](auto& cache) {
        cache.clear();
    }, cache_storage_);

    lru_list_.clear();

    // Clear ARC data structures
    arc_t1_.clear();
    arc_t2_.clear();
    arc_t1_map_.clear();
    arc_t2_map_.clear();

    current_size_bytes_.store(0);
}

// Contains check
template<typename T>
bool L1MemoryCache<T>::contains(const CacheKey& key) const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);
    return std::visit([&](const auto& cache) -> bool {
        return cache.find(key) != cache.end();
    }, cache_storage_);
}

// Size operations
template<typename T>
size_t L1MemoryCache<T>::size() const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);
    return std::visit([](const auto& cache) -> size_t {
        return cache.size();
    }, cache_storage_);
}

template<typename T>
size_t L1MemoryCache<T>::size_bytes() const {
    return current_size_bytes_.load();
}

template<typename T>
size_t L1MemoryCache<T>::max_size_bytes() const {
    return max_size_bytes_;
}

template<typename T>
size_t L1MemoryCache<T>::max_entries() const {
    return max_entries_;
}

// Resize cache
template<typename T>
void L1MemoryCache<T>::resize(size_t new_max_size_mb, size_t new_max_entries) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    max_size_bytes_ = new_max_size_mb * 1024 * 1024;
    max_entries_ = new_max_entries;
    arc_c_ = new_max_entries;

    // Force eviction if needed
    if (current_size_bytes_.load() > max_size_bytes_ * eviction_threshold_ ||
        std::visit([](const auto& cache) { return cache.size(); }, cache_storage_) > max_entries_ * eviction_threshold_) {
        evict_if_needed();
    }
}

// Eviction policy management
template<typename T>
void L1MemoryCache<T>::set_eviction_policy(EvictionPolicy policy) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    if (eviction_policy_ == policy) return;

    // Create new cache storage and migrate data
    auto new_cache_storage = [&]() -> decltype(cache_storage_) {
        switch (policy) {
            case EvictionPolicy::LRU:
            case EvictionPolicy::FIFO:
                return std::unordered_map<CacheKey, std::shared_ptr<LRUNode>>{};
            case EvictionPolicy::LFU:
                return std::unordered_map<CacheKey, std::shared_ptr<LFUNode>>{};
            case EvictionPolicy::ARC:
                return std::unordered_map<CacheKey, std::shared_ptr<ARCNode>>{};
            case EvictionPolicy::PRIORITY:
                return std::unordered_map<CacheKey, std::shared_ptr<PriorityNode>>{};
        }
        return std::unordered_map<CacheKey, std::shared_ptr<LRUNode>>{};
    }();

    // Migrate existing entries (simplified - just copy basic data)
    std::visit([&](auto& old_cache) {
        std::visit([&](auto& new_cache) {
            for (auto& [key, old_entry] : old_cache) {
                // Create new entry with basic data
                // Note: This is simplified - full migration would preserve more metadata
                auto new_entry = std::make_shared<typename std::decay_t<decltype(new_cache)>::value_type::mapped_type::element_type>(
                    key, old_entry->entry
                );
                new_cache[key] = new_entry;
            }
        }, new_cache_storage);
    }, cache_storage_);

    // Update policy and storage
    eviction_policy_ = policy;
    cache_storage_ = std::move(new_cache_storage);

    utils::Logger::instance().info("L1 cache eviction policy changed to: " +
                                   std::to_string(static_cast<int>(policy)));
}

template<typename T>
EvictionPolicy L1MemoryCache<T>::get_eviction_policy() const {
    return eviction_policy_;
}

template<typename T>
void L1MemoryCache<T>::set_eviction_threshold(double threshold) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);
    eviction_threshold_ = std::clamp(threshold, 0.1, 0.99);
}

// Get eviction candidates
template<typename T>
std::vector<typename L1MemoryCache<T>::CacheKey> L1MemoryCache<T>::get_eviction_candidates(size_t count) const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);
    std::vector<CacheKey> candidates;

    // Return keys based on current policy
    switch (eviction_policy_) {
        case EvictionPolicy::LRU:
        case EvictionPolicy::FIFO: {
            size_t i = 0;
            for (auto it = lru_list_.rbegin(); it != lru_list_.rend() && i < count; ++it, ++i) {
                candidates.push_back(*it);
            }
            break;
        }
        case EvictionPolicy::ARC: {
            // Evict from T1 (LRU list) first
            size_t i = 0;
            for (auto it = arc_t1_.rbegin(); it != arc_t1_.rend() && i < count; ++it, ++i) {
                candidates.push_back(*it);
            }
            break;
        }
        default:
            // For LFU and Priority, we'd need custom logic
            break;
    }

    return candidates;
}

// Force eviction
template<typename T>
void L1MemoryCache<T>::force_eviction(size_t target_bytes_to_free) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    size_t bytes_freed = 0;
    size_t target = target_bytes_to_free > 0 ? target_bytes_to_free :
                     static_cast<size_t>(max_size_bytes_ * 0.1); // Default: free 10%

    while (bytes_freed < target && std::visit([](const auto& cache) { return !cache.empty(); }, cache_storage_)) {
        switch (eviction_policy_) {
            case EvictionPolicy::LRU:
            case EvictionPolicy::FIFO:
                evict_lru();
                break;
            case EvictionPolicy::LFU:
                evict_lfu();
                break;
            case EvictionPolicy::ARC:
                evict_arc();
                break;
            case EvictionPolicy::PRIORITY:
                evict_priority();
                break;
        }

        // Estimate bytes freed (simplified)
        bytes_freed += 1024; // Approximate average entry size
    }
}

// Priority management
template<typename T>
void L1MemoryCache<T>::set_priority(const CacheKey& key, int priority) {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);

    std::visit([&](auto& cache) {
        auto it = cache.find(key);
        if (it != cache.end()) {
            it->second->priority = priority;
        }
    }, cache_storage_);
}

template<typename T>
int L1MemoryCache<T>::get_priority(const CacheKey& key) const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);

    return std::visit([&](const auto& cache) -> int {
        auto it = cache.find(key);
        if (it != cache.end()) {
            return it->second->priority;
        }
        return 0;
    }, cache_storage_);
}

// Memory pressure handling
template<typename T>
void L1MemoryCache<T>::set_memory_pressure_callback(std::function<void(double)> callback) {
    memory_pressure_callback_ = callback;
}

template<typename T>
void L1MemoryCache<T>::handle_memory_pressure(double pressure_level) {
    if (pressure_level > 0.8) { // High pressure
        force_eviction(max_size_bytes_ * 0.3); // Free 30%
    } else if (pressure_level > 0.6) { // Medium pressure
        force_eviction(max_size_bytes_ * 0.15); // Free 15%
    }

    if (memory_pressure_callback_) {
        memory_pressure_callback_(pressure_level);
    }
}

// Statistics
template<typename T>
double L1MemoryCache<T>::get_hit_rate() const {
    size_t hits = hit_count_.load();
    size_t misses = miss_count_.load();
    size_t total = hits + misses;

    return total > 0 ? static_cast<double>(hits) / total : 0.0;
}

template<typename T>
void L1MemoryCache<T>::reset_statistics() {
    hit_count_.store(0);
    miss_count_.store(0);
    eviction_count_.store(0);
}

// Diagnostics
template<typename T>
std::vector<typename L1MemoryCache<T>::CacheKey> L1MemoryCache<T>::get_all_keys() const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);
    std::vector<CacheKey> keys;

    std::visit([&](const auto& cache) {
        keys.reserve(cache.size());
        for (const auto& [key, _] : cache) {
            keys.push_back(key);
        }
    }, cache_storage_);

    return keys;
}

template<typename T>
std::unordered_map<typename L1MemoryCache<T>::CacheKey, size_t> L1MemoryCache<T>::get_entry_sizes() const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);
    std::unordered_map<CacheKey, size_t> sizes;

    std::visit([&](const auto& cache) {
        for (const auto& [key, entry] : cache) {
            sizes[key] = estimate_entry_size(entry->entry);
        }
    }, cache_storage_);

    return sizes;
}

template<typename T>
std::string L1MemoryCache<T>::get_cache_info() const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);

    std::ostringstream oss;
    oss << "L1 Memory Cache Info:\n";
    oss << "  Policy: " << static_cast<int>(eviction_policy_) << "\n";
    oss << "  Size: " << size() << "/" << max_entries_ << " entries\n";
    oss << "  Memory: " << (size_bytes() / (1024.0 * 1024.0)) << "/"
        << (max_size_bytes_ / (1024.0 * 1024.0)) << " MB\n";
    oss << "  Hit rate: " << (get_hit_rate() * 100.0) << "%\n";
    oss << "  Evictions: " << eviction_count_.load() << "\n";

    return oss.str();
}

template<typename T>
bool L1MemoryCache<T>::validate_integrity() const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);

    // Basic integrity checks
    size_t expected_size = std::visit([](const auto& cache) { return cache.size(); }, cache_storage_);

    if (expected_size > max_entries_) {
        return false;
    }

    if (current_size_bytes_.load() > max_size_bytes_) {
        return false;
    }

    return true;
}

// Concurrent access
template<typename T>
void L1MemoryCache<T>::enable_concurrent_access(bool enable) {
    concurrent_access_enabled_ = enable;
}

template<typename T>
bool L1MemoryCache<T>::is_concurrent_access_enabled() const {
    return concurrent_access_enabled_;
}

// Content-based operations
template<typename T>
std::vector<typename L1MemoryCache<T>::CacheKey> L1MemoryCache<T>::find_by_content_type(CacheContentType type) const {
    std::shared_lock<std::shared_mutex> lock(cache_mutex_);
    std::vector<CacheKey> keys;

    std::visit([&](const auto& cache) {
        for (const auto& [key, entry] : cache) {
            if (entry->entry->metadata.content_type == static_cast<int>(type)) {
                keys.push_back(key);
            }
        }
    }, cache_storage_);

    return keys;
}

// Memory optimization
template<typename T>
void L1MemoryCache<T>::defragment() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);
    // Memory defragmentation would require custom allocators
    // For now, this is a placeholder for future implementation
}

template<typename T>
void L1MemoryCache<T>::compact() {
    std::unique_lock<std::shared_mutex> lock(cache_mutex_);
    // Remove expired entries and optimize memory layout
    auto now = Clock::now();

    std::visit([&](auto& cache) {
        auto it = cache.begin();
        while (it != cache.end()) {
            if (it->second->entry->metadata.expires_at < now) {
                size_t entry_size = estimate_entry_size(it->second->entry);
                update_memory_usage(-static_cast<int64_t>(entry_size));
                it = cache.erase(it);
            } else {
                ++it;
            }
        }
    }, cache_storage_);
}

// Private helper methods
template<typename T>
template<typename NodeType>
typename L1MemoryCache<T>::EntryPtr L1MemoryCache<T>::get_from_policy(const CacheKey& key,
                                                                      std::unordered_map<CacheKey, std::shared_ptr<NodeType>>& cache) {
    auto it = cache.find(key);
    if (it != cache.end()) {
        // Update access statistics
        it->second->last_access = Clock::now();
        if constexpr (std::is_same_v<NodeType, LFUNode>) {
            it->second->frequency++;
        }

        hit_count_++;
        it->second->entry->metadata.access_count++;
        it->second->entry->metadata.last_accessed = Clock::now();

        return it->second->entry;
    }

    miss_count_++;
    return nullptr;
}

template<typename T>
template<typename NodeType>
bool L1MemoryCache<T>::put_to_policy(const CacheKey& key, EntryPtr entry,
                                      std::unordered_map<CacheKey, std::shared_ptr<NodeType>>& cache) {
    auto node = std::make_shared<NodeType>(key, entry);

    if constexpr (std::is_same_v<NodeType, PriorityNode>) {
        node->priority = entry->metadata.priority;
    }

    // Handle policy-specific insertion
    if constexpr (std::is_same_v<NodeType, LRUNode>) {
        // Update LRU list
        auto it = std::find(lru_list_.begin(), lru_list_.end(), key);
        if (it != lru_list_.end()) {
            lru_list_.erase(it);
        }
        lru_list_.push_front(key);
    } else if constexpr (std::is_same_v<NodeType, ARCNode>) {
        // Handle ARC insertion
        arc_on_hit(key);
    }

    cache[key] = node;
    return true;
}

template<typename T>
template<typename NodeType>
bool L1MemoryCache<T>::remove_from_policy(const CacheKey& key,
                                           std::unordered_map<CacheKey, std::shared_ptr<NodeType>>& cache) {
    auto it = cache.find(key);
    if (it != cache.end()) {
        // Handle policy-specific removal
        if constexpr (std::is_same_v<NodeType, LRUNode>) {
            lru_list_.remove(key);
        } else if constexpr (std::is_same_v<NodeType, ARCNode>) {
            // Remove from ARC lists
            if (it->second->in_t1) {
                arc_t1_.erase(arc_t1_map_[key]);
                arc_t1_map_.erase(key);
            } else {
                arc_t2_.erase(arc_t2_map_[key]);
                arc_t2_map_.erase(key);
            }
        }

        cache.erase(it);
        return true;
    }
    return false;
}

template<typename T>
void L1MemoryCache<T>::evict_if_needed() {
    if (current_size_bytes_.load() > max_size_bytes_ * eviction_threshold_ ||
        std::visit([](const auto& cache) { return cache.size(); }, cache_storage_) > max_entries_ * eviction_threshold_) {

        switch (eviction_policy_) {
            case EvictionPolicy::LRU:
            case EvictionPolicy::FIFO:
                evict_lru();
                break;
            case EvictionPolicy::LFU:
                evict_lfu();
                break;
            case EvictionPolicy::ARC:
                evict_arc();
                break;
            case EvictionPolicy::PRIORITY:
                evict_priority();
                break;
        }
    }
}

template<typename T>
size_t L1MemoryCache<T>::estimate_entry_size(const EntryPtr& entry) const {
    // Simplified size estimation
    size_t base_size = sizeof(T);

    // Add metadata size
    base_size += sizeof(CacheEntryMetadata);
    base_size += entry->metadata.key.size();
    base_size += entry->metadata.content_type.size();

    // Estimate data size (simplified)
    if constexpr (std::is_same_v<T, std::vector<geometry::Triangle>>) {
        base_size += entry->data.size() * sizeof(geometry::Triangle);
    } else if constexpr (std::is_same_v<T, std::vector<geometry::Point2D>>) {
        base_size += entry->data.size() * sizeof(geometry::Point2D);
    } else {
        // Generic estimation
        base_size += 1024; // Default 1KB estimate
    }

    return base_size;
}

template<typename T>
void L1MemoryCache<T>::evict_lru() {
    if (lru_list_.empty()) return;

    CacheKey key_to_evict = lru_list_.back();
    lru_list_.pop_back();

    size_t entry_size = 0;
    std::visit([&](auto& cache) {
        auto it = cache.find(key_to_evict);
        if (it != cache.end()) {
            entry_size = estimate_entry_size(it->second->entry);
            cache.erase(it);
        }
    }, cache_storage_);

    update_memory_usage(-static_cast<int64_t>(entry_size));
    eviction_count_++;
}

template<typename T>
void L1MemoryCache<T>::evict_lfu() {
    // Find least frequently used entry
    std::visit([&](auto& cache) {
        if (cache.empty()) return;

        auto lfu_it = std::min_element(cache.begin(), cache.end(),
            [](const auto& a, const auto& b) {
                return a.second->frequency < b.second->frequency;
            });

        if (lfu_it != cache.end()) {
            size_t entry_size = estimate_entry_size(lfu_it->second->entry);
            update_memory_usage(-static_cast<int64_t>(entry_size));
            cache.erase(lfu_it);
            eviction_count_++;
        }
    }, cache_storage_);
}

template<typename T>
void L1MemoryCache<T>::evict_arc() {
    // ARC eviction algorithm
    if (arc_t1_.size() + arc_t2_.size() >= arc_c_) {
        if (arc_t1_.size() >= std::max(static_cast<size_t>(1), arc_p_)) {
            // Evict from T1
            CacheKey key = arc_t1_.back();
            arc_t1_.pop_back();
            arc_t1_map_.erase(key);

            remove(key);
        } else {
            // Evict from T2
            CacheKey key = arc_t2_.back();
            arc_t2_.pop_back();
            arc_t2_map_.erase(key);

            remove(key);
        }
    }
}

template<typename T>
void L1MemoryCache<T>::evict_priority() {
    // Evict lowest priority entry
    if (priority_queue_.empty()) return;

    PriorityNode node = priority_queue_.top();
    priority_queue_.pop();

    remove(node.key);
}

template<typename T>
void L1MemoryCache<T>::arc_replace(const CacheKey& key) {
    // ARC replacement algorithm
    auto now = Clock::now();

    std::visit([&](auto& cache) {
        auto it = cache.find(key);
        if (it != cache.end()) {
            if (it->second->in_t1) {
                // Move from T1 to T2
                arc_t1_.erase(arc_t1_map_[key]);
                arc_t1_map_.erase(key);

                arc_t2_.push_front(key);
                arc_t2_map_[key] = arc_t2_.begin();
                it->second->in_t1 = false;
            }
        }
    }, cache_storage_);
}

template<typename T>
void L1MemoryCache<T>::update_memory_usage(int64_t size_change) {
    current_size_bytes_.fetch_add(size_change);

    // Check memory pressure
    double pressure = static_cast<double>(current_size_bytes_.load()) / max_size_bytes_;
    if (pressure > 0.8) {
        handle_memory_pressure(pressure);
    }
}

template<typename T>
bool L1MemoryCache<T>::check_memory_pressure() const {
    return static_cast<double>(current_size_bytes_.load()) / max_size_bytes_ > 0.8;
}

} // namespace cache
} // namespace turbo_snail