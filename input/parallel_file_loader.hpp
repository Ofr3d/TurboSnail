/**
 * @file parallel_file_loader.hpp
 * @brief Parallel File Loading with Streaming Support
 *
 * Implements parallel file loading and streaming support for multi-part models
 * and large mesh files. Optimizes I/O performance through parallel reads
 * and memory-mapped file access.
 *
 * Key Features:
 * - Parallel file loading for multi-part models
 * - Memory-mapped file access for zero-copy reads
 * - Streaming support for large files
 * - File format detection and optimization
 * - I/O performance optimization
 */

#pragma once

#include "../core/geometry/geometry_types.hpp"
#include <string>
#include <vector>
#include <memory>
#include <future>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>
#include <thread>
#include <unordered_map>
#include <filesystem>

namespace turbo_snail {
namespace io {

/**
 * @brief File format types
 */
enum class FileFormat {
    STL,        // STL format (binary/ASCII)
    OBJ,        // OBJ format
    THREE_MF,   // 3MF format
    PLY,        // PLY format
    STEP,       // STEP format
    UNKNOWN     // Unknown format
};

/**
 * @brief Loading priority
 */
enum class LoadPriority {
    HIGH,       // Immediate loading required
    NORMAL,     // Standard loading priority
    BACKGROUND  // Background loading
};

/**
 * @brief File loading statistics
 */
struct FileLoadingStatistics {
    size_t total_files_loaded;
    size_t total_bytes_read;
    double average_load_time_ms;
    double max_load_time_ms;
    size_t cache_hits;
    size_t cache_misses;
    size_t parallel_loads;
    size_t sequential_loads;

    FileLoadingStatistics() : total_files_loaded(0), total_bytes_read(0),
                            average_load_time_ms(0.0), max_load_time_ms(0.0),
                            cache_hits(0), cache_misses(0), parallel_loads(0), sequential_loads(0) {}
};

/**
 * @brief File loading result
 */
struct FileLoadResult {
    bool success;
    FileFormat format;
    std::string file_path;
    std::string error_message;
    double load_time_ms;
    size_t file_size_bytes;
    std::shared_ptr<geometry::Mesh> mesh;
    std::vector<std::string> warnings;

    FileLoadResult() : success(false), format(FileFormat::UNKNOWN), load_time_ms(0.0),
                      file_size_bytes(0) {}
};

/**
 * @brief File metadata for caching and optimization
 */
struct FileMetadata {
    std::string file_path;
    FileFormat format;
    size_t file_size;
    std::filesystem::file_time_type last_modified;
    size_t triangle_count_estimate;
    std::chrono::steady_clock::time_point last_accessed;

    FileMetadata() : format(FileFormat::UNKNOWN), file_size(0), triangle_count_estimate(0) {}
};

/**
 * @brief Parallel file loader with streaming support
 *
 * Implements efficient parallel file loading with memory mapping,
 * caching, and streaming support for large mesh files.
 */
class ParallelFileLoader {
public:
    /**
     * @brief Constructor
     * @param max_concurrent_loads Maximum concurrent file loads
     * @param cache_size_mb File cache size in MB
     * @param streaming_threshold_mb Threshold for streaming large files (MB)
     */
    ParallelFileLoader(size_t max_concurrent_loads = 4,
                      size_t cache_size_mb = 512,
                      size_t streaming_threshold_mb = 100);

    /**
     * @brief Destructor
     */
    ~ParallelFileLoader();

    /**
     * @brief Initialize loader
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Shutdown loader
     */
    void shutdown();

    /**
     * @brief Load single file asynchronously
     * @param file_path Path to file
     * @param priority Loading priority
     * @return Future for load result
     */
    std::future<FileLoadResult> load_file_async(const std::string& file_path, LoadPriority priority = LoadPriority::NORMAL);

    /**
     * @brief Load multiple files in parallel
     * @param file_paths Vector of file paths
     * @param priority Loading priority
     * @return Vector of futures for load results
     */
    std::vector<std::future<FileLoadResult>> load_files_async(const std::vector<std::string>& file_paths,
                                                               LoadPriority priority = LoadPriority::NORMAL);

    /**
     * @brief Load single file synchronously
     * @param file_path Path to file
     * @return Load result
     */
    FileLoadResult load_file_sync(const std::string& file_path);

    /**
     * @brief Stream large file in chunks
     * @param file_path Path to file
     * @param chunk_size_mb Chunk size in MB
     * @param callback Callback for each loaded chunk
     * @return true if streaming successful
     */
    bool stream_file_chunks(const std::string& file_path,
                           size_t chunk_size_mb,
                           std::function<void(const FileLoadResult&, bool is_last_chunk)> callback);

    /**
     * @brief Get file format from file extension
     * @param file_path Path to file
     * @return Detected file format
     */
    FileFormat detect_file_format(const std::string& file_path) const;

    /**
     * @brief Check if file is cached
     * @param file_path Path to file
     * @return true if file is in cache
     */
    bool is_file_cached(const std::string& file_path) const;

    /**
     * @brief Clear file cache
     */
    void clear_cache();

    /**
     * @brief Get loading statistics
     * @return Loading statistics
     */
    FileLoadingStatistics get_statistics() const;

    /**
     * @brief Reset statistics
     */
    void reset_statistics();

    /**
     * @brief Set loader parameters
     * @param max_concurrent_loads Maximum concurrent loads
     * @param cache_size_mb Cache size in MB
     * @param streaming_threshold_mb Streaming threshold in MB
     */
    void set_parameters(size_t max_concurrent_loads, size_t cache_size_mb, size_t streaming_threshold_mb);

    /**
     * @brief Get cache size in bytes
     * @return Current cache size
     */
    size_t get_cache_size_bytes() const;

    /**
     * @brief Get current queue size
     * @return Number of pending loads
     */
    size_t get_queue_size() const;

    /**
     * @brief Wait for all pending loads to complete
     */
    void wait_for_all_loads();

private:
    size_t max_concurrent_loads_;
    size_t cache_size_bytes_;
    size_t streaming_threshold_bytes_;
    bool initialized_;

    // Worker threads
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> shutdown_requested_;
    mutable std::mutex queue_mutex_;
    std::condition_variable queue_condition_;

    // Loading queue
    struct LoadTask {
        std::string file_path;
        LoadPriority priority;
        std::promise<FileLoadResult> promise;
        std::chrono::steady_clock::time_point submit_time;

        LoadTask(const std::string& path, LoadPriority pri)
            : file_path(path), priority(pri), submit_time(std::chrono::steady_clock::now()) {}
    };

    std::priority_queue<LoadTask, std::vector<LoadTask>, std::function<bool(const LoadTask&, const LoadTask&)>> load_queue_;

    // File cache
    mutable std::mutex cache_mutex_;
    std::unordered_map<std::string, std::shared_ptr<FileLoadResult>> file_cache_;
    std::unordered_map<std::string, FileMetadata> file_metadata_;

    // Statistics
    mutable std::mutex stats_mutex_;
    FileLoadingStatistics statistics_;

    /**
     * @brief Worker thread function
     */
    void worker_thread();

    /**
     * @brief Process single load task
     * @param task Load task
     * @return Load result
     */
    FileLoadResult process_load_task(const LoadTask& task);

    /**
     * @brief Load STL file
     * @param file_path Path to STL file
     * @return Load result
     */
    FileLoadResult load_stl_file(const std::string& file_path);

    /**
     * @brief Load OBJ file
     * @param file_path Path to OBJ file
     * @return Load result
     */
    FileLoadResult load_obj_file(const std::string& file_path);

    /**
     * @brief Load 3MF file
     * @param file_path Path to 3MF file
     * @return Load result
     */
    FileLoadResult load_3mf_file(const std::string& file_path);

    /**
     * @brief Load PLY file
     * @param file_path Path to PLY file
     * @return Load result
     */
    FileLoadResult load_ply_file(const std::string& file_path);

    /**
     * @brief Check if file should be streamed
     * @param file_size File size in bytes
     * @return true if should stream
     */
    bool should_stream_file(size_t file_size) const;

    /**
     * @brief Get file metadata
     * @param file_path Path to file
     * @return File metadata
     */
    FileMetadata get_file_metadata(const std::string& file_path) const;

    /**
     * @brief Update file cache
     * @param result Load result
     */
    void update_cache(const FileLoadResult& result);

    /**
     * @brief Evict items from cache if needed
     */
    void evict_from_cache_if_needed();

    /**
     * @brief Update loading statistics
     * @param bytes_read Bytes read
     * @param load_time_ms Load time in milliseconds
     * @param is_parallel Whether load was parallel
     */
    void update_statistics(size_t bytes_read, double load_time_ms, bool is_parallel);

    /**
     * @brief Compare load tasks by priority
     */
    static bool compare_load_tasks(const LoadTask& a, const LoadTask& b);
};

/**
 * @brief Multi-part model loader
 */
class MultiPartModelLoader {
public:
    /**
     * @brief Constructor
     * @param file_loader Reference to file loader
     */
    explicit MultiPartModelLoader(ParallelFileLoader& file_loader);

    /**
     * @brief Load multi-part model asynchronously
     * @param base_directory Base directory containing model parts
     * @param part_pattern File pattern for parts (e.g., "part_*.stl")
     * @param priority Loading priority
     * @return Future for combined mesh
     */
    std::future<std::shared_ptr<geometry::Mesh>> load_multi_part_model_async(
        const std::string& base_directory,
        const std::string& part_pattern,
        LoadPriority priority = LoadPriority::NORMAL);

    /**
     * @brief Load multi-part model with manifest
     * @param manifest_file Path to manifest file
     * @param priority Loading priority
     * @return Future for combined mesh
     */
    std::future<std::shared_ptr<geometry::Mesh>> load_model_with_manifest_async(
        const std::string& manifest_file,
        LoadPriority priority = LoadPriority::NORMAL);

    /**
     * @brief Get loading progress
     * @return Progress from 0.0 to 1.0
     */
    double get_progress() const;

private:
    ParallelFileLoader& file_loader_;
    mutable std::mutex progress_mutex_;
    std::atomic<double> progress_;

    /**
     * @brief Combine multiple meshes into one
     * @param meshes Vector of meshes to combine
     * @return Combined mesh
     */
    std::shared_ptr<geometry::Mesh> combine_meshes(const std::vector<std::shared_ptr<geometry::Mesh>>& meshes);

    /**
     * @brief Parse manifest file
     * @param manifest_file Path to manifest file
     * @return Vector of file paths
     */
    std::vector<std::string> parse_manifest_file(const std::string& manifest_file) const;

    /**
     * @brief Find model parts matching pattern
     * @param base_directory Base directory
     * @param part_pattern File pattern
     * @return Vector of file paths
     */
    std::vector<std::string> find_model_parts(const std::string& base_directory,
                                             const std::string& part_pattern) const;
};

} // namespace io
} // namespace turbo_snail