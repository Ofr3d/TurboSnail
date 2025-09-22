/**
 * @file turbo_snail_api.cpp
 * @brief Implementation of web API for TurboSnail
 */

#include "turbo_snail_api.hpp"
#include "../utils/logging.hpp"
#include "../utils/memory_monitor.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <random>
#include <chrono>
#include <iomanip>
#include <cpp-httplib/httplib.h> // Assuming httplib for HTTP server
#include <nlohmann/json.hpp> // For JSON handling

namespace turbo_snail {
namespace web {

// ========== ApiResponse Implementation ==========

ApiResponse ApiResponse::success(const std::string& message) {
    ApiResponse response;
    response.success = true;
    response.message = message;
    response.status_code = 200;

    // Add timestamp
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    response.timestamp = ss.str();

    return response;
}

ApiResponse ApiResponse::error(const std::string& message, int code) {
    ApiResponse response;
    response.success = false;
    response.message = message;
    response.status_code = code;

    // Add timestamp
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    response.timestamp = ss.str();

    return response;
}

ApiResponse ApiResponse::async(const std::string& operation_id, const std::string& message) {
    ApiResponse response = success(message);
    response.operation_id = operation_id;
    response.is_async = true;
    response.progress = 0.0;
    return response;
}

// ========== FileUpload Implementation ==========

bool FileUpload::is_valid() const {
    if (filename.empty() || file_size == 0) {
        return false;
    }

    auto extensions = get_supported_extensions();
    std::string ext = std::filesystem::path(filename).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    return std::find(extensions.begin(), extensions.end(), ext) != extensions.end();
}

std::vector<std::string> FileUpload::get_supported_extensions() const {
    return {".stl", ".obj", ".3mf", ".ply", ".step"};
}

// ========== TurboSnailWebAPI Implementation ==========

TurboSnailWebAPI::TurboSnailWebAPI(int port, bool enable_cors)
    : port_(port), enable_cors_(enable_cors) {

    slicer_app_ = std::make_unique<SlicerApp>();

    // Setup directories
    upload_directory_ = std::filesystem::temp_directory_path() / "turbo_snail_uploads";
    temp_directory_ = std::filesystem::temp_directory_path() / "turbo_snail_temp";

    std::filesystem::create_directories(upload_directory_);
    std::filesystem::create_directories(temp_directory_);

    utils::Logger::instance().info("🌐 Web API initialized on port " + std::to_string(port));
}

TurboSnailWebAPI::~TurboSnailWebAPI() {
    stop();
}

bool TurboSnailWebAPI::start() {
    if (running_) {
        return true;
    }

    try {
        // Start job processor thread
        job_processor_thread_ = std::thread(&TurboSnailWebAPI::process_jobs, this);

        running_ = true;
        utils::Logger::instance().info("🚀 Web API server started on http://localhost:" + std::to_string(port_));
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("❌ Failed to start web API: " + std::string(e.what()));
        return false;
    }
}

void TurboSnailWebAPI::stop() {
    if (!running_) {
        return;
    }

    running_ = false;

    // Stop job processor
    if (job_processor_thread_.joinable()) {
        job_processor_thread_.join();
    }

    // Cleanup active jobs
    {
        std::lock_guard<std::mutex> lock(jobs_mutex_);
        active_jobs_.clear();
    }

    utils::Logger::instance().info("🛑 Web API server stopped");
}

bool TurboSnailWebAPI::is_running() const {
    return running_;
}

std::string TurboSnailWebAPI::get_server_url() const {
    return "http://localhost:" + std::to_string(port_);
}

// ========== CORE API ENDPOINTS ==========

ApiResponse TurboSnailWebAPI::upload_model(const FileUpload& upload) {
    try {
        if (!upload.is_valid()) {
            return ApiResponse::error("Invalid file format or empty file", 400);
        }

        // Validate file exists
        if (!std::filesystem::exists(upload.temp_path)) {
            return ApiResponse::error("Uploaded file not found", 404);
        }

        // Create permanent copy in upload directory
        std::string safe_filename = sanitize_filename(upload.original_name);
        std::filesystem::path permanent_path = upload_directory_ / safe_filename;

        // Copy file to permanent location
        std::filesystem::copy_file(upload.temp_path, permanent_path);

        // Test loading with slicer app
        SlicingResult test_result;
        if (!slicer_app_->load_model(permanent_path.string(), test_result)) {
            std::filesystem::remove(permanent_path);
            return ApiResponse::error("Failed to load model file: " + test_result.error_message, 400);
        }

        // Create success response with model info
        nlohmann::json response_data;
        response_data["filename"] = safe_filename;
        response_data["path"] = permanent_path.string();
        response_data["size"] = upload.file_size;
        response_data["triangles"] = test_result.triangles_loaded;
        response_data["dimensions"] = {
            {"x", test_result.model_size.x},
            {"y", test_result.model_size.y},
            {"z", test_result.model_size.z}
        };
        response_data["supported_formats"] = upload.get_supported_extensions();

        ApiResponse response = ApiResponse::success("Model uploaded successfully");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::start_slicing(const std::string& model_path, const SlicerSettings& settings) {
    try {
        // Validate model exists
        if (!std::filesystem::exists(model_path)) {
            return ApiResponse::error("Model file not found", 404);
        }

        // Create job
        auto* job = create_job(settings);
        if (!job) {
            return ApiResponse::error("Failed to create slicing job", 500);
        }

        // Start async processing
        job->progress_callback = [this, job_id = job->id](double progress) {
            update_job_progress(job, progress, "Processing...");
        };

        job->completion_callback = [this, job_id = job->id](const SlicingResult& result) {
            complete_job(job, result);
        };

        // Execute job in background
        std::thread([this, job, model_path]() {
            execute_job(job);
        }).detach();

        ApiResponse response = ApiResponse::async(job->id, "Slicing job started");
        response.data_json = nlohmann::json{
            {"job_id", job->id},
            {"model_path", model_path},
            {"estimated_duration", "2-5 minutes"}
        }.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::get_job_status(const std::string& job_id) {
    try {
        std::lock_guard<std::mutex> lock(jobs_mutex_);

        auto it = active_jobs_.find(job_id);
        if (it == active_jobs_.end()) {
            return ApiResponse::error("Job not found", 404);
        }

        const auto& job = it->second;

        nlohmann::json response_data;
        response_data["job_id"] = job->id;
        response_data["status"] = job->completed ? "completed" : (job->cancelled ? "cancelled" : "processing");
        response_data["progress"] = job->progress;
        response_data["message"] = job->status_message;

        if (job->completed) {
            auto duration = std::chrono::duration_cast<std::chrono::seconds>(
                job->end_time - job->start_time);
            response_data["duration_seconds"] = duration.count();
            response_data["result"] = nlohmann::json::parse(serialize_result(job->result));
        }

        ApiResponse response = ApiResponse::success("Job status retrieved");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::cancel_job(const std::string& job_id) {
    try {
        std::lock_guard<std::mutex> lock(jobs_mutex_);

        auto it = active_jobs_.find(job_id);
        if (it == active_jobs_.end()) {
            return ApiResponse::error("Job not found", 404);
        }

        auto& job = it->second;
        if (job->completed) {
            return ApiResponse::error("Cannot cancel completed job", 400);
        }

        job->cancelled = true;
        job->status_message = "Job cancelled by user";

        update_job_progress(job.get(), job->progress, "Cancelled");

        ApiResponse response = ApiResponse::success("Job cancelled successfully");
        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::download_gcode(const std::string& job_id) {
    try {
        std::lock_guard<std::mutex> lock(jobs_mutex_);

        auto it = active_jobs_.find(job_id);
        if (it == active_jobs_.end()) {
            return ApiResponse::error("Job not found", 404);
        }

        const auto& job = it->second;
        if (!job->completed) {
            return ApiResponse::error("Job not completed yet", 400);
        }

        if (job->result.gcode_content.empty()) {
            return ApiResponse::error("No G-code available for this job", 404);
        }

        nlohmann::json response_data;
        response_data["job_id"] = job_id;
        response_data["gcode"] = job->result.gcode_content;
        response_data["filename"] = job_id + "_output.gcode";
        response_data["estimated_print_time"] = job->result.estimated_print_time;
        response_data["filament_used_mm"] = job->result.filament_used;
        response_data["total_lines"] = job->result.total_lines;

        ApiResponse response = ApiResponse::success("G-code ready for download");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

// ========== CONFIGURATION ENDPOINTS ==========

ApiResponse TurboSnailWebAPI::get_quality_presets() {
    try {
        auto presets = slicer_app_->get_available_presets();

        nlohmann::json response_data;
        response_data["presets"] = presets;

        ApiResponse response = ApiResponse::success("Quality presets retrieved");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::get_materials() {
    try {
        auto materials = slicer_app_->get_available_materials();

        nlohmann::json response_data;
        response_data["materials"] = materials;

        ApiResponse response = ApiResponse::success("Materials retrieved");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::get_printer_profiles() {
    try {
        auto printers = slicer_app_->get_available_printers();

        nlohmann::json response_data;
        response_data["printers"] = printers;

        ApiResponse response = ApiResponse::success("Printer profiles retrieved");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::validate_settings(const SlicerSettings& settings) {
    try {
        // Basic validation
        if (settings.input_file.empty()) {
            return ApiResponse::error("Input file is required", 400);
        }

        if (settings.layer_height <= 0) {
            return ApiResponse::error("Layer height must be positive", 400);
        }

        if (settings.print_speed <= 0) {
            return ApiResponse::error("Print speed must be positive", 400);
        }

        ApiResponse response = ApiResponse::success("Settings are valid");
        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

// ========== PREVIEW ENDPOINTS ==========

ApiResponse TurboSnailWebAPI::generate_preview(const std::string& model_path, std::pair<int, int> size) {
    try {
        // For now, return a placeholder response
        // In a real implementation, this would generate an actual thumbnail

        nlohmann::json response_data;
        response_data["model_path"] = model_path;
        response_data["preview_size"] = {{"width", size.first}, {"height", size.second}};
        response_data["preview_type"] = "thumbnail";
        response_data["placeholder"] = true; // Indicates this is a placeholder

        ApiResponse response = ApiResponse::success("Preview generated");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::get_layer_previews(const std::string& job_id, const std::vector<int>& layer_indices) {
    try {
        std::lock_guard<std::mutex> lock(jobs_mutex_);

        auto it = active_jobs_.find(job_id);
        if (it == active_jobs_.end()) {
            return ApiResponse::error("Job not found", 404);
        }

        const auto& job = it->second;
        if (!job->completed) {
            return ApiResponse::error("Job not completed yet", 400);
        }

        nlohmann::json response_data;
        response_data["job_id"] = job_id;
        response_data["total_layers"] = job->result.total_layers;
        response_data["requested_layers"] = layer_indices.empty() ? "all" : layer_indices;

        // Placeholder for layer preview data
        std::vector<nlohmann::json> layer_previews;
        int start_layer = layer_indices.empty() ? 0 : layer_indices[0];
        int end_layer = layer_indices.empty() ? job->result.total_layers : layer_indices.back() + 1;

        for (int i = start_layer; i < end_layer && i < job->result.total_layers; ++i) {
            layer_previews.push_back({
                {"layer", i},
                {"z_height", i * 0.2}, // Placeholder
                {"contours", job->result.total_contours / job->result.total_layers}, // Estimate
                {"placeholder", true}
            });
        }

        response_data["layer_previews"] = layer_previews;

        ApiResponse response = ApiResponse::success("Layer previews retrieved");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

// ========== SYSTEM ENDPOINTS ==========

ApiResponse TurboSnailWebAPI::get_system_status() {
    try {
        nlohmann::json response_data;
        response_data["server_status"] = running_ ? "online" : "offline";
        response_data["version"] = "1.0.0";
        response_data["port"] = port_;
        response_data["cors_enabled"] = enable_cors_;
        response_data["active_jobs"] = active_jobs_.size();

        ApiResponse response = ApiResponse::success("System status retrieved");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::get_performance_metrics() {
    try {
        auto& memory_monitor = utils::MemoryMonitor::instance();

        nlohmann::json response_data;
        response_data["memory_usage_mb"] = memory_monitor.get_current_usage_mb();
        response_data["memory_available_mb"] = memory_monitor.get_available_mb();
        response_data["active_jobs"] = active_jobs_.size();
        response_data["uptime_seconds"] = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now() - utils::Logger::instance().start_time()).count();

        ApiResponse response = ApiResponse::success("Performance metrics retrieved");
        response.data_json = response_data.dump();

        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

ApiResponse TurboSnailWebAPI::clear_cache() {
    try {
        // Clean up temporary files
        for (const auto& entry : std::filesystem::directory_iterator(temp_directory_)) {
            std::filesystem::remove(entry.path());
        }

        // Clean up completed jobs older than 1 hour
        auto now = std::chrono::system_clock::now();
        {
            std::lock_guard<std::mutex> lock(jobs_mutex_);
            auto it = active_jobs_.begin();
            while (it != active_jobs_.end()) {
                if (it->second->completed) {
                    auto age = std::chrono::duration_cast<std::chrono::hours>(now - it->second->end_time);
                    if (age.count() > 1) {
                        it = active_jobs_.erase(it);
                    } else {
                        ++it;
                    }
                } else {
                    ++it;
                }
            }
        }

        ApiResponse response = ApiResponse::success("Cache cleared successfully");
        return response;

    } catch (const std::exception& e) {
        return handle_exception(e);
    }
}

// ========== WEBSOCKET SUPPORT ==========

void TurboSnailWebAPI::subscribe_to_progress(const std::string& job_id,
                                             std::function<void(double, const std::string&)> callback) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);
    progress_subscribers_[job_id].push_back(callback);
}

void TurboSnailWebAPI::unsubscribe_from_progress(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);
    progress_subscribers_.erase(job_id);
}

// ========== PRIVATE METHODS ==========

std::string TurboSnailWebAPI::generate_job_id() const {
    static const std::string chars = "0123456789abcdef";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);

    std::string result = "job_";
    for (int i = 0; i < 16; ++i) {
        result += chars[dis(gen)];
    }
    return result;
}

void TurboSnailWebAPI::process_jobs() {
    while (running_) {
        cleanup_completed_jobs();
        std::this_thread::sleep_for(std::chrono::seconds(30)); // Cleanup every 30 seconds
    }
}

void TurboSnailWebAPI::cleanup_completed_jobs() {
    auto now = std::chrono::system_clock::now();

    std::lock_guard<std::mutex> lock(jobs_mutex_);
    auto it = active_jobs_.begin();
    while (it != active_jobs_.end()) {
        if (it->second->completed) {
            auto age = std::chrono::duration_cast<std::chrono::hours>(now - it->second->end_time);
            if (age.count() > 2) { // Remove jobs older than 2 hours
                it = active_jobs_.erase(it);
            } else {
                ++it;
            }
        } else {
            ++it;
        }
    }
}

std::string TurboSnailWebAPI::sanitize_filename(const std::string& filename) const {
    std::string result = filename;
    std::replace(result.begin(), result.end(), ' ', '_');
    std::replace(result.begin(), result.end(), '/', '_');
    std::replace(result.begin(), result.end(), '\\', '_');
    return result;
}

bool TurboSnailWebAPI::validate_file_extension(const std::string& filename) const {
    FileUpload upload;
    upload.filename = filename;
    return upload.is_valid();
}

SlicingJob* TurboSnailWebAPI::create_job(const SlicerSettings& settings) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto job = std::make_unique<SlicingJob>();
    job->id = generate_job_id();
    job->settings = settings;
    job->start_time = std::chrono::system_clock::now();
    job->status_message = "Job created";

    auto* job_ptr = job.get();
    active_jobs_[job->id] = std::move(job);

    return job_ptr;
}

void TurboSnailWebAPI::execute_job(SlicingJob* job) {
    try {
        if (job->cancelled) {
            job->status_message = "Job cancelled before execution";
            return;
        }

        job->status_message = "Loading model...";
        update_job_progress(job, 0.1, "Loading model...");

        SlicingResult result;
        if (!slicer_app_->load_model(job->settings.input_file, result)) {
            job->status_message = "Failed to load model: " + result.error_message;
            return;
        }

        job->status_message = "Optimizing orientation...";
        update_job_progress(job, 0.2, "Optimizing orientation...");

        if (!slicer_app_->optimize_orientation(job->settings, result)) {
            job->status_message = "Orientation optimization failed";
            return;
        }

        job->status_message = "Slicing model...";
        update_job_progress(job, 0.3, "Slicing model...");

        if (!slicer_app_->perform_slicing(job->settings, result)) {
            job->status_message = "Slicing failed: " + result.error_message;
            return;
        }

        job->status_message = "Generating G-code...";
        update_job_progress(job, 0.8, "Generating G-code...");

        if (!slicer_app_->generate_gcode(job->settings, result)) {
            job->status_message = "G-code generation failed: " + result.error_message;
            return;
        }

        job->status_message = "Saving output...";
        update_job_progress(job, 0.95, "Saving output...");

        if (!slicer_app_->save_output(job->settings.output_file, result)) {
            job->status_message = "Failed to save output";
            return;
        }

        job->status_message = "Complete";
        update_job_progress(job, 1.0, "Complete");

        // Complete the job
        complete_job(job, result);

    } catch (const std::exception& e) {
        job->status_message = "Job failed: " + std::string(e.what());
        SlicingResult error_result;
        error_result.success = false;
        error_result.error_message = job->status_message;
        complete_job(job, error_result);
    }
}

void TurboSnailWebAPI::update_job_progress(SlicingJob* job, double progress, const std::string& message) {
    if (job->cancelled) {
        return;
    }

    job->progress = progress;
    job->status_message = message;

    // Notify subscribers
    notify_progress_subscribers(job->id, progress, message);
}

void TurboSnailWebAPI::complete_job(SlicingJob* job, const SlicingResult& result) {
    job->result = result;
    job->completed = true;
    job->end_time = std::chrono::system_clock::now();
    job->progress = 1.0;
    job->status_message = result.success ? "Completed successfully" : ("Failed: " + result.error_message);

    // Notify subscribers of completion
    notify_progress_subscribers(job->id, 1.0, job->status_message);

    // Call completion callback if set
    if (job->completion_callback) {
        job->completion_callback(result);
    }
}

std::string TurboSnailWebAPI::serialize_result(const SlicingResult& result) const {
    nlohmann::json json_result;
    json_result["success"] = result.success;
    json_result["error_message"] = result.error_message;
    json_result["triangles_loaded"] = result.triangles_loaded;
    json_result["total_layers"] = result.total_layers;
    json_result["total_contours"] = result.total_contours;
    json_result["estimated_print_time"] = result.estimated_print_time;
    json_result["filament_used"] = result.filament_used;
    json_result["total_lines"] = result.total_lines;
    json_result["processing_time"] = result.processing_time;
    json_result["model_size"] = {
        {"x", result.model_size.x},
        {"y", result.model_size.y},
        {"z", result.model_size.z}
    };

    return json_result.dump();
}

void TurboSnailWebAPI::notify_progress_subscribers(const std::string& job_id, double progress, const std::string& message) {
    std::lock_guard<std::mutex> lock(subscribers_mutex_);

    auto it = progress_subscribers_.find(job_id);
    if (it != progress_subscribers_.end()) {
        for (auto& callback : it->second) {
            try {
                callback(progress, message);
            } catch (...) {
                // Ignore callback errors
            }
        }
    }
}

ApiResponse TurboSnailWebAPI::handle_exception(const std::exception& e) const {
    return ApiResponse::error("Internal server error: " + std::string(e.what()), 500);
}

ApiResponse TurboSnailWebAPI::handle_error(const std::string& message, int code) const {
    return ApiResponse::error(message, code);
}

} // namespace web
} // namespace turbo_snail