/**
 * @file high_performance_file_loader.hpp
 * @brief High-Performance File I/O and Memory Optimization
 *
 * Implements advanced file loading optimizations:
 * - Memory-mapped file I/O
 * - Asynchronous file loading
 * - Format-specific parsers
 * - Intelligent caching
 */

#pragma once

#include "../input/mesh.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <string>
#include <vector>
#include <memory>
#include <fstream>
#include <filesystem>
#include <unordered_map>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <Windows.h>
#include <memoryapi.h>
#include <fileapi.h>

namespace turbo_snail {
namespace io {

/**
 * @brief Memory-mapped file reader for high-performance I/O
 */
class MemoryMappedFile {
private:
    HANDLE file_handle_{INVALID_HANDLE_VALUE};
    HANDLE mapping_handle_{NULL};
    void* mapped_data_{nullptr};
    size_t file_size_{0};
    std::string filename_;
    bool is_mapped_{false};

public:
    MemoryMappedFile() = default;

    ~MemoryMappedFile() {
        unmap();
    }

    bool map(const std::string& filename) {
        unmap(); // Close any existing mapping

        filename_ = filename;

        // Open file
        file_handle_ = CreateFileA(
            filename.c_str(),
            GENERIC_READ,
            FILE_SHARE_READ,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
            NULL
        );

        if (file_handle_ == INVALID_HANDLE_VALUE) {
            utils::Logger::instance().error("Failed to open file: " + filename);
            return false;
        }

        // Get file size
        LARGE_INTEGER file_size;
        if (!GetFileSizeEx(file_handle_, &file_size)) {
            CloseHandle(file_handle_);
            file_handle_ = INVALID_HANDLE_VALUE;
            return false;
        }

        file_size_ = static_cast<size_t>(file_size.QuadPart);

        // Create file mapping
        mapping_handle_ = CreateFileMappingA(
            file_handle_,
            NULL,
            PAGE_READONLY,
            0, 0,
            NULL
        );

        if (mapping_handle_ == NULL) {
            CloseHandle(file_handle_);
            file_handle_ = INVALID_HANDLE_VALUE;
            return false;
        }

        // Map view of file
        mapped_data_ = MapViewOfFile(
            mapping_handle_,
            FILE_MAP_READ,
            0, 0,
            0
        );

        if (mapped_data_ == NULL) {
            CloseHandle(mapping_handle_);
            mapping_handle_ = NULL;
            CloseHandle(file_handle_);
            file_handle_ = INVALID_HANDLE_VALUE;
            return false;
        }

        is_mapped_ = true;
        return true;
    }

    void unmap() {
        if (mapped_data_) {
            UnmapViewOfFile(mapped_data_);
            mapped_data_ = nullptr;
        }

        if (mapping_handle_ != NULL) {
            CloseHandle(mapping_handle_);
            mapping_handle_ = NULL;
        }

        if (file_handle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(file_handle_);
            file_handle_ = INVALID_HANDLE_VALUE;
        }

        is_mapped_ = false;
        file_size_ = 0;
    }

    const void* data() const { return mapped_data_; }
    size_t size() const { return file_size_; }
    bool is_mapped() const { return is_mapped_; }

    // Access data with bounds checking
    template<typename T>
    const T* get_data_at(size_t offset) const {
        if (!is_mapped_ || offset + sizeof(T) > file_size_) {
            return nullptr;
        }
        return static_cast<const T*>(static_cast<const char*>(mapped_data_) + offset);
    }

    // Get string view of data range
    std::string_view get_string_view(size_t offset, size_t length) const {
        if (!is_mapped_ || offset + length > file_size_) {
            return std::string_view();
        }
        return std::string_view(static_cast<const char*>(mapped_data_) + offset, length);
    }
};

/**
 * @brief High-performance STL parser using memory mapping
 */
class OptimizedSTLParser {
private:
    struct alignas(32) STLEntry {
        float normal[3];
        float v1[3], v2[3], v3[3];
        uint16_t attribute;
    };

public:
    struct ParseResult {
        geometry::Mesh mesh;
        size_t triangles_parsed{0};
        double parse_time_ms{0.0};
        bool is_binary{false};
    };

    ParseResult parse_stl(const std::string& filename) {
        ParseResult result;
        auto start_time = utils::PerformanceTimer::now();

        MemoryMappedFile mapped_file;
        if (!mapped_file.map(filename)) {
            utils::Logger::instance().error("Failed to memory-map STL file: " + filename);
            return result;
        }

        // Determine if binary or ASCII
        result.is_binary = detect_binary_stl(mapped_file);

        if (result.is_binary) {
            parse_binary_stl(mapped_file, result);
        } else {
            parse_ascii_stl(mapped_file, result);
        }

        result.parse_time_ms = utils::PerformanceTimer::elapsed(start_time) * 1000.0;

        utils::Logger::instance().info("🚀 Parsed STL: " + std::to_string(result.triangles_parsed) +
                                     " triangles in " + std::to_string(result.parse_time_ms) + "ms" +
                                     " (" + (result.is_binary ? "binary" : "ASCII") + ")");

        return result;
    }

private:
    bool detect_binary_stl(const MemoryMappedFile& file) {
        if (file.size() < 84) return false;

        // Binary STL has 80-byte header followed by 4-byte triangle count
        const uint32_t* triangle_count_ptr = file.get_data_at<uint32_t>(80);
        if (!triangle_count_ptr) return false;

        uint32_t triangle_count = *triangle_count_ptr;
        size_t expected_size = 84 + triangle_count * 50;

        // Allow small tolerance for file size differences
        return file.size() >= expected_size - 4 && file.size() <= expected_size + 4;
    }

    void parse_binary_stl(const MemoryMappedFile& file, ParseResult& result) {
        if (file.size() < 84) return;

        const uint32_t* triangle_count_ptr = file.get_data_at<uint32_t>(80);
        if (!triangle_count_ptr) return;

        uint32_t triangle_count = *triangle_count_ptr;
        result.mesh.triangles.reserve(triangle_count);

        // Parse triangles using aligned memory access
        size_t data_offset = 84; // Skip header and triangle count

        for (uint32_t i = 0; i < triangle_count; ++i) {
            const STLEntry* entry = file.get_data_at<STLEntry>(data_offset + i * 50);
            if (!entry) break;

            // Create triangle directly from memory-mapped data
            geometry::Point3D v1(entry->v1[0], entry->v1[1], entry->v1[2]);
            geometry::Point3D v2(entry->v2[0], entry->v2[1], entry->v2[2]);
            geometry::Point3D v3(entry->v3[0], entry->v3[1], entry->v3[2]);

            result.mesh.triangles.emplace_back(v1, v2, v3);
            result.triangles_parsed++;
        }

        result.mesh.calculate_bounds();
    }

    void parse_ascii_stl(const MemoryMappedFile& file, ParseResult& result) {
        std::string_view file_data(static_cast<const char*>(file.data()), file.size());

        // Optimized ASCII parsing using string_view
        size_t pos = 0;
        while (pos < file_data.size()) {
            // Find next "facet" keyword
            size_t facet_pos = file_data.find("facet", pos);
            if (facet_pos == std::string_view::npos) break;

            // Parse three vertices
            std::vector<geometry::Point3D> vertices;
            size_t vertex_pos = facet_pos;

            for (int i = 0; i < 3; ++i) {
                size_t vertex_start = file_data.find("vertex", vertex_pos);
                if (vertex_start == std::string_view::npos) break;

                // Parse vertex coordinates
                size_t coords_start = vertex_start + 6; // Skip "vertex"
                while (coords_start < file_data.size() && std::isspace(file_data[coords_start])) {
                    coords_start++;
                }

                if (coords_start >= file_data.size()) break;

                // Find coordinate values
                size_t x_end = file_data.find_first_of(" \t\r\n", coords_start);
                if (x_end == std::string_view::npos) break;

                size_t y_start = x_end + 1;
                while (y_start < file_data.size() && std::isspace(file_data[y_start])) {
                    y_start++;
                }

                size_t y_end = file_data.find_first_of(" \t\r\n", y_start);
                if (y_end == std::string_view::npos) break;

                size_t z_start = y_end + 1;
                while (z_start < file_data.size() && std::isspace(file_data[z_start])) {
                    z_start++;
                }

                size_t z_end = file_data.find_first_of(" \t\r\n", z_start);

                // Parse coordinates
                try {
                    float x = std::stof(std::string(file_data.substr(coords_start, x_end - coords_start)));
                    float y = std::stof(std::string(file_data.substr(y_start, y_end - y_start)));
                    float z = std::stof(std::string(file_data.substr(z_start, z_end - z_start)));

                    vertices.emplace_back(x, y, z);
                    vertex_pos = z_end;
                } catch (...) {
                    break;
                }
            }

            if (vertices.size() == 3) {
                result.mesh.triangles.emplace_back(vertices[0], vertices[1], vertices[2]);
                result.triangles_parsed++;
            }

            pos = facet_pos + 5; // Move past "facet"
        }

        result.mesh.calculate_bounds();
    }
};

/**
 * @brief Asynchronous file loader with progress tracking
 */
class AsyncFileLoader {
private:
    struct LoadTask {
        std::string filename;
        std::promise<geometry::Mesh> promise;
        std::function<void(double)> progress_callback;
        std::atomic<double> progress{0.0};
        std::atomic<bool> completed{false};
        std::atomic<bool> cancelled{false};
    };

    std::queue<std::shared_ptr<LoadTask>> task_queue_;
    std::mutex queue_mutex_;
    std::condition_variable work_available_;
    std::atomic<bool> shutdown_{false};

    std::vector<std::thread> worker_threads_;
    std::atomic<size_t> active_tasks_{0};
    std::atomic<size_t> completed_tasks_{0};

    // Performance metrics
    std::atomic<double> total_load_time_{0.0};
    std::atomic<size_t> total_bytes_loaded_{0};

public:
    AsyncFileLoader(size_t num_workers = 2) {
        for (size_t i = 0; i < num_workers; ++i) {
            worker_threads_.emplace_back(&AsyncFileLoader::worker_loop, this);
        }
    }

    ~AsyncFileLoader() {
        shutdown_ = true;
        work_available_.notify_all();

        for (auto& worker : worker_threads_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    std::future<geometry::Mesh> load_file_async(
        const std::string& filename,
        std::function<void(double)> progress_callback = nullptr) {

        auto task = std::make_shared<LoadTask>();
        task->filename = filename;
        task->progress_callback = progress_callback;

        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            task_queue_.push(task);
        }

        work_available_.notify_one();
        return task->promise.get_future();
    }

    size_t get_active_task_count() const { return active_tasks_.load(); }
    size_t get_completed_task_count() const { return completed_tasks_.load(); }
    double get_average_load_time() const { return total_load_time_.load(); }

private:
    void worker_loop() {
        while (!shutdown_) {
            std::shared_ptr<LoadTask> task;

            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                work_available_.wait(lock, [this] {
                    return !task_queue_.empty() || shutdown_;
                });

                if (shutdown_ && task_queue_.empty()) {
                    break;
                }

                task = task_queue_.front();
                task_queue_.pop();
            }

            if (!task->cancelled) {
                active_tasks_++;
                auto start_time = utils::PerformanceTimer::now();

                try {
                    auto result = load_file_with_progress(task);
                    task->promise.set_value(result);
                } catch (...) {
                    task->promise.set_exception(std::current_exception());
                }

                auto end_time = utils::PerformanceTimer::now();
                double load_time = std::chrono::duration<double>(end_time - start_time).count();

                total_load_time_ += load_time;
                task->completed = true;
                active_tasks_--;
                completed_tasks_++;
            }
        }
    }

    geometry::Mesh load_file_with_progress(std::shared_ptr<LoadTask> task) {
        // Use optimized STL parser
        OptimizedSTLParser parser;
        auto parse_result = parser.parse_stl(task->filename);

        // Update progress
        if (task->progress_callback) {
            task->progress_callback(1.0);
        }

        task->progress.store(1.0);

        // Update metrics
        try {
            uint64_t file_size = std::filesystem::file_size(task->filename);
            total_bytes_loaded_ += file_size;
        } catch (...) {
            // Ignore file size errors
        }

        return std::move(parse_result.mesh);
    }
};

/**
 * @brief Intelligent file cache with LRU eviction
 */
class FileCache {
private:
    struct CacheEntry {
        geometry::Mesh mesh;
        std::filesystem::file_time_type last_access;
        std::chrono::steady_clock::time_point cache_time;
        size_t memory_usage;
        uint64_t file_size;
        std::string filename;
    };

    std::unordered_map<std::string, CacheEntry> cache_;
    std::mutex cache_mutex_;

    // Cache configuration
    const size_t max_memory_mb_{512}; // 512MB cache
    const size_t max_files_{100};      // Max 100 files
    std::atomic<size_t> current_memory_usage_{0};
    std::atomic<size_t> current_file_count_{0};

    // Performance metrics
    std::atomic<uint64_t> cache_hits_{0};
    std::atomic<uint64_t> cache_misses_{0};

public:
    bool contains(const std::string& filename) {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        auto it = cache_.find(filename);
        if (it != cache_.end()) {
            // Update last access time
            it->second.last_access = std::filesystem::last_write_time(filename);
            it->second.last_access = std::chrono::steady_clock::now();
            cache_hits_++;
            return true;
        }

        cache_misses_++;
        return false;
    }

    geometry::Mesh get(const std::string& filename) {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        auto it = cache_.find(filename);
        if (it != cache_.end()) {
            it->second.last_access = std::chrono::steady_clock::now();
            return it->second.mesh;
        }

        return geometry::Mesh{};
    }

    void put(const std::string& filename, const geometry::Mesh& mesh) {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        // Calculate memory usage
        size_t mesh_memory = calculate_mesh_memory_usage(mesh);
        uint64_t file_size = 0;

        try {
            file_size = std::filesystem::file_size(filename);
        } catch (...) {
            // Use mesh memory as fallback
            file_size = mesh_memory;
        }

        // Evict if necessary
        while ((current_memory_usage_ + mesh_memory > max_memory_mb_ * 1024 * 1024) ||
               (current_file_count_ >= max_files_)) {
            if (!evict_lru_entry()) break;
        }

        // Create cache entry
        CacheEntry entry;
        entry.mesh = mesh;
        entry.last_access = std::chrono::steady_clock::now();
        entry.cache_time = std::chrono::steady_clock::now();
        entry.memory_usage = mesh_memory;
        entry.file_size = file_size;
        entry.filename = filename;

        cache_[filename] = entry;
        current_memory_usage_ += mesh_memory;
        current_file_count_++;

        utils::Logger::instance().debug("📦 Cached file: " + filename +
                                     " (" + std::to_string(mesh_memory / 1024 / 1024) + "MB)");
    }

    void remove(const std::string& filename) {
        std::lock_guard<std::mutex> lock(cache_mutex_);

        auto it = cache_.find(filename);
        if (it != cache_.end()) {
            current_memory_usage_ -= it->second.memory_usage;
            current_file_count_--;
            cache_.erase(it);
        }
    }

    void clear() {
        std::lock_guard<std::mutex> lock(cache_mutex_);
        cache_.clear();
        current_memory_usage_ = 0;
        current_file_count_ = 0;
    }

    double get_hit_rate() const {
        uint64_t total = cache_hits_ + cache_misses_;
        return total > 0 ? static_cast<double>(cache_hits_.load()) / total : 0.0;
    }

    size_t get_memory_usage_mb() const { return current_memory_usage_.load() / (1024 * 1024); }
    size_t get_file_count() const { return current_file_count_.load(); }

private:
    size_t calculate_mesh_memory_usage(const geometry::Mesh& mesh) {
        size_t usage = sizeof(mesh);
        usage += sizeof(geometry::Triangle) * mesh.triangles.capacity();
        usage += sizeof(geometry::BoundingBox);
        return usage;
    }

    bool evict_lru_entry() {
        if (cache_.empty()) return false;

        // Find least recently used entry
        auto lru_it = cache_.begin();
        auto lru_time = lru_it->second.last_access;

        for (auto it = cache_.begin(); it != cache_.end(); ++it) {
            if (it->second.last_access < lru_time) {
                lru_it = it;
                lru_time = it->second.last_access;
            }
        }

        current_memory_usage_ -= lru_it->second.memory_usage;
        current_file_count_--;
        cache_.erase(lru_it);
        return true;
    }
};

/**
 * @brief High-performance file loader combining all optimizations
 */
class HighPerformanceFileLoader {
private:
    std::unique_ptr<OptimizedSTLParser> stl_parser_;
    std::unique_ptr<AsyncFileLoader> async_loader_;
    std::unique_ptr<FileCache> file_cache_;

    // Performance metrics
    struct Metrics {
        std::atomic<size_t> files_loaded{0};
        std::atomic<size_t> total_triangles_loaded{0};
        std::atomic<double> total_load_time{0.0};
        std::atomic<uint64_t> total_bytes_loaded{0};
    } metrics_;

public:
    HighPerformanceFileLoader() {
        stl_parser_ = std::make_unique<OptimizedSTLParser>();
        async_loader_ = std::make_unique<AsyncFileLoader>();
        file_cache_ = std::make_unique<FileCache>();
    }

    ~HighPerformanceFileLoader() = default;

    geometry::Mesh load_file(const std::string& filename, bool use_cache = true) {
        auto start_time = utils::PerformanceTimer::now();

        // Check cache first
        if (use_cache && file_cache_->contains(filename)) {
            auto mesh = file_cache_->get(filename);
            if (!mesh.triangles.empty()) {
                double load_time = utils::PerformanceTimer::elapsed(start_time);
                metrics_.files_loaded++;
                metrics_.total_load_time += load_time;
                utils::Logger::instance().info("⚡ Cache hit for: " + filename);
                return mesh;
            }
        }

        // Load from disk
        auto parse_result = stl_parser_->parse_stl(filename);
        metrics_.files_loaded++;
        metrics_.total_triangles_loaded += parse_result.triangles_parsed;
        metrics_.total_load_time += parse_result.parse_time_ms / 1000.0;

        try {
            uint64_t file_size = std::filesystem::file_size(filename);
            metrics_.total_bytes_loaded += file_size;
        } catch (...) {
            // Ignore file size errors
        }

        // Cache the result
        if (use_cache && !parse_result.mesh.triangles.empty()) {
            file_cache_->put(filename, parse_result.mesh);
        }

        return std::move(parse_result.mesh);
    }

    std::future<geometry::Mesh> load_file_async(
        const std::string& filename,
        std::function<void(double)> progress_callback = nullptr) {

        return async_loader_->load_file_async(filename, progress_callback);
    }

    void prefetch_file(const std::string& filename) {
        // Load file in background to warm up cache
        auto future = load_file_async(filename);
        // Don't wait for completion
    }

    void invalidate_cache(const std::string& filename) {
        file_cache_->remove(filename);
    }

    void clear_cache() {
        file_cache_->clear();
    }

    Metrics get_metrics() const { return metrics_; }

    double get_cache_hit_rate() const { return file_cache_->get_hit_rate(); }
    size_t get_cache_memory_usage_mb() const { return file_cache_->get_memory_usage_mb(); }
    size_t get_async_task_count() const { return async_loader_->get_active_task_count(); }

    void log_performance_summary() const {
        utils::Logger::instance().info("📊 File Loader Performance:");
        utils::Logger::instance().info("   Files loaded: " + std::to_string(metrics_.files_loaded.load()));
        utils::Logger::instance().info("   Triangles loaded: " + std::to_string(metrics_.total_triangles_loaded.load()));
        utils::Logger::instance().info("   Total load time: " + std::to_string(metrics_.total_load_time.load()) + "s");
        utils::Logger::instance().info("   Cache hit rate: " + std::to_string(get_cache_hit_rate() * 100) + "%");
        utils::Logger::instance().info("   Cache memory: " + std::to_string(get_cache_memory_usage_mb()) + "MB");
    }
};

} // namespace io
} // namespace turbo_snail