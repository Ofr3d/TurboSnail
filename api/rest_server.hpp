/**
 * @file rest_server.hpp
 * @brief REST API Server for TurboSnail Web Interface Integration
 * 
 * Provides HTTP/WebSocket endpoints for React web interface to interact with
 * the TurboSnail C++ slicing engine. Enables file upload, slicing operations,
 * real-time progress updates, and G-code generation.
 */

#pragma once

#include <string>
#include <map>
#include <vector>
#include <memory>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>
#include <future>

// TurboSnail Core Components
#include "../io/multi_format_loader.hpp"
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include "../output/gcode_generator.hpp"
#include "../engine/config/print_config.hpp"
#include "../engine/config/quality_preset.hpp"
#include "../engine/config/material_profile.hpp"
#include "../engine/config/printer_profile.hpp"
#include "../utils/logging.hpp"
#include "../gui/backend_integration.hpp"

namespace turbo_snail {
namespace api {

/**
 * @brief JSON response structure for API endpoints
 */
struct ApiResponse {
    bool success = false;
    std::string message;
    std::map<std::string, std::string> data;
    int status_code = 200;
};

/**
 * @brief File upload information
 */
struct UploadedFile {
    std::string filename;
    std::string filepath;
    std::string content_type;
    size_t file_size = 0;
    std::string upload_id;
    std::chrono::system_clock::time_point upload_time;
};

/**
 * @brief Slicing job information
 */
struct SlicingJob {
    std::string job_id;
    std::string model_path;
    std::string output_path;
    config::PrintConfig config;
    std::atomic<bool> is_running{false};
    std::atomic<float> progress{0.0f};
    std::string current_step;
    std::string status = "pending"; // pending, running, completed, error
    std::string error_message;
    
    struct Results {
        int total_layers = 0;
        float print_time_estimate = 0.0f;
        float filament_length = 0.0f;
        int gcode_lines = 0;
        std::string gcode_path;
    } results;
    
    std::chrono::system_clock::time_point created_time;
    std::chrono::system_clock::time_point completed_time;
};

/**
 * @brief WebSocket client connection
 */
struct WebSocketClient {
    std::string client_id;
    std::vector<std::string> subscribed_jobs;
    std::chrono::system_clock::time_point last_heartbeat;
    bool is_connected = true;
};

/**
 * @brief REST API Server for TurboSnail Web Interface
 * 
 * Provides comprehensive HTTP endpoints and WebSocket connections for:
 * - File upload and format detection
 * - Slicing operations with real-time progress
 * - Settings management and presets
 * - G-code generation and download
 * - Printer communication
 */
class RestApiServer {
public:
    /**
     * @brief Configuration for the REST API server
     */
    struct ServerConfig {
        std::string host = "localhost";
        int port = 8080;
        std::string upload_directory = "./uploads";
        std::string output_directory = "./output";
        int max_upload_size_mb = 100;
        int max_concurrent_jobs = 4;
        bool enable_cors = true;
        std::vector<std::string> allowed_origins = {"http://localhost:3000", "http://localhost:3001"};
        bool enable_ssl = false;
        std::string ssl_cert_path;
        std::string ssl_key_path;
    };

    RestApiServer(const ServerConfig& config = ServerConfig{});
    ~RestApiServer();

    // Server Management
    bool start();
    void stop();
    bool is_running() const { return running_; }
    
    // Status and Configuration
    ServerConfig get_config() const { return config_; }
    std::map<std::string, std::string> get_server_status() const;

private:
    // HTTP Request Handlers
    
    // File Management Endpoints
    ApiResponse handle_file_upload(const std::string& content_type, 
                                 const std::string& body,
                                 const std::map<std::string, std::string>& headers);
    ApiResponse handle_file_list(const std::map<std::string, std::string>& params);
    ApiResponse handle_file_info(const std::string& file_id);
    ApiResponse handle_file_delete(const std::string& file_id);
    
    // Model Analysis Endpoints
    ApiResponse handle_model_analyze(const std::string& file_id);
    ApiResponse handle_model_repair(const std::string& file_id);
    ApiResponse handle_model_preview(const std::string& file_id, 
                                   const std::map<std::string, std::string>& params);
    
    // Slicing Endpoints
    ApiResponse handle_slice_start(const std::string& body);
    ApiResponse handle_slice_status(const std::string& job_id);
    ApiResponse handle_slice_cancel(const std::string& job_id);
    ApiResponse handle_slice_list(const std::map<std::string, std::string>& params);
    
    // Configuration Endpoints
    ApiResponse handle_settings_get(const std::map<std::string, std::string>& params);
    ApiResponse handle_settings_update(const std::string& body);
    ApiResponse handle_presets_list(const std::string& type);
    ApiResponse handle_preset_get(const std::string& type, const std::string& name);
    ApiResponse handle_preset_save(const std::string& type, const std::string& name, const std::string& body);
    
    // Material and Printer Management
    ApiResponse handle_materials_list();
    ApiResponse handle_material_get(const std::string& material_id);
    ApiResponse handle_printers_list();
    ApiResponse handle_printer_get(const std::string& printer_id);
    
    // G-code Endpoints
    ApiResponse handle_gcode_download(const std::string& job_id);
    ApiResponse handle_gcode_preview(const std::string& job_id, 
                                   const std::map<std::string, std::string>& params);
    
    // System Information
    ApiResponse handle_system_info();
    ApiResponse handle_system_health();
    
    // WebSocket Handlers
    void handle_websocket_connect(const std::string& client_id);
    void handle_websocket_disconnect(const std::string& client_id);
    void handle_websocket_message(const std::string& client_id, const std::string& message);
    
    // Slicing Job Management
    std::string create_slicing_job(const std::string& model_path, const config::PrintConfig& config);
    void execute_slicing_job(const std::string& job_id);
    void update_job_progress(const std::string& job_id, float progress, const std::string& step);
    void complete_slicing_job(const std::string& job_id, const SlicingJob::Results& results);
    void fail_slicing_job(const std::string& job_id, const std::string& error);
    
    // WebSocket Broadcasting
    void broadcast_job_progress(const std::string& job_id, const SlicingJob& job);
    void send_to_client(const std::string& client_id, const std::string& message);
    
    // Utility Functions
    std::string generate_unique_id();
    std::string get_file_extension(const std::string& filename);
    std::string get_mime_type(const std::string& extension);
    bool is_supported_format(const std::string& extension);
    std::string save_uploaded_file(const std::string& filename, const std::string& content);
    ApiResponse create_error_response(int status_code, const std::string& message);
    ApiResponse create_success_response(const std::string& message, 
                                      const std::map<std::string, std::string>& data = {});
    
    // JSON Parsing and Generation
    std::string to_json(const ApiResponse& response);
    std::string to_json(const SlicingJob& job);
    std::string to_json(const UploadedFile& file);
    std::string to_json(const GUI::BackendIntegration::ModelInfo& info);
    std::map<std::string, std::string> parse_json_params(const std::string& json);
    config::PrintConfig parse_print_config(const std::string& json);
    
    // CORS Support
    void add_cors_headers(std::map<std::string, std::string>& headers);
    bool is_origin_allowed(const std::string& origin);
    
    // Server State
    ServerConfig config_;
    std::atomic<bool> running_{false};
    std::unique_ptr<std::thread> server_thread_;
    
    // File Management
    std::map<std::string, UploadedFile> uploaded_files_;
    std::mutex files_mutex_;
    
    // Job Management
    std::map<std::string, std::shared_ptr<SlicingJob>> slicing_jobs_;
    std::mutex jobs_mutex_;
    std::vector<std::thread> worker_threads_;
    
    // WebSocket Management
    std::map<std::string, WebSocketClient> websocket_clients_;
    std::mutex websocket_mutex_;
    
    // Backend Integration
    std::unique_ptr<GUI::BackendIntegration> backend_;
    
    // Logging
    utils::Logger& logger_;
};

/**
 * @brief Global REST API server instance manager
 */
class ApiServerManager {
public:
    static ApiServerManager& instance();
    
    bool start_server(const RestApiServer::ServerConfig& config = RestApiServer::ServerConfig{});
    void stop_server();
    bool is_server_running();
    
    RestApiServer* get_server() { return server_.get(); }

private:
    ApiServerManager() = default;
    std::unique_ptr<RestApiServer> server_;
    std::mutex mutex_;
};

// Convenience macros for JSON responses
#define JSON_SUCCESS(message, ...) create_success_response(message, ##__VA_ARGS__)
#define JSON_ERROR(code, message) create_error_response(code, message)

} // namespace api
} // namespace turbo_snail