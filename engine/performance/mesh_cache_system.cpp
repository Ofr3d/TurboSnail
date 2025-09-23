/**
 * @file mesh_cache_system.cpp
 * @brief Implementation of mesh processing cache system
 */

#include "mesh_cache_system.hpp"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cstring>
#include <zstd.h>

namespace turbo_snail {
namespace performance {

// MeshCacheEntry JSON serialization
json MeshCacheEntry::serialize() const {
    json j;
    j["creation_time"] = std::chrono::system_clock::to_time_t(creation_time);
    j["last_access_time"] = std::chrono::system_clock::to_time_t(last_access_time);
    j["access_count"] = access_count;
    j["memory_usage_bytes"] = memory_usage_bytes;
    j["computation_time_ms"] = computation_time_ms;
    j["is_persistent"] = is_persistent;

    // Serialize variant data
    std::visit([&j](const auto& data) {
        using T = std::decay_t<decltype(data)>;
        if constexpr (std::is_same_v<T, std::vector<geometry::Point2D>>) {
            j["data_type"] = "point2d_vector";
            j["data"] = data;
        } else if constexpr (std::is_same_v<T, std::vector<geometry::LineSegment2D>>) {
            j["data_type"] = "linesegment2d_vector";
            j["data"] = data;
        } else if constexpr (std::is_same_v<T, std::vector<std::vector<geometry::Point2D>>>) {
            j["data_type"] = "polygon_vector";
            j["data"] = data;
        } else if constexpr (std::is_same_v<T, geometry::BoundingBox>) {
            j["data_type"] = "bounding_box";
            j["data"] = {data.min.x, data.min.y, data.min.z,
                         data.max.x, data.max.y, data.max.z};
        } else if constexpr (std::is_same_v<T, double>) {
            j["data_type"] = "double";
            j["data"] = data;
        } else if constexpr (std::is_same_v<T, std::string>) {
            j["data_type"] = "string";
            j["data"] = data;
        }
    }, cached_data);

    return j;
}

std::unique_ptr<MeshCacheEntry> MeshCacheEntry::deserialize(const json& j) {
    auto entry = std::make_unique<MeshCacheEntry>();

    // Deserialize basic fields
    entry->creation_time = std::chrono::system_clock::from_time_t(j["creation_time"].get<time_t>());
    entry->last_access_time = std::chrono::system_clock::from_time_t(j["last_access_time"].get<time_t>());
    entry->access_count = j["access_count"].get<size_t>();
    entry->memory_usage_bytes = j["memory_usage_bytes"].get<size_t>();
    entry->computation_time_ms = j["computation_time_ms"].get<double>();
    entry->is_persistent = j["is_persistent"].get<bool>();

    // Deserialize variant data
    std::string data_type = j["data_type"].get<std::string>();
    if (data_type == "point2d_vector") {
        entry->cached_data = j["data"].get<std::vector<geometry::Point2D>>();
    } else if (data_type == "linesegment2d_vector") {
        entry->cached_data = j["data"].get<std::vector<geometry::LineSegment2D>>();
    } else if (data_type == "polygon_vector") {
        entry->cached_data = j["data"].get<std::vector<std::vector<geometry::Point2D>>>();
    } else if (data_type == "bounding_box") {
        auto bbox_data = j["data"].get<std::vector<double>>();
        geometry::BoundingBox bbox;
        bbox.min.x = bbox_data[0]; bbox.min.y = bbox_data[1]; bbox.min.z = bbox_data[2];
        bbox.max.x = bbox_data[3]; bbox.max.y = bbox_data[4]; bbox.max.z = bbox_data[5];
        entry->cached_data = bbox;
    } else if (data_type == "double") {
        entry->cached_data = j["data"].get<double>();
    } else if (data_type == "string") {
        entry->cached_data = j["data"].get<std::string>();
    }

    return entry;
}

// MeshCacheSystem Implementation
MeshCacheSystem::MeshCacheSystem(const Config& config) : config_(config) {
    // Create disk cache directory if enabled
    if (config_.enable_disk_cache) {
        std::filesystem::create_directories(config_.disk_cache_path);
    }

    std::cout << "[MESH_CACHE] Initialized with " << config_.max_memory_mb << "MB limit, "
              << config_.max_entries << " max entries" << std::endl;
}

MeshCacheSystem::~MeshCacheSystem() {
    if (persistent_caching_enabled_) {
        export_to_disk(config_.disk_cache_path + "/mesh_cache_export.json");
    }
}

MeshCacheSystem& MeshCacheSystem::instance() {
    static MeshCacheSystem instance;
    return instance;
}

bool MeshCacheSystem::is_cached(const MeshCacheKey& key) const {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    return cache_.find(key) != cache_.end();
}

void MeshCacheSystem::cache_intersection_result(const geometry::Mesh& mesh,
                                               double z_height,
                                               const std::vector<geometry::Point2D>& intersections,
                                               double computation_time_ms) {
    MeshCacheKey key;
    key.operation_type = "intersection";
    key.mesh_hash = calculate_mesh_hash(mesh);
    key.z_height = z_height;

    put(key, intersections, computation_time_ms);
}

std::unique_ptr<std::vector<geometry::Point2D>> MeshCacheSystem::get_cached_intersection(
    const geometry::Mesh& mesh, double z_height) {

    MeshCacheKey key;
    key.operation_type = "intersection";
    key.mesh_hash = calculate_mesh_hash(mesh);
    key.z_height = z_height;

    return get<std::vector<geometry::Point2D>>(key);
}

void MeshCacheSystem::cache_bvh_structure(const geometry::Mesh& mesh,
                                         const std::string& bvh_data,
                                         double computation_time_ms) {
    MeshCacheKey key;
    key.operation_type = "bvh_build";
    key.mesh_hash = calculate_mesh_hash(mesh);

    put(key, bvh_data, computation_time_ms);
}

std::unique_ptr<std::string> MeshCacheSystem::get_cached_bvh(const geometry::Mesh& mesh) {
    MeshCacheKey key;
    key.operation_type = "bvh_build";
    key.mesh_hash = calculate_mesh_hash(mesh);

    return get<std::string>(key);
}

void MeshCacheSystem::cache_slicing_result(const geometry::Mesh& mesh,
                                          double z_height,
                                          const std::vector<std::vector<geometry::Point2D>>& polygons,
                                          double computation_time_ms) {
    MeshCacheKey key;
    key.operation_type = "slice";
    key.mesh_hash = calculate_mesh_hash(mesh);
    key.z_height = z_height;

    put(key, polygons, computation_time_ms);
}

std::unique_ptr<std::vector<std::vector<geometry::Point2D>>> MeshCacheSystem::get_cached_slicing(
    const geometry::Mesh& mesh, double z_height) {

    MeshCacheKey key;
    key.operation_type = "slice";
    key.mesh_hash = calculate_mesh_hash(mesh);
    key.z_height = z_height;

    return get<std::vector<std::vector<geometry::Point2D>>>(key);
}

void MeshCacheSystem::clear() {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    cache_.clear();
    stats_ = MeshCacheStats{};
}

void MeshCacheSystem::cleanup_expired() {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    auto now = std::chrono::system_clock::now();

    auto it = cache_.begin();
    while (it != cache_.end()) {
        if (!it->second->is_persistent &&
            (now - it->second->creation_time) > config_.default_ttl) {
            it = cache_.erase(it);
            stats_.eviction_count++;
        } else {
            ++it;
        }
    }

    stats_.total_entries = cache_.size();
    stats_.total_memory_bytes = calculate_total_memory_usage();
}

MeshCacheStats MeshCacheSystem::get_statistics() const {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    return stats_;
}

bool MeshCacheSystem::export_to_disk(const std::string& filename) {
    SCOPED_TIMER("MeshCacheSystem::export_to_disk");

    try {
        json export_data;
        export_data["config"] = {
            {"max_memory_mb", config_.max_memory_mb},
            {"max_entries", config_.max_entries},
            {"default_ttl_seconds", config_.default_ttl.count()}
        };

        json entries_json = json::array();
        {
            std::lock_guard<std::mutex> lock(cache_mutex_);
            for (const auto& [key, entry] : cache_) {
                if (entry->is_persistent) {  // Only export persistent entries
                    json entry_json;
                    entry_json["key"] = {
                        {"operation_type", key.operation_type},
                        {"mesh_hash", key.mesh_hash},
                        {"z_height", key.z_height},
                        {"precision_level", key.precision_level}
                    };
                    entry_json["entry"] = entry->serialize();
                    entries_json.push_back(entry_json);
                }
            }
        }
        export_data["entries"] = entries_json;

        std::ofstream file(filename);
        if (file.is_open()) {
            file << export_data.dump(2);
            std::cout << "[MESH_CACHE] Exported " << entries_json.size()
                      << " persistent entries to " << filename << std::endl;
            return true;
        }

    } catch (const std::exception& e) {
        std::cerr << "[MESH_CACHE] Export failed: " << e.what() << std::endl;
    }

    return false;
}

bool MeshCacheSystem::import_from_disk(const std::string& filename) {
    SCOPED_TIMER("MeshCacheSystem::import_from_disk");

    try {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        json import_data;
        file >> import_data;

        size_t imported_count = 0;
        const auto& entries = import_data["entries"];

        for (const auto& entry_json : entries) {
            try {
                // Reconstruct key
                const auto& key_data = entry_json["key"];
                MeshCacheKey key;
                key.operation_type = key_data["operation_type"].get<std::string>();
                key.mesh_hash = key_data["mesh_hash"].get<size_t>();
                key.z_height = key_data["z_height"].get<double>();
                key.precision_level = key_data["precision_level"].get<size_t>();

                // Deserialize entry
                auto entry = MeshCacheEntry::deserialize(entry_json["entry"]);
                entry->is_persistent = true;

                std::lock_guard<std::mutex> lock(cache_mutex_);
                cache_[key] = std::move(entry);
                imported_count++;

            } catch (const std::exception& e) {
                std::cerr << "[MESH_CACHE] Failed to import entry: " << e.what() << std::endl;
            }
        }

        std::lock_guard<std::mutex> lock(cache_mutex_);
        stats_.total_entries = cache_.size();
        stats_.total_memory_bytes = calculate_total_memory_usage();

        std::cout << "[MESH_CACHE] Imported " << imported_count
                  << " entries from " << filename << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cerr << "[MESH_CACHE] Import failed: " << e.what() << std::endl;
    }

    return false;
}

size_t MeshCacheSystem::calculate_mesh_hash(const geometry::Mesh& mesh) const {
    // Simple hash based on triangle count and bounding box
    size_t hash = std::hash<size_t>{}(mesh.triangles.size());

    if (!mesh.triangles.empty()) {
        // Include first and last triangle vertices in hash
        const auto& first = mesh.triangles[0];
        const auto& last = mesh.triangles.back();

        hash ^= std::hash<double>{}(first.v0.x) ^ std::hash<double>{}(first.v0.y) ^ std::hash<double>{}(first.v0.z);
        hash ^= std::hash<double>{}(last.v2.x) ^ std::hash<double>{}(last.v2.y) ^ std::hash<double>{}(last.v2.z);

        // Include bounding box
        if (mesh.bounds.has_value()) {
            const auto& bbox = mesh.bounds.value();
            hash ^= std::hash<double>{}(bbox.min.x) ^ std::hash<double>{}(bbox.max.x);
            hash ^= std::hash<double>{}(bbox.min.y) ^ std::hash<double>{}(bbox.max.y);
            hash ^= std::hash<double>{}(bbox.min.z) ^ std::hash<double>{}(bbox.max.z);
        }
    }

    return hash;
}

void MeshCacheSystem::check_memory_pressure() {
    size_t current_memory = calculate_total_memory_usage();
    size_t max_memory = config_.max_memory_mb * 1024 * 1024;

    if (current_memory > max_memory * config_.memory_pressure_threshold) {
        std::cout << "[MESH_CACHE] Memory pressure detected: "
                  << (current_memory / 1024 / 1024) << "MB / "
                  << (max_memory / 1024 / 1024) << "MB" << std::endl;

        // Evict least recently used entries
        evict_lru_entries(max_memory * 0.7); // Target 70% of max
    }

    // Also check entry count limit
    if (cache_.size() > config_.max_entries) {
        evict_lru_entries(static_cast<size_t>(config_.max_entries * 0.7));
    }
}

void MeshCacheSystem::evict_entry(auto it) {
    stats_.eviction_count++;
    cache_.erase(it);
}

void MeshCacheSystem::evict_lru_entries(size_t target_memory_bytes) {
    if (cache_.empty()) return;

    // Sort entries by last access time
    std::vector<std::pair<MeshCacheKey, std::chrono::system_clock::time_point>> access_times;
    for (const auto& [key, entry] : cache_) {
        if (!entry->is_persistent) {  // Don't evict persistent entries
            access_times.emplace_back(key, entry->last_access_time);
        }
    }

    std::sort(access_times.begin(), access_times.end(),
        [](const auto& a, const auto& b) {
            return a.second < b.second;
        });

    size_t current_memory = calculate_total_memory_usage();
    size_t entries_to_evict = 0;

    // Evict oldest entries until we're under target
    for (const auto& [key, _] : access_times) {
        if (current_memory <= target_memory_bytes) break;

        auto it = cache_.find(key);
        if (it != cache_.end()) {
            current_memory -= it->second->memory_usage_bytes;
            evict_entry(it);
            entries_to_evict++;
        }
    }

    if (entries_to_evict > 0) {
        std::cout << "[MESH_CACHE] Evicted " << entries_to_evict
                  << " LRU entries, memory now: "
                  << (current_memory / 1024 / 1024) << "MB" << std::endl;
    }
}

size_t MeshCacheSystem::calculate_total_memory_usage() const {
    size_t total = 0;
    for (const auto& [_, entry] : cache_) {
        total += entry->memory_usage_bytes;
    }
    return total;
}

// CachedMeshProcessor Implementation
MeshCacheKey CachedMeshProcessor::create_intersection_key(const geometry::Mesh& mesh, double z_height) {
    MeshCacheKey key;
    key.operation_type = "intersection";
    key.mesh_hash = std::hash<size_t>{}(mesh.triangles.size());
    key.z_height = z_height;
    return key;
}

MeshCacheKey CachedMeshProcessor::create_bvh_key(const geometry::Mesh& mesh) {
    MeshCacheKey key;
    key.operation_type = "bvh_build";
    key.mesh_hash = std::hash<size_t>{}(mesh.triangles.size());
    return key;
}

MeshCacheKey CachedMeshProcessor::create_slicing_key(const geometry::Mesh& mesh, double z_height) {
    MeshCacheKey key;
    key.operation_type = "slice";
    key.mesh_hash = std::hash<size_t>{}(mesh.triangles.size());
    key.z_height = z_height;
    return key;
}

// DiskMeshCache Implementation
DiskMeshCache::DiskMeshCache(const Config& config) : config_(config) {
    std::filesystem::create_directories(config_.cache_directory);
    start_cleanup_thread();
}

DiskMeshCache::~DiskMeshCache() {
    cleanup_running_ = false;
    if (cleanup_thread_.joinable()) {
        cleanup_thread_.join();
    }
}

void DiskMeshCache::cleanup_old_files() {
    SCOPED_TIMER("DiskMeshCache::cleanup_old_files");

    try {
        auto now = std::chrono::system_clock::now();
        size_t files_removed = 0;
        size_t bytes_freed = 0;

        for (const auto& entry : std::filesystem::directory_iterator(config_.cache_directory)) {
            if (entry.is_regular_file()) {
                auto file_time = std::filesystem::last_write_time(entry.path());
                auto file_age = now - std::chrono::clock_cast<std::chrono::system_clock>(file_time);

                // Remove files older than 7 days
                if (file_age > std::chrono::hours(24 * 7)) {
                    bytes_freed += entry.file_size();
                    std::filesystem::remove(entry.path());
                    files_removed++;
                }
            }
        }

        if (files_removed > 0) {
            std::cout << "[DISK_CACHE] Cleaned up " << files_removed
                      << " old files, freed " << (bytes_freed / 1024 / 1024) << "MB" << std::endl;
        }

    } catch (const std::exception& e) {
        std::cerr << "[DISK_CACHE] Cleanup failed: " << e.what() << std::endl;
    }
}

DiskMeshCache::DiskUsageStats DiskMeshCache::get_disk_usage_stats() const {
    DiskUsageStats stats;
    auto now = std::chrono::system_clock::now();

    try {
        for (const auto& entry : std::filesystem::directory_iterator(config_.cache_directory)) {
            if (entry.is_regular_file()) {
                stats.total_files++;
                stats.total_bytes += entry.file_size();

                auto file_time = std::filesystem::last_write_time(entry.path());
                auto file_age = now - std::chrono::clock_cast<std::chrono::system_clock>(file_time);

                if (file_age > stats.oldest_file_age_hours) {
                    stats.oldest_file_age_hours = std::chrono::duration_cast<std::chrono::hours>(file_age).count();
                    stats.oldest_file_time = std::chrono::clock_cast<std::chrono::system_clock>(file_time);
                }
            }
        }

    } catch (const std::exception& e) {
        std::cerr << "[DISK_CACHE] Failed to get disk usage: " << e.what() << std::endl;
    }

    return stats;
}

std::filesystem::path DiskMeshCache::get_cache_file_path(const std::string& key) const {
    // Create a filename-safe version of the key
    std::string safe_key = key;
    std::replace(safe_key.begin(), safe_key.end(), '/', '_');
    std::replace(safe_key.begin(), safe_key.end(), '\\', '_');
    std::replace(safe_key.begin(), safe_key.end(), ':', '_');

    return std::filesystem::path(config_.cache_directory) / (safe_key + ".cache");
}

void DiskMeshCache::start_cleanup_thread() {
    cleanup_running_ = true;
    cleanup_thread_ = std::thread(&DiskMeshCache::cleanup_thread_function, this);
}

void DiskMeshCache::cleanup_thread_function() {
    while (cleanup_running_) {
        std::this_thread::sleep_for(config_.cleanup_interval);
        if (cleanup_running_) {
            cleanup_old_files();
        }
    }
}

} // namespace performance
} // namespace turbo_snail