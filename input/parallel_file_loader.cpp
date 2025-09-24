/**
 * @file parallel_file_loader.cpp
 * @brief Implementation of Parallel File Loading
 */

#include "parallel_file_loader.hpp"
#include "../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#include <fileapi.h>
#else
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace turbo_snail {
namespace io {

// ParallelFileLoader implementation

ParallelFileLoader::ParallelFileLoader(size_t max_concurrent_loads,
                                     size_t cache_size_mb,
                                     size_t streaming_threshold_mb)
    : max_concurrent_loads_(max_concurrent_loads),
      cache_size_bytes_(cache_size_mb * 1024 * 1024),
      streaming_threshold_bytes_(streaming_threshold_mb * 1024 * 1024),
      initialized_(false),
      shutdown_requested_(false),
      load_queue_([](const LoadTask& a, const LoadTask& b) {
          return compare_load_tasks(a, b);
      }) {}

ParallelFileLoader::~ParallelFileLoader() {
    shutdown();
}

bool ParallelFileLoader::initialize() {
    if (initialized_) {
        return true;
    }

    // Start worker threads
    worker_threads_.reserve(max_concurrent_loads_);
    for (size_t i = 0; i < max_concurrent_loads_; ++i) {
        worker_threads_.emplace_back(&ParallelFileLoader::worker_thread, this);
    }

    initialized_ = true;
    utils::Logger::instance().info("🚀 Parallel file loader initialized with " +
                                  std::to_string(max_concurrent_loads_) + " workers");

    return true;
}

void ParallelFileLoader::shutdown() {
    if (!initialized_) {
        return;
    }

    shutdown_requested_ = true;
    queue_condition_.notify_all();

    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    clear_cache();
    initialized_ = false;
    utils::Logger::instance().info("🛑 Parallel file loader shutdown");
}

std::future<FileLoadResult> ParallelFileLoader::load_file_async(const std::string& file_path, LoadPriority priority) {
    if (!initialized_) {
        std::promise<FileLoadResult> failed_promise;
        failed_promise.set_value(FileLoadResult{});
        return failed_promise.get_future();
    }

    // Check cache first
    {
        std::lock_guard<std::mutex> lock(cache_mutex_);
        auto it = file_cache_.find(file_path);
        if (it != file_cache_.end()) {
            std::lock_guard<std::mutex> stats_lock(stats_mutex_);
            statistics_.cache_hits++;

            std::promise<FileLoadResult> promise;
            promise.set_value(*it->second);
            return promise.get_future();
        }
    }

    LoadTask task(file_path, priority);
    auto future = task.promise.get_future();

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        load_queue_.push(std::move(task));
    }

    queue_condition_.notify_one();
    return future;
}

std::vector<std::future<FileLoadResult>> ParallelFileLoader::load_files_async(
    const std::vector<std::string>& file_paths,
    LoadPriority priority) {

    std::vector<std::future<FileLoadResult>> futures;
    futures.reserve(file_paths.size());

    for (const auto& file_path : file_paths) {
        futures.push_back(load_file_async(file_path, priority));
    }

    return futures;
}

FileLoadResult ParallelFileLoader::load_file_sync(const std::string& file_path) {
    if (!std::filesystem::exists(file_path)) {
        FileLoadResult result;
        result.success = false;
        result.file_path = file_path;
        result.error_message = "File not found: " + file_path;
        return result;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    FileFormat format = detect_file_format(file_path);
    FileLoadResult result;

    try {
        switch (format) {
            case FileFormat::STL:
                result = load_stl_file(file_path);
                break;
            case FileFormat::OBJ:
                result = load_obj_file(file_path);
                break;
            case FileFormat::THREE_MF:
                result = load_3mf_file(file_path);
                break;
            case FileFormat::PLY:
                result = load_ply_file(file_path);
                break;
            default:
                result.success = false;
                result.error_message = "Unsupported file format";
                break;
        }

        result.format = format;
        result.file_path = file_path;

        auto end_time = std::chrono::high_resolution_clock::now();
        result.load_time_ms = std::chrono::duration<double>(end_time - start_time).count() * 1000.0;

        if (result.success) {
            update_cache(result);
        }

        update_statistics(result.file_size_bytes, result.load_time_ms, false);

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("Exception during loading: ") + e.what();
    }

    return result;
}

bool ParallelFileLoader::stream_file_chunks(const std::string& file_path,
                                           size_t chunk_size_mb,
                                           std::function<void(const FileLoadResult&, bool is_last_chunk)> callback) {

    if (!initialized_ || !callback) {
        return false;
    }

    size_t file_size = std::filesystem::file_size(file_path);
    size_t chunk_size = chunk_size_mb * 1024 * 1024;

    if (file_size <= streaming_threshold_bytes_) {
        // File is small enough to load directly
        auto result = load_file_sync(file_path);
        callback(result, true);
        return result.success;
    }

    // Stream file in chunks
    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    std::vector<char> buffer(chunk_size);
    size_t total_read = 0;
    size_t chunk_index = 0;

    while (total_read < file_size) {
        size_t bytes_to_read = std::min(chunk_size, file_size - total_read);
        file.read(buffer.data(), bytes_to_read);
        size_t bytes_read = file.gcount();

        if (bytes_read == 0) {
            break;
        }

        // Create partial result for this chunk
        FileLoadResult chunk_result;
        chunk_result.success = true;
        chunk_result.file_path = file_path;
        chunk_result.format = detect_file_format(file_path);
        chunk_result.file_size_bytes = bytes_read;
        chunk_result.warnings.push_back("Chunk " + std::to_string(chunk_index) + " of streaming load");

        bool is_last_chunk = (total_read + bytes_read >= file_size);
        callback(chunk_result, is_last_chunk);

        total_read += bytes_read;
        chunk_index++;

        if (!is_last_chunk) {
            // Small delay between chunks to allow processing
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    file.close();
    return true;
}

FileFormat ParallelFileLoader::detect_file_format(const std::string& file_path) const {
    std::filesystem::path path(file_path);
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

    if (extension == ".stl") return FileFormat::STL;
    if (extension == ".obj") return FileFormat::OBJ;
    if (extension == ".3mf") return FileFormat::THREE_MF;
    if (extension == ".ply") return FileFormat::PLY;
    if (extension == ".step" || extension == ".stp") return FileFormat::STEP;

    return FileFormat::UNKNOWN;
}

bool ParallelFileLoader::is_file_cached(const std::string& file_path) const {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    return file_cache_.find(file_path) != file_cache_.end();
}

void ParallelFileLoader::clear_cache() {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    file_cache_.clear();
    file_metadata_.clear();
    utils::Logger::instance().info("🧹 File cache cleared");
}

FileLoadingStatistics ParallelFileLoader::get_statistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return statistics_;
}

void ParallelFileLoader::reset_statistics() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    statistics_ = FileLoadingStatistics();
}

void ParallelFileLoader::set_parameters(size_t max_concurrent_loads, size_t cache_size_mb, size_t streaming_threshold_mb) {
    max_concurrent_loads_ = max_concurrent_loads;
    cache_size_bytes_ = cache_size_mb * 1024 * 1024;
    streaming_threshold_bytes_ = streaming_threshold_mb * 1024 * 1024;

    utils::Logger::instance().info("⚙️ Loader parameters updated: max_concurrent=" +
                                  std::to_string(max_concurrent_loads) +
                                  ", cache_size=" + std::to_string(cache_size_mb) + "MB" +
                                  ", streaming_threshold=" + std::to_string(streaming_threshold_mb) + "MB");
}

size_t ParallelFileLoader::get_cache_size_bytes() const {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    size_t total_size = 0;

    for (const auto& [path, result] : file_cache_) {
        total_size += result->file_size_bytes;
    }

    return total_size;
}

size_t ParallelFileLoader::get_queue_size() const {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    return load_queue_.size();
}

void ParallelFileLoader::wait_for_all_loads() {
    while (true) {
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            if (load_queue_.empty()) {
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void ParallelFileLoader::worker_thread() {
    while (!shutdown_requested_) {
        LoadTask task;

        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            queue_condition_.wait(lock, [this]() {
                return shutdown_requested_ || !load_queue_.empty();
            });

            if (shutdown_requested_) {
                break;
            }

            if (!load_queue_.empty()) {
                task = std::move(const_cast<LoadTask&>(load_queue_.top()));
                load_queue_.pop();
            }
        }

        if (!task.file_path.empty()) {
            auto result = process_load_task(task);
            task.promise.set_value(result);
        }
    }
}

FileLoadResult ParallelFileLoader::process_load_task(const LoadTask& task) {
    // Check cache again (might have been loaded by another thread)
    {
        std::lock_guard<std::mutex> lock(cache_mutex_);
        auto it = file_cache_.find(task.file_path);
        if (it != file_cache_.end()) {
            std::lock_guard<std::mutex> stats_lock(stats_mutex_);
            statistics_.cache_hits++;
            return *it->second;
        }
    }

    auto start_time = std::chrono::high_resolution_clock::now();
    auto result = load_file_sync(task.file_path);

    {
        std::lock_guard<std::mutex> stats_lock(stats_mutex_);
        statistics_.cache_misses++;
        statistics_.parallel_loads++;
    }

    return result;
}

FileLoadResult ParallelFileLoader::load_stl_file(const std::string& file_path) {
    FileLoadResult result;

    try {
        std::ifstream file(file_path, std::ios::binary);
        if (!file.is_open()) {
            result.success = false;
            result.error_message = "Cannot open file: " + file_path;
            return result;
        }

        // Get file size
        file.seekg(0, std::ios::end);
        result.file_size_bytes = file.tellg();
        file.seekg(0, std::ios::beg);

        // Check if file is binary STL (starts with "solid" for ASCII)
        char header[6] = {0};
        file.read(header, 5);
        bool is_binary = (std::strncmp(header, "solid", 5) != 0);
        file.seekg(0, std::ios::beg);

        if (is_binary) {
            // Binary STL format
            file.seekg(80, std::ios::beg); // Skip header

            uint32_t triangle_count;
            file.read(reinterpret_cast<char*>(&triangle_count), sizeof(triangle_count));

            result.mesh = std::make_shared<geometry::Mesh>();
            result.mesh->triangles.reserve(triangle_count);

            for (uint32_t i = 0; i < triangle_count; ++i) {
                geometry::Triangle triangle;

                // Skip normal vector (3 floats)
                file.seekg(12, std::ios::cur);

                // Read vertices
                for (int j = 0; j < 3; ++j) {
                    float x, y, z;
                    file.read(reinterpret_cast<char*>(&x), sizeof(x));
                    file.read(reinterpret_cast<char*>(&y), sizeof(y));
                    file.read(reinterpret_cast<char*>(&z), sizeof(z));
                    triangle.vertices[j] = geometry::Point3D(x, y, z);
                }

                // Skip attribute byte count
                file.seekg(2, std::ios::cur);

                result.mesh->triangles.push_back(triangle);
            }

        } else {
            // ASCII STL format (simplified parser)
            result.mesh = std::make_shared<geometry::Mesh>();
            std::string line;
            geometry::Triangle current_triangle;
            int vertex_index = 0;

            while (std::getline(file, line)) {
                std::istringstream iss(line);
                std::string keyword;
                iss >> keyword;

                if (keyword == "vertex" && vertex_index < 3) {
                    float x, y, z;
                    iss >> x >> y >> z;
                    current_triangle.vertices[vertex_index] = geometry::Point3D(x, y, z);
                    vertex_index++;

                    if (vertex_index == 3) {
                        result.mesh->triangles.push_back(current_triangle);
                        vertex_index = 0;
                    }
                } else if (keyword == "endfacet") {
                    vertex_index = 0;
                }
            }
        }

        result.success = true;

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("STL loading failed: ") + e.what();
    }

    return result;
}

FileLoadResult ParallelFileLoader::load_obj_file(const std::string& file_path) {
    FileLoadResult result;

    try {
        std::ifstream file(file_path);
        if (!file.is_open()) {
            result.success = false;
            result.error_message = "Cannot open file: " + file_path;
            return result;
        }

        result.mesh = std::make_shared<geometry::Mesh>();
        std::vector<geometry::Point3D> vertices;
        std::vector<std::vector<int>> faces;

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string keyword;
            iss >> keyword;

            if (keyword == "v") {
                float x, y, z;
                iss >> x >> y >> z;
                vertices.emplace_back(x, y, z);
            } else if (keyword == "f") {
                std::vector<int> face_vertices;
                std::string vertex_str;
                while (iss >> vertex_str) {
                    // Handle vertex/texture/normal format
                    size_t slash_pos = vertex_str.find('/');
                    int vertex_index = std::stoi(vertex_str.substr(0, slash_pos));
                    face_vertices.push_back(vertex_index - 1); // OBJ is 1-indexed
                }

                if (face_vertices.size() >= 3) {
                    // Triangulate face (simplified)
                    for (size_t i = 1; i < face_vertices.size() - 1; ++i) {
                        geometry::Triangle triangle;
                        triangle.vertices[0] = vertices[face_vertices[0]];
                        triangle.vertices[1] = vertices[face_vertices[i]];
                        triangle.vertices[2] = vertices[face_vertices[i + 1]];
                        result.mesh->triangles.push_back(triangle);
                    }
                }
            }
        }

        result.success = true;
        result.file_size_bytes = std::filesystem::file_size(file_path);

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("OBJ loading failed: ") + e.what();
    }

    return result;
}

FileLoadResult ParallelFileLoader::load_3mf_file(const std::string& file_path) {
    FileLoadResult result;

    // Simplified 3MF loader - in production would use full 3MF parsing
    result.success = false;
    result.error_message = "3MF format not yet implemented";
    result.warnings.push_back("3MF support requires additional implementation");

    return result;
}

FileLoadResult ParallelFileLoader::load_ply_file(const std::string& file_path) {
    FileLoadResult result;

    // Simplified PLY loader - in production would use full PLY parsing
    result.success = false;
    result.error_message = "PLY format not yet implemented";
    result.warnings.push_back("PLY support requires additional implementation");

    return result;
}

bool ParallelFileLoader::should_stream_file(size_t file_size) const {
    return file_size > streaming_threshold_bytes_;
}

FileMetadata ParallelFileLoader::get_file_metadata(const std::string& file_path) const {
    FileMetadata metadata;
    metadata.file_path = file_path;

    try {
        auto path = std::filesystem::path(file_path);
        metadata.file_size = std::filesystem::file_size(file_path);
        metadata.last_modified = std::filesystem::last_write_time(file_path);
        metadata.format = detect_file_format(file_path);
        metadata.last_accessed = std::chrono::steady_clock::now();

        // Estimate triangle count based on file size
        switch (metadata.format) {
            case FileFormat::STL:
                // Binary STL: ~50 bytes per triangle, ASCII: ~150 bytes per triangle
                metadata.triangle_count_estimate = metadata.file_size / 75;
                break;
            case FileFormat::OBJ:
                // OBJ: variable, estimate ~100 bytes per triangle
                metadata.triangle_count_estimate = metadata.file_size / 100;
                break;
            default:
                metadata.triangle_count_estimate = metadata.file_size / 100;
                break;
        }

    } catch (const std::exception&) {
        // File access failed
    }

    return metadata;
}

void ParallelFileLoader::update_cache(const FileLoadResult& result) {
    if (!result.success || !result.mesh) {
        return;
    }

    std::lock_guard<std::mutex> lock(cache_mutex_);

    // Check if cache would exceed size limit
    size_t new_cache_size = get_cache_size_bytes() + result.file_size_bytes;
    if (new_cache_size > cache_size_bytes_) {
        evict_from_cache_if_needed();
    }

    // Add to cache
    file_cache_[result.file_path] = std::make_shared<FileLoadResult>(result);
    file_metadata_[result.file_path] = get_file_metadata(result.file_path);
}

void ParallelFileLoader::evict_from_cache_if_needed() {
    while (get_cache_size_bytes() > cache_size_bytes_ * 0.8 && !file_cache_.empty()) {
        // Find least recently accessed file
        auto lru_it = std::min_element(file_metadata_.begin(), file_metadata_.end(),
            [](const auto& a, const auto& b) {
                return a.second.last_accessed < b.second.last_accessed;
            });

        if (lru_it != file_metadata_.end()) {
            file_cache_.erase(lru_it->first);
            file_metadata_.erase(lru_it);
        }
    }
}

void ParallelFileLoader::update_statistics(size_t bytes_read, double load_time_ms, bool is_parallel) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    statistics_.total_files_loaded++;
    statistics_.total_bytes_read += bytes_read;

    if (statistics_.total_files_loaded == 1) {
        statistics_.average_load_time_ms = load_time_ms;
        statistics_.max_load_time_ms = load_time_ms;
    } else {
        statistics_.average_load_time_ms = (statistics_.average_load_time_ms * (statistics_.total_files_loaded - 1) + load_time_ms) / statistics_.total_files_loaded;
        statistics_.max_load_time_ms = std::max(statistics_.max_load_time_ms, load_time_ms);
    }

    if (is_parallel) {
        statistics_.parallel_loads++;
    } else {
        statistics_.sequential_loads++;
    }
}

bool ParallelFileLoader::compare_load_tasks(const LoadTask& a, const LoadTask& b) {
    if (a.priority != b.priority) {
        return a.priority < b.priority; // Higher priority first
    }
    return a.submit_time > b.submit_time; // Earlier tasks first
}

// MultiPartModelLoader implementation

MultiPartModelLoader::MultiPartModelLoader(ParallelFileLoader& file_loader)
    : file_loader_(file_loader), progress_(0.0) {}

std::future<std::shared_ptr<geometry::Mesh>> MultiPartModelLoader::load_multi_part_model_async(
    const std::string& base_directory,
    const std::string& part_pattern,
    LoadPriority priority) {

    auto file_paths = find_model_parts(base_directory, part_pattern);
    if (file_paths.empty()) {
        std::promise<std::shared_ptr<geometry::Mesh>> promise;
        promise.set_value(nullptr);
        return promise.get_future();
    }

    return load_model_with_manifest_async(file_paths, priority);
}

std::future<std::shared_ptr<geometry::Mesh>> MultiPartModelLoader::load_model_with_manifest_async(
    const std::string& manifest_file,
    LoadPriority priority) {

    auto file_paths = parse_manifest_file(manifest_file);
    if (file_paths.empty()) {
        std::promise<std::shared_ptr<geometry::Mesh>> promise;
        promise.set_value(nullptr);
        return promise.get_future();
    }

    return load_model_with_manifest_async(file_paths, priority);
}

double MultiPartModelLoader::get_progress() const {
    return progress_.load();
}

std::shared_ptr<geometry::Mesh> MultiPartModelLoader::combine_meshes(
    const std::vector<std::shared_ptr<geometry::Mesh>>& meshes) {

    if (meshes.empty()) {
        return nullptr;
    }

    auto combined_mesh = std::make_shared<geometry::Mesh>();

    for (const auto& mesh : meshes) {
        if (mesh) {
            size_t start_index = combined_mesh->triangles.size();
            combined_mesh->triangles.insert(combined_mesh->triangles.end(),
                                           mesh->triangles.begin(), mesh->triangles.end());
        }
    }

    return combined_mesh;
}

std::vector<std::string> MultiPartModelLoader::parse_manifest_file(const std::string& manifest_file) const {
    std::vector<std::string> file_paths;

    try {
        std::ifstream file(manifest_file);
        if (!file.is_open()) {
            return file_paths;
        }

        std::string line;
        while (std::getline(file, line)) {
            // Remove comments and whitespace
            line.erase(std::find_if(line.rbegin(), line.rend(), [](int ch) {
                return !std::isspace(ch);
            }).base(), line.end());

            if (!line.empty() && line[0] != '#') {
                file_paths.push_back(line);
            }
        }

    } catch (const std::exception&) {
        // File parsing failed
    }

    return file_paths;
}

std::vector<std::string> MultiPartModelLoader::find_model_parts(
    const std::string& base_directory,
    const std::string& part_pattern) const {

    std::vector<std::string> file_paths;

    try {
        for (const auto& entry : std::filesystem::directory_iterator(base_directory)) {
            if (entry.is_regular_file()) {
                std::string filename = entry.path().filename().string();
                // Simple pattern matching (could be enhanced with regex)
                if (filename.find(part_pattern) != std::string::npos) {
                    file_paths.push_back(entry.path().string());
                }
            }
        }

        // Sort files for consistent loading order
        std::sort(file_paths.begin(), file_paths.end());

    } catch (const std::exception&) {
        // Directory access failed
    }

    return file_paths;
}

std::future<std::shared_ptr<geometry::Mesh>> MultiPartModelLoader::load_model_with_manifest_async(
    const std::vector<std::string>& file_paths,
    LoadPriority priority) {

    std::shared_ptr<std::promise<std::shared_ptr<geometry::Mesh>>> promise =
        std::make_shared<std::promise<std::shared_ptr<geometry::Mesh>>>();
    auto future = promise->get_future();

    // Load all files in parallel
    auto futures = file_loader_.load_files_async(file_paths, priority);

    // Process results when all loads complete
    std::thread([this, futures = std::move(futures), promise]() mutable {
        std::vector<std::shared_ptr<geometry::Mesh>> meshes;
        meshes.reserve(futures.size());

        for (size_t i = 0; i < futures.size(); ++i) {
            try {
                auto result = futures[i].get();
                if (result.success && result.mesh) {
                    meshes.push_back(result.mesh);
                }
                progress_.store(static_cast<double>(i + 1) / futures.size());
            } catch (const std::exception&) {
                // Loading failed for this part
            }
        }

        auto combined_mesh = combine_meshes(meshes);
        promise->set_value(combined_mesh);

    }).detach();

    return future;
}

} // namespace io
} // namespace turbo_snail