#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <condition_variable>
// Standalone mobile API - removed complex dependencies
#include <chrono>
#include <fstream>

namespace TurboSnail {
namespace API {

/**
 * @brief REST API framework for mobile ecosystem integration
 *
 * Provides comprehensive RESTful API endpoints for:
 * - Printer management and monitoring
 * - 3D model operations
 * - Slicing operations
 * - Real-time status updates
 * - Settings management
 * - File operations
 */
class RestAPIFramework {
public:
    struct APIRequest {
        std::string method;
        std::string path;
        std::map<std::string, std::string> headers;
        std::string body;
        std::map<std::string, std::string> query_params;
    };

    struct APIResponse {
        int status_code;
        std::map<std::string, std::string> headers;
        std::string body;
        std::string content_type;
    };

    struct PrinterStatus {
        std::string id;
        std::string name;
        std::string status; // "idle", "printing", "paused", "error", "completed"
        double progress;
        double temperature_bed;
        double temperature_extruder;
        double time_remaining;
        std::string current_file;
        std::string error_message;
        std::chrono::system_clock::time_point last_update;
    };

    struct PrintJob {
        std::string id;
        std::string model_file;
        std::string gcode_file;
        std::string status;
        std::map<std::string, std::string> settings;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point started_at;
        std::chrono::system_clock::time_point completed_at;
    };

    struct ModelInfo {
        std::string id;
        std::string filename;
        std::string file_path;
        size_t file_size;
        int triangle_count;
        double volume;
        double bounding_box[6]; // min_x, max_x, min_y, max_y, min_z, max_z
        std::chrono::system_clock::time_point uploaded_at;
    };

    using RequestHandler = std::function<APIResponse(const APIRequest&)>;
    using WebSocketHandler = std::function<void(const std::string&, const std::string&)>;

    RestAPIFramework();
    ~RestAPIFramework();

    // Core API Management
    bool initialize(int port = 8080);
    void shutdown();
    bool is_running() const { return running_; }

    // Route Registration
    void register_route(const std::string& method, const std::string& path, RequestHandler handler);
    void register_websocket_route(const std::string& path, WebSocketHandler handler);

    // Authentication
    void set_auth_token(const std::string& token) { auth_token_ = token; }
    bool authenticate_request(const APIRequest& request) const;

    // Printer Management Endpoints
    void register_printer_endpoints();

    // Model Management Endpoints
    void register_model_endpoints();

    // Slicing Endpoints
    void register_slicing_endpoints();

    // Status Endpoints
    void register_status_endpoints();

    // Settings Endpoints
    void register_settings_endpoints();

    // File Management Endpoints
    void register_file_endpoints();

    // Real-time Updates
    void broadcast_printer_status(const PrinterStatus& status);
    void broadcast_print_progress(const std::string& job_id, double progress);
    void broadcast_notification(const std::string& type, const std::string& message);

    // Data Management
    void add_printer(const PrinterStatus& printer);
    void update_printer_status(const std::string& printer_id, const PrinterStatus& status);
    void remove_printer(const std::string& printer_id);

    void add_model(const ModelInfo& model);
    void remove_model(const std::string& model_id);

    void add_print_job(const PrintJob& job);
    void update_print_job(const std::string& job_id, const PrintJob& job);
    void remove_print_job(const std::string& job_id);

    // Utility Functions
    std::string generate_uuid() const;
    std::string get_current_timestamp() const;
    APIResponse create_json_response(int status_code, const std::string& json_content);
    APIResponse create_error_response(int status_code, const std::string& error_message);
    std::string escape_json_string(const std::string& input) const;

private:
    // Server Management
    std::atomic<bool> running_;
    int port_;
    std::string auth_token_;

    // Route Handlers
    std::map<std::string, RequestHandler> routes_; // method:path -> handler
    std::map<std::string, WebSocketHandler> websocket_routes_; // path -> handler

    // Data Storage
    std::map<std::string, PrinterStatus> printers_;
    std::map<std::string, ModelInfo> models_;
    std::map<std::string, PrintJob> print_jobs_;
    std::map<std::string, std::string> user_settings_;

    // Threading
    mutable std::mutex data_mutex_;
    mutable std::mutex routes_mutex_;
    mutable std::mutex websocket_mutex_;
    std::thread server_thread_;
    std::condition_variable shutdown_condition_;

    // Core Components
    std::shared_ptr<SliceEngine> slice_engine_;
    std::shared_ptr<MultiFormatLoader> model_loader_;

    // Private Methods
    void server_loop();
    void handle_request(const APIRequest& request, APIResponse& response);
    void handle_websocket_message(const std::string& client_id, const std::string& message);

    // Route Handler Implementations
    APIResponse handle_get_printers(const APIRequest& request);
    APIResponse handle_get_printer(const APIRequest& request);
    APIResponse handle_update_printer(const APIRequest& request);
    APIResponse handle_delete_printer(const APIRequest& request);

    APIResponse handle_upload_model(const APIRequest& request);
    APIResponse handle_get_models(const APIRequest& request);
    APIResponse handle_get_model(const APIRequest& request);
    APIResponse handle_delete_model(const APIRequest& request);

    APIResponse handle_slice_model(const APIRequest& request);
    APIResponse handle_get_slicing_status(const APIRequest& request);
    APIResponse handle_cancel_slicing(const APIRequest& request);

    APIResponse handle_get_status(const APIRequest& request);
    APIResponse handle_get_system_info(const APIRequest& request);

    APIResponse handle_get_settings(const APIRequest& request);
    APIResponse handle_update_settings(const APIRequest& request);
    APIResponse handle_get_presets(const APIRequest& request);

    APIResponse handle_list_files(const APIRequest& request);
    APIResponse handle_download_file(const APIRequest& request);
    APIResponse handle_delete_file(const APIRequest& request);
    APIResponse handle_upload_file(const APIRequest& request);

    // WebSocket Handlers
    void handle_websocket_connection(const std::string& client_id);
    void handle_websocket_disconnection(const std::string& client_id);
    void handle_status_subscription(const std::string& client_id, const std::string& message);

    // Helper Methods
    std::vector<std::string> split_path(const std::string& path) const;
    std::map<std::string, std::string> parse_query_string(const std::string& query) const;
    std::string get_file_extension(const std::string& filename) const;
    bool is_valid_model_file(const std::string& filename) const;
    bool is_valid_gcode_file(const std::string& filename) const;
    std::string get_mime_type(const std::string& filename) const;

    // Configuration
    static const int MAX_FILE_SIZE = 100 * 1024 * 1024; // 100MB
    static const int MAX_UPLOAD_FILES = 10;
    static const int MAX_CONCURRENT_CONNECTIONS = 100;
    static const int WEBSOCKET_PING_INTERVAL = 30; // seconds
};

// Global API instance
extern std::unique_ptr<RestAPIFramework> g_rest_api;

// Utility Functions
std::string serialize_to_json(const PrinterStatus& status);
std::string serialize_to_json(const ModelInfo& model);
std::string serialize_to_json(const PrintJob& job);
std::string serialize_to_json(const std::vector<PrinterStatus>& printers);
std::string serialize_to_json(const std::vector<ModelInfo>& models);
std::string serialize_to_json(const std::vector<PrintJob>& jobs);

} // namespace API
} // namespace TurboSnail