/**
 * @file l2_disk_cache.ipp
 * @brief Implementation of L2 disk cache with compression and encryption
 */

namespace turbo_snail {
namespace cache {

// Constants
constexpr uint32_t DISK_CACHE_MAGIC = 0x54534332; // 'TSC2'
constexpr uint32_t DISK_CACHE_VERSION = 1;
constexpr size_t MAX_KEY_SIZE = 1024;
constexpr size_t MAX_METADATA_SIZE = 1024 * 1024; // 1MB
constexpr size_t MAX_FILE_SIZE = 1024 * 1024 * 1024; // 1GB

// L2DiskCache constructor
template<typename T>
L2DiskCache<T>::L2DiskCache(const std::filesystem::path& cache_dir,
                           size_t max_size_gb,
                           const CompressionOptions& comp_options,
                           const EncryptionOptions& enc_options)
    : cache_dir_(cache_dir),
      max_size_bytes_(max_size_gb * 1024 * 1024 * 1024),
      comp_options_(comp_options),
      enc_options_(enc_options),
      memory_mapping_enabled_(true),
      cache_warming_enabled_(true),
      read_ahead_enabled_(true) {

    // Create cache directory if it doesn't exist
    std::filesystem::create_directories(cache_dir_);

    // Initialize components
    comp_enc_handler_ = std::make_unique<CompressionEncryptionHandler>(comp_options, enc_options);
    file_organizer_ = std::make_unique<FileOrganizer>();
    background_ops_ = std::make_unique<BackgroundOperations>(*this);

    // Load existing index
    load_index();

    // Start background operations
    background_ops_->start();

    utils::Logger::instance().info("L2 Disk cache initialized: " +
                                   std::to_string(max_size_gb) + "GB, directory: " +
                                   cache_dir_.string());
}

// Destructor
template<typename T>
L2DiskCache<T>::~L2DiskCache() {
    // Save index before destruction
    save_index();

    // Stop background operations
    if (background_ops_) {
        background_ops_->stop();
    }
}

// Get operation
template<typename T>
typename L2DiskCache<T>::EntryPtr L2DiskCache<T>::get(const CacheKey& key) {
    std::shared_lock<std::shared_mutex> index_lock(index_mutex_);

    auto it = index_.find(key);
    if (it == index_.end()) {
        miss_count_++;
        return nullptr;
    }

    // Check if expired
    if (it->second.expires_at < std::chrono::system_clock::now()) {
        // Queue for background cleanup
        background_ops_->enqueue_cleanup();
        miss_count_++;
        return nullptr;
    }

    // Check if file exists
    if (!std::filesystem::exists(it->second.file_path)) {
        // Remove from index and queue cleanup
        index_.erase(it);
        background_ops_->enqueue_cleanup();
        miss_count_++;
        return nullptr;
    }

    index_lock.unlock();

    // Read entry from disk
    EntryPtr entry = read_entry_from_disk(it->second.file_path);
    if (entry) {
        // Update index statistics
        std::unique_lock<std::shared_mutex> write_lock(index_mutex_);
        auto& index_entry = index_[key];
        index_entry.last_accessed = std::chrono::system_clock::now();
        index_entry.access_count++;
        hit_count_++;
    } else {
        miss_count_++;
    }

    return entry;
}

// Async get operation
template<typename T>
typename L2DiskCache<T>::FutureType L2DiskCache<T>::get_async(const CacheKey& key) {
    return std::async(std::launch::async, [this, key]() {
        return get(key);
    });
}

// Put operation
template<typename T>
bool L2DiskCache<T>::put(const CacheKey& key, EntryPtr entry) {
    // Check size limits
    size_t entry_size = estimate_entry_size(entry);
    if (current_size_bytes_.load() + entry_size > max_size_bytes_) {
        perform_cleanup();
        if (current_size_bytes_.load() + entry_size > max_size_bytes_) {
            utils::Logger::instance().warn("L2 cache full, cannot insert entry: " + key);
            return false;
        }
    }

    // Write to disk
    bool success = write_entry_to_disk(key, entry);
    if (success) {
        write_count_++;
        current_size_bytes_.fetch_add(entry_size);

        // Update compression ratio statistics
        if (comp_enc_handler_->is_enabled()) {
            size_t compressed_size = comp_enc_handler_->estimate_compressed_size(entry_size);
            compression_ratio_num_.fetch_add(compressed_size);
            compression_ratio_den_.fetch_add(entry_size);
        }
    }

    return success;
}

// Async put operation
template<typename T>
bool L2DiskCache<T>::put_async(const CacheKey& key, EntryPtr entry) {
    background_ops_->enqueue_write(key, entry);
    return true; // Queued for background processing
}

// Remove operation
template<typename T>
bool L2DiskCache<T>::remove(const CacheKey& key) {
    std::unique_lock<std::shared_mutex> lock(index_mutex_);

    auto it = index_.find(key);
    if (it == index_.end()) {
        return false;
    }

    size_t entry_size = it->second.file_size;
    bool file_removed = remove_entry_from_disk(key);
    if (file_removed) {
        current_size_bytes_.fetch_sub(entry_size);
        index_.erase(it);
        return true;
    }

    return false;
}

// Clear cache
template<typename T>
void L2DiskCache<T>::clear() {
    std::unique_lock<std::shared_mutex> lock(index_mutex_);

    // Remove all files
    for (const auto& [key, index_entry] : index_) {
        try {
            std::filesystem::remove(index_entry.file_path);
        } catch (const std::exception& e) {
            utils::Logger::instance().error("Failed to remove cache file: " +
                                           index_entry.file_path.string() + ", error: " + e.what());
        }
    }

    // Clear index
    index_.clear();
    current_size_bytes_.store(0);

    // Remove cache directory and recreate it
    try {
        std::filesystem::remove_all(cache_dir_);
        std::filesystem::create_directories(cache_dir_);
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to clear cache directory: " + e.what());
    }
}

// Contains check
template<typename T>
bool L2DiskCache<T>::contains(const CacheKey& key) const {
    std::shared_lock<std::shared_mutex> lock(index_mutex_);
    auto it = index_.find(key);
    return it != index_.end() &&
           it->second.expires_at > std::chrono::system_clock::now() &&
           std::filesystem::exists(it->second.file_path);
}

// Size operations
template<typename T>
size_t L2DiskCache<T>::size() const {
    std::shared_lock<std::shared_mutex> lock(index_mutex_);
    return index_.size();
}

template<typename T>
size_t L2DiskCache<T>::size_bytes() const {
    return current_size_bytes_.load();
}

template<typename T>
size_t L2DiskCache<T>::max_size_bytes() const {
    return max_size_bytes_;
}

// Resize cache
template<typename T>
void L2DiskCache<T>::resize(size_t new_max_size_gb) {
    std::unique_lock<std::shared_mutex> lock(index_mutex_);
    max_size_bytes_ = new_max_size_gb * 1024 * 1024 * 1024;

    // Perform cleanup if new size is smaller
    if (current_size_bytes_.load() > max_size_bytes_) {
        perform_cleanup();
    }
}

// Cache management
template<typename T>
void L2DiskCache<T>::cleanup_expired() {
    auto now = std::chrono::system_clock::now();
    std::vector<CacheKey> keys_to_remove;

    {
        std::shared_lock<std::shared_mutex> lock(index_mutex_);
        for (const auto& [key, index_entry] : index_) {
            if (index_entry.expires_at < now) {
                keys_to_remove.push_back(key);
            }
        }
    }

    for (const auto& key : keys_to_remove) {
        remove(key);
    }

    utils::Logger::instance().info("L2 cache cleanup: removed " +
                                   std::to_string(keys_to_remove.size()) + " expired entries");
}

template<typename T>
void L2DiskCache<T>::cleanup_old_files(size_t max_age_days) {
    auto cutoff_time = std::chrono::system_clock::now() - std::chrono::days(max_age_days);
    std::vector<CacheKey> keys_to_remove;

    {
        std::shared_lock<std::shared_mutex> lock(index_mutex_);
        for (const auto& [key, index_entry] : index_) {
            if (index_entry.last_accessed < cutoff_time) {
                keys_to_remove.push_back(key);
            }
        }
    }

    for (const auto& key : keys_to_remove) {
        remove(key);
    }

    utils::Logger::instance().info("L2 cache old file cleanup: removed " +
                                   std::to_string(keys_to_remove.size()) + " old entries");
}

template<typename T>
void L2DiskCache<T>::optimize_storage() {
    background_ops_->enqueue_optimization();
}

template<typename T>
void L2DiskCache<T>::defragment_files() {
    // Reorganize files to reduce fragmentation
    file_organizer_->organize_files(cache_dir_);
    save_index(); // Save updated index
}

// Configuration
template<typename T>
void L2DiskCache<T>::set_compression_options(const CompressionOptions& options) {
    comp_options_ = options;
    comp_enc_handler_ = std::make_unique<CompressionEncryptionHandler>(comp_options_, enc_options_);
}

template<typename T>
void L2DiskCache<T>::set_encryption_options(const EncryptionOptions& options) {
    enc_options_ = options;
    comp_enc_handler_ = std::make_unique<CompressionEncryptionHandler>(comp_options_, enc_options_);
}

template<typename T>
CompressionOptions L2DiskCache<T>::get_compression_options() const {
    return comp_options_;
}

template<typename T>
EncryptionOptions L2DiskCache<T>::get_encryption_options() const {
    return enc_options_;
}

// Performance optimization
template<typename T>
void L2DiskCache<T>::enable_memory_mapping(bool enable) {
    memory_mapping_enabled_ = enable;
}

template<typename T>
void L2DiskCache<T>::set_cache_warming(bool enable) {
    cache_warming_enabled_ = enable;
}

template<typename T>
void L2DiskCache<T>::prefetch_keys(const std::vector<CacheKey>& keys) {
    // Implementation would depend on the specific OS and filesystem
    // For now, just read the files to bring them into OS cache
    for (const auto& key : keys) {
        std::shared_lock<std::shared_mutex> lock(index_mutex_);
        auto it = index_.find(key);
        if (it != index_.end()) {
            // Touch the file to bring it into cache
            std::ifstream file(it->second.file_path, std::ios::binary);
            if (file) {
                // Read first few bytes to trigger caching
                char buffer[1024];
                file.read(buffer, sizeof(buffer));
            }
        }
    }
}

template<typename T>
void L2DiskCache<T>::set_read_ahead(bool enable) {
    read_ahead_enabled_ = enable;
}

// Statistics
template<typename T>
double L2DiskCache<T>::get_hit_rate() const {
    size_t hits = hit_count_.load();
    size_t misses = miss_count_.load();
    size_t total = hits + misses;

    return total > 0 ? static_cast<double>(hits) / total : 0.0;
}

template<typename T>
double L2DiskCache<T>::get_compression_ratio() const {
    size_t num = compression_ratio_num_.load();
    size_t den = compression_ratio_den_.load();

    return den > 0 ? static_cast<double>(num) / den : 1.0;
}

template<typename T>
size_t L2DiskCache<T>::get_disk_usage() const {
    try {
        return std::filesystem::space(cache_dir_).capacity;
    } catch (const std::exception&) {
        return 0;
    }
}

template<typename T>
std::vector<std::pair<typename L2DiskCache<T>::CacheKey, size_t>> L2DiskCache<T>::get_largest_files() const {
    std::shared_lock<std::shared_mutex> lock(index_mutex_);
    std::vector<std::pair<CacheKey, size_t>> files;

    for (const auto& [key, index_entry] : index_) {
        files.emplace_back(key, index_entry.file_size);
    }

    // Sort by size (largest first)
    std::sort(files.begin(), files.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    return files;
}

template<typename T>
void L2DiskCache<T>::reset_statistics() {
    hit_count_.store(0);
    miss_count_.store(0);
    write_count_.store(0);
    eviction_count_.store(0);
    compression_ratio_num_.store(0);
    compression_ratio_den_.store(0);
}

// Diagnostics
template<typename T>
bool L2DiskCache<T>::validate_integrity() const {
    std::shared_lock<std::shared_mutex> lock(index_mutex_);

    for (const auto& [key, index_entry] : index_) {
        if (!std::filesystem::exists(index_entry.file_path)) {
            utils::Logger::instance().warn("Cache file missing: " + index_entry.file_path.string());
            return false;
        }

        if (std::filesystem::file_size(index_entry.file_path) != index_entry.file_size) {
            utils::Logger::instance().warn("Cache file size mismatch: " + index_entry.file_path.string());
            return false;
        }
    }

    return true;
}

template<typename T>
std::vector<std::string> L2DiskCache<T>::check_file_corruption() const {
    std::shared_lock<std::shared_mutex> lock(index_mutex_);
    std::vector<std::string> corrupted_files;

    for (const auto& [key, index_entry] : index_) {
        try {
            EntryPtr entry = read_entry_from_disk(index_entry.file_path);
            if (!entry) {
                corrupted_files.push_back(index_entry.file_path.string());
            }
        } catch (const std::exception&) {
            corrupted_files.push_back(index_entry.file_path.string());
        }
    }

    return corrupted_files;
}

template<typename T>
void L2DiskCache<T>::repair_corrupted_files() {
    std::vector<std::string> corrupted = check_file_corruption();

    for (const auto& file_path : corrupted_files) {
        try {
            std::filesystem::remove(file_path);
            utils::Logger::instance().info("Removed corrupted cache file: " + file_path);
        } catch (const std::exception& e) {
            utils::Logger::instance().error("Failed to remove corrupted file: " + file_path + ", error: " + e.what());
        }
    }

    // Rebuild index to remove references to deleted files
    rebuild_index();
}

template<typename T>
std::string L2DiskCache<T>::get_cache_info() const {
    std::ostringstream oss;
    oss << "L2 Disk Cache Info:\n";
    oss << "  Directory: " << cache_dir_.string() << "\n";
    oss << "  Size: " << size() << " entries\n";
    oss << "  Memory: " << (size_bytes() / (1024.0 * 1024.0)) << "/"
        << (max_size_bytes_ / (1024.0 * 1024.0 * 1024.0)) << " GB\n";
    oss << "  Hit rate: " << (get_hit_rate() * 100.0) << "%\n";
    oss << "  Compression ratio: " << (get_compression_ratio() * 100.0) << "%\n";
    oss << "  Compression: " << (comp_enc_handler_->is_enabled() ? "Enabled" : "Disabled") << "\n";
    oss << "  Memory mapping: " << (memory_mapping_enabled_ ? "Enabled" : "Disabled") << "\n";

    return oss.str();
}

template<typename T>
std::vector<typename L2DiskCache<T>::CacheKey> L2DiskCache<T>::get_all_keys() const {
    std::shared_lock<std::shared_mutex> lock(index_mutex_);
    std::vector<CacheKey> keys;

    keys.reserve(index_.size());
    for (const auto& [key, _] : index_) {
        keys.push_back(key);
    }

    return keys;
}

// Private helper methods
template<typename T>
std::filesystem::path L2DiskCache<T>::get_file_path_for_key(const CacheKey& key,
                                                           CacheContentType content_type) const {
    return file_organizer_->get_file_path(key, content_type, cache_dir_);
}

template<typename T>
bool L2DiskCache<T>::write_entry_to_disk(const CacheKey& key, EntryPtr entry) {
    try {
        // Serialize data
        std::vector<unsigned char> data = serialize_data(entry->data);

        // Create disk entry header
        DiskCacheEntry disk_entry;
        disk_entry.magic_number = DISK_CACHE_MAGIC;
        disk_entry.version = DISK_CACHE_VERSION;
        disk_entry.timestamp = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        disk_entry.expiration = std::chrono::system_clock::to_time_t(entry->metadata.expires_at);
        disk_entry.key_size = std::min(key.size(), MAX_KEY_SIZE);
        disk_entry.original_size = static_cast<uint32_t>(data.size());
        disk_entry.metadata_size = static_cast<uint32_t>(entry->metadata.content_type.size() + 128); // Estimate
        disk_entry.flags = 0;

        // Apply compression and encryption
        std::vector<unsigned char> processed_data = comp_enc_handler_->compress_and_encrypt(data);
        disk_entry.compressed_size = static_cast<uint32_t>(processed_data.size());
        disk_entry.flags |= (comp_enc_handler_->is_enabled() ? 0x01 : 0x00);

        // Calculate checksum
        disk_entry.checksum = calculate_checksum(disk_entry);

        // Get file path
        std::filesystem::path file_path = get_file_path_for_key(key,
            static_cast<CacheContentType>(entry->metadata.content_type));
        std::filesystem::create_directories(file_path.parent_path());

        // Write to file
        std::ofstream file(file_path, std::ios::binary);
        if (!file) {
            utils::Logger::instance().error("Failed to create cache file: " + file_path.string());
            return false;
        }

        // Write header
        file.write(reinterpret_cast<const char*>(&disk_entry), sizeof(disk_entry));

        // Write key
        file.write(key.c_str(), disk_entry.key_size);

        // Write metadata (simplified)
        std::string metadata = entry->metadata.content_type;
        file.write(metadata.c_str(), metadata.size());

        // Write data
        file.write(reinterpret_cast<const char*>(processed_data.data()), processed_data.size());

        file.close();

        // Update index
        DiskCacheIndex index_entry;
        index_entry.key = key;
        index_entry.file_path = file_path;
        index_entry.file_size = sizeof(disk_entry) + disk_entry.key_size + metadata.size() + processed_data.size();
        index_entry.original_size = disk_entry.original_size;
        index_entry.last_accessed = std::chrono::system_clock::now();
        index_entry.expires_at = entry->metadata.expires_at;
        index_entry.access_count = 1;
        index_entry.compressed = (disk_entry.flags & 0x01) != 0;
        index_entry.encrypted = (disk_entry.flags & 0x02) != 0;
        index_entry.content_type = static_cast<CacheContentType>(entry->metadata.content_type);

        update_index_entry(key, index_entry);

        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to write cache entry: " + std::string(e.what()));
        return false;
    }
}

template<typename T>
typename L2DiskCache<T>::EntryPtr L2DiskCache<T>::read_entry_from_disk(const std::filesystem::path& file_path) const {
    try {
        std::ifstream file(file_path, std::ios::binary);
        if (!file) {
            return nullptr;
        }

        // Read header
        DiskCacheEntry disk_entry;
        file.read(reinterpret_cast<char*>(&disk_entry), sizeof(disk_entry));

        // Validate header
        if (disk_entry.magic_number != DISK_CACHE_MAGIC || !validate_checksum(disk_entry)) {
            utils::Logger::instance().warn("Invalid cache file header: " + file_path.string());
            return nullptr;
        }

        // Read key
        std::string key;
        key.resize(disk_entry.key_size);
        file.read(&key[0], disk_entry.key_size);

        // Read metadata
        std::string metadata;
        metadata.resize(disk_entry.metadata_size);
        file.read(&metadata[0], disk_entry.metadata_size);

        // Read data
        std::vector<unsigned char> compressed_data(disk_entry.compressed_size);
        file.read(reinterpret_cast<char*>(compressed_data.data()), compressed_data.size());

        file.close();

        // Decompress and decrypt
        std::vector<unsigned char> data = comp_enc_handler_->decompress_and_decrypt(compressed_data, disk_entry);

        // Deserialize data
        T deserialized_data = deserialize_data(data);

        // Create cache entry
        CacheEntryMetadata entry_meta;
        entry_meta.key = key;
        entry_meta.size_bytes = disk_entry.original_size;
        entry_meta.created_at = std::chrono::system_clock::from_time_t(disk_entry.timestamp);
        entry_meta.expires_at = std::chrono::system_clock::from_time_t(disk_entry.expiration);
        entry_meta.content_type = metadata;
        entry_meta.compressed = (disk_entry.flags & 0x01) != 0;
        entry_meta.encrypted = (disk_entry.flags & 0x02) != 0;

        return std::make_shared<EntryType>(std::move(deserialized_data), std::move(entry_meta));
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to read cache entry: " + file_path.string() + ", error: " + e.what());
        return nullptr;
    }
}

template<typename T>
bool L2DiskCache<T>::remove_entry_from_disk(const CacheKey& key) {
    std::shared_lock<std::shared_mutex> lock(index_mutex_);
    auto it = index_.find(key);
    if (it == index_.end()) {
        return false;
    }

    try {
        std::filesystem::remove(it->second.file_path);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to remove cache file: " +
                                       it->second.file_path.string() + ", error: " + e.what());
        return false;
    }
}

template<typename T>
void L2DiskCache<T>::load_index() {
    std::filesystem::path index_file = cache_dir_ / "cache_index.bin";

    if (!std::filesystem::exists(index_file)) {
        // Build index from existing files
        rebuild_index();
        return;
    }

    try {
        std::ifstream file(index_file, std::ios::binary);
        if (!file) {
            rebuild_index();
            return;
        }

        uint32_t entry_count;
        file.read(reinterpret_cast<char*>(&entry_count), sizeof(entry_count));

        for (uint32_t i = 0; i < entry_count; ++i) {
            DiskCacheIndex index_entry;

            // Read key
            uint32_t key_size;
            file.read(reinterpret_cast<char*>(&key_size), sizeof(key_size));
            index_entry.key.resize(key_size);
            file.read(&index_entry.key[0], key_size);

            // Read file path
            uint32_t path_size;
            file.read(reinterpret_cast<char*>(&path_size), sizeof(path_size));
            std::string path_str;
            path_str.resize(path_size);
            file.read(&path_str[0], path_size);
            index_entry.file_path = path_str;

            // Read other fields
            file.read(reinterpret_cast<char*>(&index_entry.file_size), sizeof(index_entry.file_size));
            file.read(reinterpret_cast<char*>(&index_entry.original_size), sizeof(index_entry.original_size));

            uint64_t last_accessed, expires_at;
            file.read(reinterpret_cast<char*>(&last_accessed), sizeof(last_accessed));
            file.read(reinterpret_cast<char*>(&expires_at), sizeof(expires_at));
            index_entry.last_accessed = std::chrono::system_clock::from_time_t(last_accessed);
            index_entry.expires_at = std::chrono::system_clock::from_time_t(expires_at);

            file.read(reinterpret_cast<char*>(&index_entry.access_count), sizeof(index_entry.access_count));

            uint8_t flags;
            file.read(reinterpret_cast<char*>(&flags), sizeof(flags));
            index_entry.compressed = (flags & 0x01) != 0;
            index_entry.encrypted = (flags & 0x02) != 0;

            file.read(reinterpret_cast<char*>(&index_entry.content_type), sizeof(index_entry.content_type));

            index_[index_entry.key] = index_entry;
        }

        utils::Logger::instance().info("Loaded L2 cache index with " +
                                       std::to_string(index_.size()) + " entries");
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to load cache index: " + std::string(e.what()));
        rebuild_index();
    }
}

template<typename T>
void L2DiskCache<T>::save_index() const {
    std::filesystem::path index_file = cache_dir_ / "cache_index.bin";

    try {
        std::ofstream file(index_file, std::ios::binary);
        if (!file) {
            utils::Logger::instance().error("Failed to create index file: " + index_file.string());
            return;
        }

        uint32_t entry_count = static_cast<uint32_t>(index_.size());
        file.write(reinterpret_cast<const char*>(&entry_count), sizeof(entry_count));

        for (const auto& [key, index_entry] : index_) {
            // Write key
            uint32_t key_size = static_cast<uint32_t>(key.size());
            file.write(reinterpret_cast<const char*>(&key_size), sizeof(key_size));
            file.write(key.c_str(), key_size);

            // Write file path
            std::string path_str = index_entry.file_path.string();
            uint32_t path_size = static_cast<uint32_t>(path_str.size());
            file.write(reinterpret_cast<const char*>(&path_size), sizeof(path_size));
            file.write(path_str.c_str(), path_size);

            // Write other fields
            file.write(reinterpret_cast<const char*>(&index_entry.file_size), sizeof(index_entry.file_size));
            file.write(reinterpret_cast<const char*>(&index_entry.original_size), sizeof(index_entry.original_size));

            uint64_t last_accessed = std::chrono::system_clock::to_time_t(index_entry.last_accessed);
            uint64_t expires_at = std::chrono::system_clock::to_time_t(index_entry.expires_at);
            file.write(reinterpret_cast<const char*>(&last_accessed), sizeof(last_accessed));
            file.write(reinterpret_cast<const char*>(&expires_at), sizeof(expires_at));

            file.write(reinterpret_cast<const char*>(&index_entry.access_count), sizeof(index_entry.access_count));

            uint8_t flags = 0;
            if (index_entry.compressed) flags |= 0x01;
            if (index_entry.encrypted) flags |= 0x02;
            file.write(reinterpret_cast<const char*>(&flags), sizeof(flags));

            file.write(reinterpret_cast<const char*>(&index_entry.content_type), sizeof(index_entry.content_type));
        }

        file.close();

        utils::Logger::instance().debug("Saved L2 cache index with " +
                                       std::to_string(index_.size()) + " entries");
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to save cache index: " + std::string(e.what()));
    }
}

template<typename T>
void L2DiskCache<T>::update_index_entry(const CacheKey& key, const DiskCacheIndex& index_entry) {
    std::unique_lock<std::shared_mutex> lock(index_mutex_);
    index_[key] = index_entry;
}

template<typename T>
void L2DiskCache<T>::remove_from_index(const CacheKey& key) {
    std::unique_lock<std::shared_mutex> lock(index_mutex_);
    index_.erase(key);
}

template<typename T>
void L2DiskCache<T>::rebuild_index() {
    std::unique_lock<std::shared_mutex> lock(index_mutex_);
    index_.clear();

    // Scan cache directory and rebuild index from files
    for (const auto& entry : std::filesystem::recursive_directory_iterator(cache_dir_)) {
        if (entry.is_regular_file() && entry.path().filename() != "cache_index.bin") {
            try {
                // Try to read the file and add to index
                EntryPtr cache_entry = read_entry_from_disk(entry.path());
                if (cache_entry) {
                    DiskCacheIndex index_entry;
                    index_entry.key = cache_entry->metadata.key;
                    index_entry.file_path = entry.path();
                    index_entry.file_size = std::filesystem::file_size(entry.path());
                    index_entry.original_size = cache_entry->metadata.size_bytes;
                    index_entry.last_accessed = cache_entry->metadata.last_accessed;
                    index_entry.expires_at = cache_entry->metadata.expires_at;
                    index_entry.access_count = cache_entry->metadata.access_count;
                    index_entry.compressed = cache_entry->metadata.compressed;
                    index_entry.encrypted = cache_entry->metadata.encrypted;
                    index_entry.content_type = static_cast<CacheContentType>(cache_entry->metadata.content_type);

                    index_[index_entry.key] = index_entry;
                }
            } catch (const std::exception&) {
                // Skip corrupted files
                continue;
            }
        }
    }

    utils::Logger::instance().info("Rebuilt L2 cache index with " +
                                   std::to_string(index_.size()) + " entries");
}

// Helper functions for serialization (simplified implementations)
template<typename T>
std::vector<unsigned char> L2DiskCache<T>::serialize_data(const T& data) const {
    // This is a simplified implementation
    // In a real implementation, you'd use proper serialization libraries
    std::vector<unsigned char> result;
    if constexpr (std::is_same_v<T, std::vector<geometry::Triangle>>) {
        result.resize(data.size() * sizeof(geometry::Triangle));
        std::memcpy(result.data(), data.data(), result.size());
    } else if constexpr (std::is_same_v<T, std::vector<geometry::Point2D>>) {
        result.resize(data.size() * sizeof(geometry::Point2D));
        std::memcpy(result.data(), data.data(), result.size());
    } else {
        // Generic serialization - would need proper implementation
        result.resize(sizeof(T));
        std::memcpy(result.data(), &data, sizeof(T));
    }
    return result;
}

template<typename T>
T L2DiskCache<T>::deserialize_data(const std::vector<unsigned char>& data) const {
    T result;
    if constexpr (std::is_same_v<T, std::vector<geometry::Triangle>>) {
        result.resize(data.size() / sizeof(geometry::Triangle));
        std::memcpy(result.data(), data.data(), data.size());
    } else if constexpr (std::is_same_v<T, std::vector<geometry::Point2D>>) {
        result.resize(data.size() / sizeof(geometry::Point2D));
        std::memcpy(result.data(), data.data(), data.size());
    } else {
        // Generic deserialization
        std::memcpy(&result, data.data(), std::min(data.size(), sizeof(T)));
    }
    return result;
}

template<typename T>
size_t L2DiskCache<T>::estimate_entry_size(EntryPtr entry) const {
    // Simplified size estimation
    size_t base_size = sizeof(T);
    if constexpr (std::is_same_v<T, std::vector<geometry::Triangle>>) {
        base_size = entry->data.size() * sizeof(geometry::Triangle);
    } else if constexpr (std::is_same_v<T, std::vector<geometry::Point2D>>) {
        base_size = entry->data.size() * sizeof(geometry::Point2D);
    }

    // Add metadata overhead
    base_size += entry->metadata.key.size() + 256; // Approximate metadata size

    // Account for compression
    if (comp_enc_handler_->is_enabled()) {
        base_size = static_cast<size_t>(base_size * 0.6); // Assume 40% compression
    }

    return base_size;
}

template<typename T>
uint16_t L2DiskCache<T>::calculate_checksum(const DiskCacheEntry& entry) const {
    // Simple CRC16 implementation
    uint16_t crc = 0xFFFF;
    const uint8_t* data = reinterpret_cast<const uint8_t*>(&entry);

    for (size_t i = 0; i < sizeof(DiskCacheEntry) - sizeof(entry.checksum); ++i) {
        crc ^= data[i];
        for (int j = 0; j < 8; ++j) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }

    return crc;
}

template<typename T>
bool L2DiskCache<T>::validate_checksum(const DiskCacheEntry& entry) const {
    uint16_t calculated = calculate_checksum(entry);
    return calculated == entry.checksum;
}

template<typename T>
void L2DiskCache<T>::perform_cleanup() {
    cleanup_expired();
    cleanup_old_files(7); // Remove files older than 7 days
    check_and_evict();
}

template<typename T>
void L2DiskCache<T>::check_and_evict() {
    if (current_size_bytes_.load() <= max_size_bytes_) {
        return;
    }

    // Sort by access count and recency
    std::vector<std::pair<CacheKey, DiskCacheIndex>> entries;
    {
        std::shared_lock<std::shared_mutex> lock(index_mutex_);
        entries.reserve(index_.size());
        for (const auto& [key, index_entry] : index_) {
            entries.emplace_back(key, index_entry);
        }
    }

    // Sort by priority (least important first)
    std::sort(entries.begin(), entries.end(),
              [](const auto& a, const auto& b) {
                  // Priority based on access count and recency
                  auto now = std::chrono::system_clock::now();
                  auto age_a = std::chrono::duration_cast<std::chrono::hours>(now - a.second.last_accessed).count();
                  auto age_b = std::chrono::duration_cast<std::chrono::hours>(now - b.second.last_accessed).count();

                  // Lower score = more likely to be evicted
                  double score_a = a.second.access_count * 1.0 / (age_a + 1.0);
                  double score_b = b.second.access_count * 1.0 / (age_b + 1.0);

                  return score_a < score_b;
              });

    // Evict until under size limit
    size_t target_size = static_cast<size_t>(max_size_bytes_ * 0.9); // 90% of max
    for (const auto& [key, index_entry] : entries) {
        if (current_size_bytes_.load() <= target_size) {
            break;
        }

        remove(key);
        eviction_count_++;
    }
}

} // namespace cache
} // namespace turbo_snail