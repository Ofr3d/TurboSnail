/**
 * @file batch_loader.cpp
 * @brief Implementation of multi-file batch loading system
 */

#include "batch_loader.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <random>
#include <thread>

namespace turbo_snail {
namespace io {

namespace fs = std::filesystem;

// Helper function to generate random IDs
std::string generate_random_id(size_t length = 8) {
    static const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    static std::random_device rd;
    static std::mt19937 generator(rd());
    static std::uniform_int_distribution<int> distribution(0, sizeof(charset) - 2);

    std::string result;
    result.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        result += charset[distribution(generator)];
    }
    return result;
}

// Helper logging function
void log_batch_message(const std::string& message, utils::LogLevel level = utils::LogLevel::INFO) {
    utils::Logger& logger = utils::Logger::instance();
    switch (level) {
        case utils::LogLevel::DEBUG:
            logger.debug(message);
            break;
        case utils::LogLevel::INFO:
            logger.info(message);
            break;
        case utils::LogLevel::WARN:
            logger.warn(message);
            break;
        case utils::LogLevel::ERR:
            logger.error(message);
            break;
    }
}

BatchLoader::BatchLoader(const BatchConfig& config)
    : config_(config), single_file_loader_() {

    // Initialize supported extensions
    supported_extensions_ = single_file_loader_.get_supported_extensions();

    // Start worker threads
    start_worker_threads();

    log_batch_message("BatchLoader initialized with " + std::to_string(config_.max_concurrent_files) +
                      " worker threads, max " + std::to_string(config_.max_concurrent_files) + " concurrent files");
}

BatchLoader::~BatchLoader() {
    // Signal worker threads to shutdown
    shutdown_requested_.store(true);
    condition_.notify_all();

    // Wait for worker threads to finish
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    log_batch_message("BatchLoader shutdown complete");
}

// Main batch processing methods
std::string BatchLoader::start_batch(const std::vector<std::string>& file_paths) {
    return start_batch_with_filter(file_paths, FileFilter{});
}

std::string BatchLoader::start_batch_with_filter(const std::vector<std::string>& file_paths,
                                                 const FileFilter& filter) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Generate batch ID
    std::string batch_id = "batch_" + generate_random_id();

    // Validate and filter files
    std::vector<std::string> valid_files = validate_file_list(file_paths);
    std::vector<std::string> filtered_files;

    for (const auto& file_path : valid_files) {
        if (apply_file_filter(file_path, filter)) {
            filtered_files.push_back(file_path);
        }
    }

    if (filtered_files.empty()) {
        log_batch_message("No valid files found for batch processing", utils::LogLevel::WARN);
        return "";
    }

    // Check batch limits
    if (filtered_files.size() > static_cast<size_t>(config_.max_files_per_batch)) {
        LOG_WARN("Batch size exceeds maximum ({} > {}), truncating",
                 filtered_files.size(), config_.max_files_per_batch);
        filtered_files.resize(config_.max_files_per_batch);
    }

    // Create batch result
    BatchResult batch_result;
    batch_result.batch_id = batch_id;
    batch_result.file_statuses.reserve(filtered_files.size());

    // Create file entries
    for (const auto& file_path : filtered_files) {
        std::string file_id = generate_file_id();

        FileUploadStatus status;
        status.filename = fs::path(file_path).filename().string();
        status.original_path = file_path;
        status.file_size_bytes = fs::file_size(file_path);
        status.state = FileUploadStatus::State::PENDING;

        // Update batch statistics
        batch_result.stats.total_files++;
        batch_result.stats.total_size_mb += status.file_size_bytes / (1024.0 * 1024.0);

        batch_result.file_statuses.push_back(status);
        files_[file_id] = status;
        processing_queue_.push(file_id);
    }

    batches_[batch_id] = batch_result;

    log_batch_message("Started batch " + batch_id + " with " + std::to_string(filtered_files.size()) + " files (total size: " + std::to_string(batch_result.stats.total_size_mb) + "MB)");

    // Start processing
    condition_.notify_all();

    return batch_id;
}

// Individual file management
std::string BatchLoader::add_file_to_batch(const std::string& file_path,
                                           BatchPriority priority) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Validate file
    if (!validate_file(file_path)) {
        LOG_ERROR("Invalid file: {}", file_path);
        return "";
    }

    // Generate file ID
    std::string file_id = generate_file_id();

    // Create file status
    FileUploadStatus status;
    status.filename = fs::path(file_path).filename().string();
    status.original_path = file_path;
    status.file_size_bytes = fs::file_size(file_path);
    status.state = FileUploadStatus::State::PENDING;

    files_[file_id] = status;
    processing_queue_.push(file_id);

    LOG_DEBUG("Added file to batch: {} (ID: {})", file_path, file_id);

    condition_.notify_all();
    return file_id;
}

bool BatchLoader::remove_file_from_batch(const std::string& file_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = files_.find(file_id);
    if (it == files_.end()) {
        return false;
    }

    // Cancel if currently processing
    if (it->second.state == FileUploadStatus::State::PROCESSING) {
        it->second.state = FileUploadStatus::State::CANCELLED;
    }

    files_.erase(it);
    return true;
}

bool BatchLoader::cancel_file_processing(const std::string& file_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = files_.find(file_id);
    if (it == files_.end()) {
        return false;
    }

    if (it->second.state == FileUploadStatus::State::PROCESSING) {
        it->second.state = FileUploadStatus::State::CANCELLED;
        LOG_INFO("Cancelled processing for file: {}", it->second.filename);
        return true;
    }

    return false;
}

// Batch control methods
bool BatchLoader::pause_batch(const std::string& batch_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = batches_.find(batch_id);
    if (it == batches_.end()) {
        return false;
    }

    // Implementation would require pause state in batch result
    LOG_INFO("Pausing batch: {}", batch_id);
    return true;
}

bool BatchLoader::resume_batch(const std::string& batch_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = batches_.find(batch_id);
    if (it == batches_.end()) {
        return false;
    }

    // Implementation would require resume logic
    LOG_INFO("Resuming batch: {}", batch_id);
    condition_.notify_all();
    return true;
}

bool BatchLoader::cancel_batch(const std::string& batch_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = batches_.find(batch_id);
    if (it == batches_.end()) {
        return false;
    }

    // Cancel all files in the batch
    for (auto& file_status : it->second.file_statuses) {
        if (file_status.state == FileUploadStatus::State::PROCESSING ||
            file_status.state == FileUploadStatus::State::PENDING) {
            file_status.state = FileUploadStatus::State::CANCELLED;
        }
    }

    it->second.success = false;
    it->second.error_message = "Batch cancelled by user";

    LOG_INFO("Cancelled batch: {}", batch_id);
    return true;
}

// Query methods
BatchResult BatchLoader::get_batch_result(const std::string& batch_id) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = batches_.find(batch_id);
    if (it == batches_.end()) {
        return BatchResult{};
    }

    // Update progress
    update_batch_progress(batch_id);

    return it->second;
}

FileUploadStatus BatchLoader::get_file_status(const std::string& file_id) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = files_.find(file_id);
    if (it == files_.end()) {
        return FileUploadStatus{};
    }

    return it->second;
}

std::vector<std::string> BatchLoader::get_active_batches() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::string> active_batches;
    for (const auto& [batch_id, batch_result] : batches_) {
        bool is_active = false;
        for (const auto& file_status : batch_result.file_statuses) {
            if (file_status.state == FileUploadStatus::State::PENDING ||
                file_status.state == FileUploadStatus::State::PROCESSING ||
                file_status.state == FileUploadStatus::State::UPLOADING) {
                is_active = true;
                break;
            }
        }

        if (is_active) {
            active_batches.push_back(batch_id);
        }
    }

    return active_batches;
}

// Progress and monitoring
double BatchLoader::get_batch_progress(const std::string& batch_id) const {
    auto batch_result = get_batch_result(batch_id);
    return batch_result.overall_progress;
}

double BatchLoader::get_overall_progress() const {
    std::lock_guard<std::mutex> lock(mutex_);

    if (batches_.empty()) {
        return 0.0;
    }

    double total_progress = 0.0;
    int active_batches = 0;

    for (const auto& [batch_id, batch_result] : batches_) {
        double progress = get_batch_progress(batch_id);
        if (progress > 0.0 && progress < 1.0) {
            total_progress += progress;
            active_batches++;
        }
    }

    return active_batches > 0 ? total_progress / active_batches : 1.0;
}

BatchStats BatchLoader::get_batch_stats(const std::string& batch_id) const {
    auto batch_result = get_batch_result(batch_id);
    return batch_result.stats;
}

// Configuration methods
void BatchLoader::set_config(const BatchConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    config_ = config;
}

const BatchConfig& BatchLoader::get_config() const {
    return config_;
}

void BatchLoader::set_progress_callback(std::function<void(const std::string&, double)> callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    batch_progress_callback_ = callback;
}

void BatchLoader::set_file_progress_callback(std::function<void(const std::string&, double)> callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    file_progress_callback_ = callback;
}

// Utility methods
std::vector<std::string> BatchLoader::validate_file_list(const std::vector<std::string>& file_paths) const {
    std::vector<std::string> valid_files;

    for (const auto& file_path : file_paths) {
        try {
            if (validate_file(file_path)) {
                valid_files.push_back(file_path);
            } else {
                LOG_WARN("Invalid file: {}", file_path);
            }
        } catch (const std::exception& e) {
            LOG_ERROR("Error validating file {}: {}", file_path, e.what());
        }
    }

    return valid_files;
}

bool BatchLoader::is_file_supported(const std::string& filename) const {
    std::string ext = fs::path(filename).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    return std::find(supported_extensions_.begin(), supported_extensions_.end(), ext) !=
           supported_extensions_.end();
}

std::vector<std::string> BatchLoader::get_supported_formats() const {
    return supported_extensions_;
}

// Export and reporting
bool BatchLoader::export_batch_report(const std::string& batch_id, const std::string& filename) const {
    auto batch_result = get_batch_result(batch_id);
    auto summary = generate_batch_summary(batch_id);

    try {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        file << summary;
        file.close();
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to export batch report: {}", e.what());
        return false;
    }
}

std::string BatchLoader::generate_batch_summary(const std::string& batch_id) const {
    auto batch_result = get_batch_result(batch_id);
    const auto& stats = batch_result.stats;

    std::stringstream ss;
    ss << "TurboSnail Batch Processing Report\n";
    ss << "=====================================\n\n";
    ss << "Batch ID: " << batch_id << "\n";
    ss << "Status: " << (batch_result.success ? "SUCCESS" : "FAILED") << "\n";
    ss << "Overall Progress: " << static_cast<int>(batch_result.overall_progress * 100.0) << "%\n\n";

    ss << "File Statistics:\n";
    ss << "  Total Files: " << stats.total_files << "\n";
    ss << "  Completed: " << stats.completed_files << "\n";
    ss << "  Failed: " << stats.failed_files << "\n";
    ss << "  Cancelled: " << stats.cancelled_files << "\n";
    ss << "  Pending: " << stats.pending_files << "\n\n";

    ss << "Size Statistics:\n";
    ss << "  Total Size: " << std::fixed << std::setprecision(2) << stats.total_size_mb << " MB\n";
    ss << "  Processed: " << std::fixed << std::setprecision(2) << stats.processed_size_mb << " MB\n";
    ss << "  Total Triangles: " << stats.total_triangles << "\n";
    ss << "  Total Vertices: " << stats.total_vertices << "\n\n";

    ss << "Timing Statistics:\n";
    ss << "  Total Processing Time: " << std::fixed << std::setprecision(2) << stats.total_processing_time_ms / 1000.0 << " seconds\n";
    ss << "  Average Time per File: " << std::fixed << std::setprecision(2) << stats.average_processing_time_ms / 1000.0 << " seconds\n";
    ss << "  Fastest File: " << std::fixed << std::setprecision(2) << stats.fastest_processing_time_ms / 1000.0 << " seconds\n";
    ss << "  Slowest File: " << std::fixed << std::setprecision(2) << stats.slowest_processing_time_ms / 1000.0 << " seconds\n\n";

    if (!stats.format_counts.empty()) {
        ss << "Format Distribution:\n";
        for (const auto& [format, count] : stats.format_counts) {
            ss << "  " << static_cast<int>(format) << ": " << count << " files\n";
        }
        ss << "\n";
    }

    if (!stats.error_summary.empty()) {
        ss << "Errors:\n";
        for (const auto& error : stats.error_summary) {
            ss << "  - " << error << "\n";
        }
        ss << "\n";
    }

    if (!stats.warning_summary.empty()) {
        ss << "Warnings:\n";
        for (const auto& warning : stats.warning_summary) {
            ss << "  - " << warning << "\n";
        }
        ss << "\n";
    }

    ss << "Individual Files:\n";
    ss << "----------------\n";
    for (const auto& file_status : batch_result.file_statuses) {
        ss << file_status.filename << " - ";
        switch (file_status.state) {
            case FileUploadStatus::State::COMPLETED:
                ss << "COMPLETED (" << std::fixed << std::setprecision(2) << file_status.total_time_ms / 1000.0 << "s)";
                break;
            case FileUploadStatus::State::FAILED:
                ss << "FAILED: " << file_status.error_message;
                break;
            case FileUploadStatus::State::CANCELLED:
                ss << "CANCELLED";
                break;
            case FileUploadStatus::State::PENDING:
                ss << "PENDING";
                break;
            case FileUploadStatus::State::PROCESSING:
                ss << "PROCESSING (" << static_cast<int>(file_status.processing_progress * 100.0) << "%)";
                break;
            case FileUploadStatus::State::UPLOADING:
                ss << "UPLOADING (" << static_cast<int>(file_status.upload_progress * 100.0) << "%)";
                break;
        }
        ss << "\n";
    }

    return ss.str();
}

// Private implementation methods
void BatchLoader::process_batch_async(const std::string& batch_id) {
    // This method is called when a batch is ready to be processed
    // The actual processing happens in worker threads via the queue
    condition_.notify_all();
}

FileUploadStatus BatchLoader::process_single_file(const std::string& file_path, const std::string& file_id) {
    utils::PerformanceTimer total_timer;
    total_timer.start();

    FileUploadStatus status;
    status.filename = fs::path(file_path).filename().string();
    status.original_path = file_path;
    status.file_size_bytes = fs::file_size(file_path);
    status.state = FileUploadStatus::State::UPLOADING;

    try {
        // Upload phase (reading file)
        utils::PerformanceTimer upload_timer;
        upload_timer.start();

        // Simulate upload progress
        for (int i = 0; i <= 10; ++i) {
            status.upload_progress = i / 10.0;
            update_file_progress(file_id, status.upload_progress, 0.0);
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        status.upload_time_ms = upload_timer.elapsed_milliseconds();
        status.state = FileUploadStatus::State::PROCESSING;

        // Processing phase
        utils::PerformanceTimer process_timer;
        process_timer.start();

        LoadingParameters params;
        params.use_parallel_loading = config_.enable_parallel_processing;
        params.max_threads = config_.max_threads_per_file;
        params.repair_mesh = config_.validate_files_before_processing;
        params.optimize_memory = true;

        // Load the model
        auto loaded_model = std::make_shared<LoadedModel>(
            single_file_loader_.load_model(file_path, params)
        );

        status.loaded_model = loaded_model;
        status.detected_format = single_file_loader_.detect_format(file_path);

        // Simulate processing progress
        for (int i = 0; i <= 10; ++i) {
            status.processing_progress = i / 10.0;
            update_file_progress(file_id, 1.0, status.processing_progress);
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }

        status.processing_time_ms = process_timer.elapsed_milliseconds();
        status.total_time_ms = total_timer.elapsed_milliseconds();
        status.state = FileUploadStatus::State::COMPLETED;

        // Cache the result if enabled
        if (config_.cache_processed_files) {
            std::lock_guard<std::mutex> cache_lock(cache_mutex_);
            file_cache_[file_path] = loaded_model;
        }

        LOG_INFO("Successfully processed file: {} ({} triangles, {:.2f}s)",
                 status.filename, loaded_model->mesh.faces.size(), status.total_time_ms / 1000.0);

    } catch (const std::exception& e) {
        status.state = FileUploadStatus::State::FAILED;
        status.error_message = "Processing failed: " + std::string(e.what());
        status.total_time_ms = total_timer.elapsed_milliseconds();

        LOG_ERROR("Failed to process file {}: {}", file_path, e.what());
    }

    return status;
}

void BatchLoader::update_file_progress(const std::string& file_id, double upload_progress, double processing_progress) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = files_.find(file_id);
    if (it != files_.end()) {
        it->second.upload_progress = upload_progress;
        it->second.processing_progress = processing_progress;
        it->second.overall_progress = (upload_progress + processing_progress) / 2.0;

        // Notify callback if set
        if (file_progress_callback_) {
            file_progress_callback_(file_id, it->second.overall_progress);
        }
    }
}

// Queue management
void BatchLoader::process_queue() {
    while (!shutdown_requested_.load()) {
        std::string file_id;

        {
            std::unique_lock<std::mutex> lock(mutex_);
            condition_.wait(lock, [this]() {
                return shutdown_requested_.load() || !processing_queue_.empty();
            });

            if (shutdown_requested_.load()) {
                break;
            }

            if (!processing_queue_.empty() && active_processors_.load() < config_.max_concurrent_files) {
                file_id = processing_queue_.front();
                processing_queue_.pop();
                active_processors_++;
            } else {
                continue;
            }
        }

        if (!file_id.empty()) {
            // Process the file
            std::string file_path;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                auto it = files_.find(file_id);
                if (it != files_.end()) {
                    file_path = it->second.original_path;
                }
            }

            if (!file_path.empty()) {
                auto result = process_single_file(file_path, file_id);

                // Update the file status
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    files_[file_id] = result;

                    // Update batch statistics
                    for (auto& [batch_id, batch_result] : batches_) {
                        for (auto& file_status : batch_result.file_statuses) {
                            if (file_status.filename == result.filename) {
                                file_status = result;
                                update_batch_progress(batch_id);
                                break;
                            }
                        }
                    }
                }
            }

            active_processors_--;
        }
    }
}

std::string BatchLoader::generate_file_id() const {
    return "file_" + generate_random_id();
}

std::string BatchLoader::generate_batch_id() const {
    return "batch_" + generate_random_id();
}

// Validation and filtering
bool BatchLoader::validate_file(const std::string& file_path) const {
    try {
        if (!fs::exists(file_path)) {
            return false;
        }

        if (!fs::is_regular_file(file_path)) {
            return false;
        }

        auto file_size = fs::file_size(file_path);
        if (file_size == 0) {
            return false;
        }

        if (file_size > config_.max_file_size_mb * 1024 * 1024) {
            return false;
        }

        if (!is_file_supported(file_path)) {
            return false;
        }

        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Error validating file {}: {}", file_path, e.what());
        return false;
    }
}

bool BatchLoader::apply_file_filter(const std::string& file_path, const FileFilter& filter) const {
    // Basic file validation first
    if (!validate_file(file_path)) {
        return false;
    }

    std::string filename = fs::path(file_path).filename().string();
    std::string ext = fs::path(file_path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    // Check extension filters
    if (!filter.allowed_extensions.empty()) {
        bool extension_allowed = false;
        for (const auto& allowed_ext : filter.allowed_extensions) {
            std::string allowed_lower = allowed_ext;
            std::transform(allowed_lower.begin(), allowed_lower.end(), allowed_lower.begin(), ::tolower);
            if (ext == allowed_lower) {
                extension_allowed = true;
                break;
            }
        }
        if (!extension_allowed) {
            return false;
        }
    }

    if (!filter.excluded_extensions.empty()) {
        for (const auto& excluded_ext : filter.excluded_extensions) {
            std::string excluded_lower = excluded_ext;
            std::transform(excluded_lower.begin(), excluded_lower.end(), excluded_lower.begin(), ::tolower);
            if (ext == excluded_lower) {
                return false;
            }
        }
    }

    // Check size filters
    auto file_size = fs::file_size(file_path);
    if (filter.min_file_size_bytes > 0 && file_size < filter.min_file_size_bytes) {
        return false;
    }

    if (filter.max_file_size_bytes > 0 && file_size > filter.max_file_size_bytes) {
        return false;
    }

    // Check pattern filters (simple string matching)
    for (const auto& pattern : filter.required_patterns) {
        if (filename.find(pattern) == std::string::npos) {
            return false;
        }
    }

    for (const auto& pattern : filter.excluded_patterns) {
        if (filename.find(pattern) != std::string::npos) {
            return false;
        }
    }

    return true;
}

// Thread management
void BatchLoader::start_worker_threads() {
    int num_threads = std::min(config_.max_concurrent_files, 4); // Limit to 4 worker threads

    for (int i = 0; i < num_threads; ++i) {
        worker_threads_.emplace_back(&BatchLoader::worker_thread_function, this);
    }

    LOG_INFO("Started {} worker threads for batch processing", num_threads);
}

void BatchLoader::stop_worker_threads() {
    shutdown_requested_.store(true);
    condition_.notify_all();

    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    worker_threads_.clear();
}

void BatchLoader::worker_thread_function() {
    LOG_DEBUG("Worker thread started");

    while (!shutdown_requested_.load()) {
        process_queue();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    LOG_DEBUG("Worker thread shutting down");
}

// Progress calculation
void BatchLoader::update_batch_progress(const std::string& batch_id) {
    auto it = batches_.find(batch_id);
    if (it == batches_.end()) {
        return;
    }

    auto& batch_result = it->second;
    const auto& file_statuses = batch_result.file_statuses;

    if (file_statuses.empty()) {
        batch_result.overall_progress = 0.0;
        return;
    }

    double total_progress = 0.0;
    size_t completed_count = 0;

    for (const auto& file_status : file_statuses) {
        total_progress += file_status.overall_progress;

        if (file_status.state == FileUploadStatus::State::COMPLETED) {
            completed_count++;
        }
    }

    batch_result.overall_progress = total_progress / file_statuses.size();

    // Update estimated remaining time
    batch_result.estimated_remaining_time_ms = calculate_estimated_remaining_time(batch_id);

    // Notify callback if set
    if (batch_progress_callback_) {
        batch_progress_callback_(batch_id, batch_result.overall_progress);
    }
}

double BatchLoader::calculate_estimated_remaining_time(const std::string& batch_id) const {
    auto it = batches_.find(batch_id);
    if (it == batches_.end()) {
        return 0.0;
    }

    const auto& batch_result = it->second;
    const auto& file_statuses = batch_result.file_statuses;

    double total_processed_time = 0.0;
    size_t processed_count = 0;

    for (const auto& file_status : file_statuses) {
        if (file_status.state == FileUploadStatus::State::COMPLETED) {
            total_processed_time += file_status.total_time_ms;
            processed_count++;
        }
    }

    if (processed_count == 0) {
        return 0.0;
    }

    double average_time_per_file = total_processed_time / processed_count;
    size_t remaining_files = batch_result.stats.total_files - processed_count;

    return average_time_per_file * remaining_files;
}

// Factory functions
BatchConfig create_performance_batch_config() {
    BatchConfig config;
    config.max_concurrent_files = 8;
    config.max_threads_per_file = 4;
    config.enable_parallel_processing = true;
    config.use_memory_mapping = true;
    config.enable_gpu_acceleration = true;
    config.cache_processed_files = true;
    config.continue_on_error = true;
    config.auto_retry_failed_files = true;
    return config;
}

BatchConfig create_quality_batch_config() {
    BatchConfig config;
    config.max_concurrent_files = 2;
    config.max_threads_per_file = 2;
    config.validate_files_before_processing = true;
    config.enable_parallel_processing = false;
    config.use_memory_mapping = false;
    config.continue_on_error = false;
    config.auto_retry_failed_files = false;
    return config;
}

BatchConfig create_balanced_batch_config() {
    BatchConfig config;
    config.max_concurrent_files = 4;
    config.max_threads_per_file = 2;
    config.validate_files_before_processing = true;
    config.enable_parallel_processing = true;
    config.continue_on_error = true;
    config.auto_retry_failed_files = true;
    return config;
}

BatchConfig create_large_file_batch_config() {
    BatchConfig config;
    config.max_concurrent_files = 2;
    config.max_threads_per_file = 1;
    config.max_file_size_mb = 1000;  // 1GB per file
    config.max_total_size_mb = 5000; // 5GB total
    config.use_memory_mapping = true;
    config.validate_files_before_processing = false;
    return config;
}

// Utility functions
std::vector<std::string> find_3d_files_in_directory(const std::string& directory_path,
                                                    const FileFilter& filter) {
    std::vector<std::string> found_files;

    try {
        BatchLoader loader;
        std::vector<std::string> supported_extensions = loader.get_supported_formats();

        for (const auto& entry : fs::recursive_directory_iterator(directory_path)) {
            if (fs::is_regular_file(entry)) {
                std::string file_path = entry.path().string();
                std::string ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

                if (std::find(supported_extensions.begin(), supported_extensions.end(), ext) !=
                    supported_extensions.end()) {
                    if (loader.apply_file_filter(file_path, filter)) {
                        found_files.push_back(file_path);
                    }
                }
            }
        }

    } catch (const std::exception& e) {
        LOG_ERROR("Error scanning directory {}: {}", directory_path, e.what());
    }

    return found_files;
}

std::vector<std::string> get_files_from_drag_drop(const std::string& drag_drop_data) {
    std::vector<std::string> file_paths;

    // Simple implementation - split by newline or other delimiters
    std::stringstream ss(drag_drop_data);
    std::string line;

    while (std::getline(ss, line)) {
        if (!line.empty() && fs::exists(line) && fs::is_regular_file(line)) {
            file_paths.push_back(line);
        }
    }

    return file_paths;
}

bool is_valid_3d_file(const std::string& filename) {
    BatchLoader loader;
    return loader.is_file_supported(filename);
}

} // namespace io
} // namespace turbo_snail