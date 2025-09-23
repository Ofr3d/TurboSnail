/**
 * @file batch_loader.hpp
 * @brief Multi-file batch loading system for TurboSnail
 *
 * This module implements industrial-grade batch processing of multiple 3D models
 * with queue management, progress tracking, and parallel processing capabilities.
 */

#ifndef BATCH_LOADER_HPP
#define BATCH_LOADER_HPP

#include "multi_format_loader.hpp"
#include "../engine/geometry/geometry_types.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <string>
#include <memory>
#include <future>
#include <queue>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <unordered_map>

namespace turbo_snail {
namespace io {

/**
 * @brief Batch processing priority levels
 */
enum class BatchPriority {
    LOW,        // Background processing
    NORMAL,     // Standard priority
    HIGH,       // High priority processing
    URGENT      // Immediate processing
};

/**
 * @brief Individual file upload status
 */
struct FileUploadStatus {
    std::string filename;
    std::string original_path;
    size_t file_size_bytes = 0;
    double upload_progress = 0.0;      // 0.0 to 1.0
    double processing_progress = 0.0;    // 0.0 to 1.0
    double overall_progress = 0.0;       // 0.0 to 1.0

    enum class State {
        PENDING,        // Waiting to be processed
        UPLOADING,      // File is being uploaded/read
        PROCESSING,     // File is being processed/validated
        COMPLETED,      // Successfully processed
        FAILED,         // Processing failed
        CANCELLED       // Processing was cancelled
    } state = State::PENDING;

    std::string error_message;
    std::vector<std::string> warnings;

    // Timing information
    double upload_time_ms = 0.0;
    double processing_time_ms = 0.0;
    double total_time_ms = 0.0;

    // Results (when completed)
    std::shared_ptr<LoadedModel> loaded_model;
    FileFormat detected_format = FileFormat::UNKNOWN;

    FileUploadStatus() = default;
};

/**
 * @brief Batch configuration settings
 */
struct BatchConfig {
    // Processing settings
    int max_concurrent_files = 4;            // Maximum files to process simultaneously
    int max_threads_per_file = 2;            // Threads per file for complex formats
    BatchPriority default_priority = BatchPriority::NORMAL;

    // File validation
    bool validate_files_before_processing = true;
    size_t max_file_size_mb = 500;          // 500MB per file limit
    size_t max_total_size_mb = 2000;         // 2GB total batch limit
    int max_files_per_batch = 50;            // Maximum files in single batch

    // Performance settings
    bool enable_parallel_processing = true;
    bool use_memory_mapping = true;           // Use memory mapping for large files
    bool enable_gpu_acceleration = false;    // GPU acceleration for supported formats
    bool cache_processed_files = true;       // Cache results for repeated processing

    // Progress reporting
    double progress_update_interval = 0.1;   // Update progress every 10%
    bool enable_detailed_logging = false;

    // Error handling
    bool continue_on_error = true;           // Continue processing other files if one fails
    bool auto_retry_failed_files = true;      // Automatically retry failed files
    int max_retry_attempts = 3;

    BatchConfig() = default;
};

/**
 * @brief Batch processing statistics
 */
struct BatchStats {
    size_t total_files = 0;
    size_t completed_files = 0;
    size_t failed_files = 0;
    size_t cancelled_files = 0;
    size_t pending_files = 0;
    size_t processing_files = 0;

    // Size statistics
    double total_size_mb = 0.0;
    double processed_size_mb = 0.0;
    size_t total_triangles = 0;
    size_t total_vertices = 0;

    // Timing statistics
    double total_processing_time_ms = 0.0;
    double average_processing_time_ms = 0.0;
    double fastest_processing_time_ms = 0.0;
    double slowest_processing_time_ms = 0.0;

    // Format distribution
    std::unordered_map<FileFormat, size_t> format_counts;

    // Error summary
    std::vector<std::string> error_summary;
    std::vector<std::string> warning_summary;

    BatchStats() = default;
};

/**
 * @brief Batch processing result
 */
struct BatchResult {
    std::string batch_id;
    BatchStats stats;
    std::vector<FileUploadStatus> file_statuses;
    bool success = true;
    std::string error_message;

    double overall_progress = 0.0;
    double estimated_remaining_time_ms = 0.0;

    // Results
    std::vector<std::shared_ptr<LoadedModel>> loaded_models;
    std::vector<std::string> successful_files;
    std::vector<std::string> failed_files;

    BatchResult() = default;
};

/**
 * @brief File filter criteria for batch processing
 */
struct FileFilter {
    std::vector<std::string> allowed_extensions;  // Empty means all supported
    std::vector<std::string> excluded_extensions;
    size_t min_file_size_bytes = 0;
    size_t max_file_size_bytes = 0;              // 0 means no limit
    std::vector<std::string> required_patterns;   // Filename patterns to match
    std::vector<std::string> excluded_patterns;   // Filename patterns to exclude

    FileFilter() = default;
};

/**
 * @brief Industrial-grade multi-file batch loader
 *
 * This class provides comprehensive batch processing capabilities for multiple 3D models
 * with queue management, parallel processing, and detailed progress tracking.
 */
class BatchLoader {
public:
    explicit BatchLoader(const BatchConfig& config = BatchConfig());
    ~BatchLoader();

    // Main batch processing methods
    std::string start_batch(const std::vector<std::string>& file_paths);
    std::string start_batch_with_filter(const std::vector<std::string>& file_paths,
                                        const FileFilter& filter);

    // Individual file management
    std::string add_file_to_batch(const std::string& file_path,
                                  BatchPriority priority = BatchPriority::NORMAL);
    bool remove_file_from_batch(const std::string& file_id);
    bool cancel_file_processing(const std::string& file_id);

    // Batch control
    bool pause_batch(const std::string& batch_id);
    bool resume_batch(const std::string& batch_id);
    bool cancel_batch(const std::string& batch_id);

    // Query methods
    BatchResult get_batch_result(const std::string& batch_id) const;
    FileUploadStatus get_file_status(const std::string& file_id) const;
    std::vector<std::string> get_active_batches() const;

    // Progress and monitoring
    double get_batch_progress(const std::string& batch_id) const;
    double get_overall_progress() const;
    BatchStats get_batch_stats(const std::string& batch_id) const;

    // Configuration methods
    void set_config(const BatchConfig& config);
    const BatchConfig& get_config() const;
    void set_progress_callback(std::function<void(const std::string&, double)> callback);
    void set_file_progress_callback(std::function<void(const std::string&, double)> callback);

    // Utility methods
    std::vector<std::string> validate_file_list(const std::vector<std::string>& file_paths) const;
    bool is_file_supported(const std::string& filename) const;
    std::vector<std::string> get_supported_formats() const;

    // Export and reporting
    bool export_batch_report(const std::string& batch_id, const std::string& filename) const;
    std::string generate_batch_summary(const std::string& batch_id) const;

private:
    // Core processing methods
    void process_batch_async(const std::string& batch_id);
    FileUploadStatus process_single_file(const std::string& file_path, const std::string& file_id);
    void update_file_progress(const std::string& file_id, double upload_progress, double processing_progress);

    // Queue management
    void process_queue();
    std::string generate_file_id() const;
    std::string generate_batch_id() const;

    // Validation and filtering
    bool validate_file(const std::string& file_path) const;
    bool apply_file_filter(const std::string& file_path, const FileFilter& filter) const;

    // Thread management
    void start_worker_threads();
    void stop_worker_threads();
    void worker_thread_function();

    // Progress calculation
    void update_batch_progress(const std::string& batch_id);
    double calculate_estimated_remaining_time(const std::string& batch_id) const;

    // Error handling and retry logic
    bool should_retry_file(const FileUploadStatus& status) const;
    void schedule_retry(const std::string& file_id);

    // Member variables
    BatchConfig config_;
    mutable std::mutex mutex_;
    std::condition_variable condition_;

    // Batch and file storage
    std::unordered_map<std::string, BatchResult> batches_;
    std::unordered_map<std::string, FileUploadStatus> files_;
    std::queue<std::string> processing_queue_;

    // Worker threads
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> shutdown_requested_{false};
    std::atomic<int> active_processors_{0};

    // Callbacks
    std::function<void(const std::string&, double)> batch_progress_callback_;
    std::function<void(const std::string&, double)> file_progress_callback_;

    // Statistics
    mutable BatchStats global_stats_;

    // Format support
    MultiFormatLoader single_file_loader_;
    std::vector<std::string> supported_extensions_;

    // Cache for processed files
    std::unordered_map<std::string, std::shared_ptr<LoadedModel>> file_cache_;
    std::mutex cache_mutex_;
};

// Factory functions for common batch configurations
BatchConfig create_performance_batch_config();
BatchConfig create_quality_batch_config();
BatchConfig create_balanced_batch_config();
BatchConfig create_large_file_batch_config();

// Utility functions
std::vector<std::string> find_3d_files_in_directory(const std::string& directory_path,
                                                    const FileFilter& filter = FileFilter());
std::vector<std::string> get_files_from_drag_drop(const std::string& drag_drop_data);
bool is_valid_3d_file(const std::string& filename);

} // namespace io
} // namespace turbo_snail

#endif // BATCH_LOADER_HPP