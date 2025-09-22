/**
 * @file turbo_snail_api.hpp
 * @brief Web API layer for TurboSnail - Designer-friendly interface
 *
 * This API provides clean separation between core slicing logic and UI,
 * making it accessible for web developers and designers.
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>

#include "application/slicer_app.hpp"
#include "config/settings.hpp"

namespace turbo_snail {
namespace web {

/**
 * @brief API response structure for web frontend
 */
struct ApiResponse {
    bool success = false;
    std::string message;
    int status_code = 200;

    // Generic data payload
    std::string data_json;

    // For async operations
    std::string operation_id;
    bool is_async = false;
    double progress = 0.0;

    // Timestamp
    std::string timestamp;

    static ApiResponse success(const std::string& message = "Success");
    static ApiResponse error(const std::string& message, int code = 500);
    static ApiResponse async(const std::string& operation_id, const std::string& message = "Operation started");
};

/**
 * @brief Slicing job for async processing
 */
struct SlicingJob {
    std::string id;
    SlicerSettings settings;
    SlicingResult result;
    std::atomic<double> progress{0.0};
    std::atomic<bool> completed{false};
    std::atomic<bool> cancelled{false};
    std::string status_message;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;

    // Progress callbacks
    std::function<void(double)> progress_callback;
    std::function<void(const SlicingResult&)> completion_callback;
};

/**
 * @brief File upload information
 */
struct FileUpload {
    std::string filename;
    std::string original_name;
    std::string content_type;
    size_t file_size = 0;
    std::string temp_path;
    std::string file_hash;

    bool is_valid() const;
    std::vector<std::string> get_supported_extensions() const;
};

/**
 * @brief Designer-friendly web API server
 *
 * Provides REST endpoints and WebSocket support for real-time updates
 */
class TurboSnailWebAPI {
public:
    /**
     * @brief Constructor
     * @param port HTTP port to listen on
     * @param enable_cors Enable CORS for web development
     */
    TurboSnailWebAPI(int port = 8080, bool enable_cors = true);

    /**
     * @brief Destructor
     */
    ~TurboSnailWebAPI();

    /**
     * @brief Start the web server
     * @return true if successful
     */
    bool start();

    /**
     * @brief Stop the web server
     */
    void stop();

    /**
     * @brief Check if server is running
     * @return true if running
     */
    bool is_running() const;

    /**
     * @brief Get server URL
     * @return Server URL string
     */
    std::string get_server_url() const;

    // ========== CORE API ENDPOINTS ==========

    /**
     * @brief Upload and validate 3D model file
     * @param upload File upload information
     * @return API response with model validation
     */
    ApiResponse upload_model(const FileUpload& upload);

    /**
     * @brief Start slicing job (async)
     * @param model_path Path to uploaded model
     * @param settings Slicing settings
     * @return API response with job ID
     */
    ApiResponse start_slicing(const std::string& model_path, const SlicerSettings& settings);

    /**
     * @brief Get slicing job status and progress
     * @param job_id Job identifier
     * @return API response with job status
     */
    ApiResponse get_job_status(const std::string& job_id);

    /**
     * @brief Cancel slicing job
     * @param job_id Job identifier
     * @return API response
     */
    ApiResponse cancel_job(const std::string& job_id);

    /**
     * @brief Download sliced G-code
     * @param job_id Job identifier
     * @return API response with G-code data
     */
    ApiResponse download_gcode(const std::string& job_id);

    // ========== CONFIGURATION ENDPOINTS ==========

    /**
     * @brief Get available quality presets
     * @return API response with presets list
     */
    ApiResponse get_quality_presets();

    /**
     * @brief Get available materials
     * @return API response with materials list
     */
    ApiResponse get_materials();

    /**
     * @brief Get available printer profiles
     * @return API response with printer profiles
     */
    ApiResponse get_printer_profiles();

    /**
     * @brief Get slicing settings validation
     * @param settings Settings to validate
     * @return API response with validation results
     */
    ApiResponse validate_settings(const SlicerSettings& settings);

    // ========== PREVIEW ENDPOINTS ==========

    /**
     * @brief Generate model preview (thumbnail)
     * @param model_path Path to model file
     * @param size Preview size (width, height)
     * @return API response with preview image data
     */
    ApiResponse generate_preview(const std::string& model_path,
                               std::pair<int, int> size = {256, 256});

    /**
     * @brief Get layer-by-layer preview data
     * @param job_id Job identifier
     * @param layer_indices Specific layer indices (empty for all)
     * @return API response with layer preview data
     */
    ApiResponse get_layer_previews(const std::string& job_id,
                                 const std::vector<int>& layer_indices = {});

    // ========== SYSTEM ENDPOINTS ==========

    /**
     * @brief Get system status and capabilities
     * @return API response with system info
     */
    ApiResponse get_system_status();

    /**
     * @brief Get performance metrics
     * @return API response with performance data
     */
    ApiResponse get_performance_metrics();

    /**
     * @brief Clear temporary files and cache
     * @return API response
     */
    ApiResponse clear_cache();

    // ========== WEBSOCKET SUPPORT ==========

    /**
     * @brief Subscribe to job progress updates
     * @param job_id Job identifier
     * @param callback Progress callback function
     */
    void subscribe_to_progress(const std::string& job_id,
                              std::function<void(double, const std::string&)> callback);

    /**
     * @brief Unsubscribe from progress updates
     * @param job_id Job identifier
     */
    void unsubscribe_from_progress(const std::string& job_id);

private:
    // Server configuration
    int port_;
    bool enable_cors_;
    std::atomic<bool> running_{false};

    // Core application
    std::unique_ptr<SlicerApp> slicer_app_;

    // Job management
    std::unordered_map<std::string, std::unique_ptr<SlicingJob>> active_jobs_;
    std::mutex jobs_mutex_;
    std::thread job_processor_thread_;

    // Progress subscribers
    std::unordered_map<std::string, std::vector<std::function<void(double, const std::string&)>>> progress_subscribers_;
    std::mutex subscribers_mutex_;

    // File management
    std::string upload_directory_;
    std::string temp_directory_;

    // Private methods
    std::string generate_job_id() const;
    void process_jobs();
    void cleanup_completed_jobs();
    std::string sanitize_filename(const std::string& filename) const;
    bool validate_file_extension(const std::string& filename) const;

    // Job lifecycle
    SlicingJob* create_job(const SlicerSettings& settings);
    void execute_job(SlicingJob* job);
    void update_job_progress(SlicingJob* job, double progress, const std::string& message);
    void complete_job(SlicingJob* job, const SlicingResult& result);

    // Helper methods
    std::string serialize_result(const SlicingResult& result) const;
    std::string create_cors_headers() const;
    void notify_progress_subscribers(const std::string& job_id, double progress, const std::string& message);

    // Error handling
    ApiResponse handle_exception(const std::exception& e) const;
    ApiResponse handle_error(const std::string& message, int code = 500) const;
};

/**
 * @brief API request/response helper functions
 */
namespace api_helpers {
    /**
     * @brief Parse JSON settings from web request
     * @param json_string JSON string containing settings
     * @return Parsed SlicerSettings
     */
    SlicerSettings parse_settings_from_json(const std::string& json_string);

    /**
     * @brief Convert settings to JSON
     * @param settings SlicerSettings to convert
     * @return JSON string
     */
    std::string settings_to_json(const SlicerSettings& settings);

    /**
     * @brief Create progress message for web display
     * @param progress Progress percentage (0.0 to 1.0)
     * @param message Progress message
     * @return JSON string
     */
    std::string create_progress_message(double progress, const std::string& message);

    /**
     * @brief Create error response for web display
     * @param error_message Error message
     * @param error_code HTTP error code
     * @return JSON string
     */
    std::string create_error_response(const std::string& error_message, int error_code = 500);
}

} // namespace web
} // namespace turbo_snail