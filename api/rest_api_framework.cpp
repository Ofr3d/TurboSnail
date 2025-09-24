#include "rest_api_framework.hpp"
// Standalone mobile API - removed complex dependencies

#include <nlohmann/json.hpp>
#include <httplib.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <random>
#include <chrono>
#include <regex>

using json = nlohmann::json;

namespace TurboSnail {
namespace API {

// Global API instance
std::unique_ptr<RestAPIFramework> g_rest_api;

RestAPIFramework::RestAPIFramework()
    : running_(false)
    , port_(8080)
    , web_server_(nullptr)
    , slice_engine_(nullptr)
    , model_loader_(nullptr) {

    // Initialize core components
    slice_engine_ = std::make_shared<SliceEngine>();
    model_loader_ = std::make_shared<MultiFormatLoader>();
    web_server_ = std::make_unique<TurboSnailWebServer>(port_);

    // Set up logging
    Logging::get().info("RestAPIFramework initialized");
}

RestAPIFramework::~RestAPIFramework() {
    shutdown();
}

bool RestAPIFramework::initialize(int port) {
    port_ = port;

    // Register all API endpoints
    register_printer_endpoints();
    register_model_endpoints();
    register_slicing_endpoints();
    register_status_endpoints();
    register_settings_endpoints();
    register_file_endpoints();

    // Start the server in a separate thread
    running_ = true;
    server_thread_ = std::thread(&RestAPIFramework::server_loop, this);

    Logging::get().info("REST API server started on port {}", port_);
    return true;
}

void RestAPIFramework::shutdown() {
    if (running_) {
        running_ = false;
        shutdown_condition_.notify_all();

        if (server_thread_.joinable()) {
            server_thread_.join();
        }

        if (web_server_) {
            web_server_->stop();
        }

        Logging::get().info("REST API server shutdown complete");
    }
}

void RestAPIFramework::register_route(const std::string& method, const std::string& path, RequestHandler handler) {
    std::lock_guard<std::mutex> lock(routes_mutex_);
    std::string route_key = method + ":" + path;
    routes_[route_key] = handler;
    Logging::get().debug("Registered route: {} {}", method, path);
}

void RestAPIFramework::register_websocket_route(const std::string& path, WebSocketHandler handler) {
    std::lock_guard<std::mutex> lock(websocket_mutex_);
    websocket_routes_[path] = handler;
    Logging::get().debug("Registered WebSocket route: {}", path);
}

bool RestAPIFramework::authenticate_request(const APIRequest& request) const {
    if (auth_token_.empty()) {
        return true; // No authentication required
    }

    auto it = request.headers.find("Authorization");
    if (it == request.headers.end()) {
        return false;
    }

    // Check Bearer token format
    const std::string& auth_header = it->second;
    const std::string prefix = "Bearer ";
    if (auth_header.substr(0, prefix.length()) != prefix) {
        return false;
    }

    std::string token = auth_header.substr(prefix.length());
    return token == auth_token_;
}

void RestAPIFramework::register_printer_endpoints() {
    register_route("GET", "/api/printers", [this](const APIRequest& req) { return handle_get_printers(req); });
    register_route("GET", "/api/printers/{id}", [this](const APIRequest& req) { return handle_get_printer(req); });
    register_route("PUT", "/api/printers/{id}", [this](const APIRequest& req) { return handle_update_printer(req); });
    register_route("DELETE", "/api/printers/{id}", [this](const APIRequest& req) { return handle_delete_printer(req); });

    register_websocket_route("/ws/printers", [this](const std::string& client_id, const std::string& message) {
        handle_status_subscription(client_id, message);
    });
}

void RestAPIFramework::register_model_endpoints() {
    register_route("POST", "/api/models/upload", [this](const APIRequest& req) { return handle_upload_model(req); });
    register_route("GET", "/api/models", [this](const APIRequest& req) { return handle_get_models(req); });
    register_route("GET", "/api/models/{id}", [this](const APIRequest& req) { return handle_get_model(req); });
    register_route("DELETE", "/api/models/{id}", [this](const APIRequest& req) { return handle_delete_model(req); });
}

void RestAPIFramework::register_slicing_endpoints() {
    register_route("POST", "/api/slicing/slice", [this](const APIRequest& req) { return handle_slice_model(req); });
    register_route("GET", "/api/slicing/status/{job_id}", [this](const APIRequest& req) { return handle_get_slicing_status(req); });
    register_route("DELETE", "/api/slicing/cancel/{job_id}", [this](const APIRequest& req) { return handle_cancel_slicing(req); });
}

void RestAPIFramework::register_status_endpoints() {
    register_route("GET", "/api/status", [this](const APIRequest& req) { return handle_get_status(req); });
    register_route("GET", "/api/system/info", [this](const APIRequest& req) { return handle_get_system_info(req); });

    register_websocket_route("/ws/status", [this](const std::string& client_id, const std::string& message) {
        handle_status_subscription(client_id, message);
    });
}

void RestAPIFramework::register_settings_endpoints() {
    register_route("GET", "/api/settings", [this](const APIRequest& req) { return handle_get_settings(req); });
    register_route("PUT", "/api/settings", [this](const APIRequest& req) { return handle_update_settings(req); });
    register_route("GET", "/api/settings/presets", [this](const APIRequest& req) { return handle_get_presets(req); });
}

void RestAPIFramework::register_file_endpoints() {
    register_route("GET", "/api/files", [this](const APIRequest& req) { return handle_list_files(req); });
    register_route("GET", "/api/files/{filename}", [this](const APIRequest& req) { return handle_download_file(req); });
    register_route("DELETE", "/api/files/{filename}", [this](const APIRequest& req) { return handle_delete_file(req); });
    register_route("POST", "/api/files/upload", [this](const APIRequest& req) { return handle_upload_file(req); });
}

void RestAPIFramework::broadcast_printer_status(const PrinterStatus& status) {
    std::lock_guard<std::mutex> lock(websocket_mutex_);

    json status_json = {
        {"type", "printer_status"},
        {"printer_id", status.id},
        {"status", status.status},
        {"progress", status.progress},
        {"temperature_bed", status.temperature_bed},
        {"temperature_extruder", status.temperature_extruder},
        {"time_remaining", status.time_remaining},
        {"current_file", status.current_file},
        {"error_message", status.error_message},
        {"timestamp", get_current_timestamp()}
    };

    std::string message = status_json.dump();

    // Broadcast to all subscribed WebSocket clients
    for (auto& [path, handler] : websocket_routes_) {
        if (path == "/ws/printers" || path == "/ws/status") {
            // In a real implementation, we would maintain a list of connected clients
            // and send messages to specific clients based on their subscriptions
            handler("", message);
        }
    }
}

void RestAPIFramework::broadcast_print_progress(const std::string& job_id, double progress) {
    std::lock_guard<std::mutex> lock(websocket_mutex_);

    json progress_json = {
        {"type", "print_progress"},
        {"job_id", job_id},
        {"progress", progress},
        {"timestamp", get_current_timestamp()}
    };

    std::string message = progress_json.dump();

    // Broadcast to all subscribed WebSocket clients
    for (auto& [path, handler] : websocket_routes_) {
        if (path == "/ws/status") {
            handler("", message);
        }
    }
}

void RestAPIFramework::broadcast_notification(const std::string& type, const std::string& message) {
    std::lock_guard<std::mutex> lock(websocket_mutex_);

    json notification_json = {
        {"type", "notification"},
        {"notification_type", type},
        {"message", message},
        {"timestamp", get_current_timestamp()}
    };

    std::string message_str = notification_json.dump();

    // Broadcast to all WebSocket clients
    for (auto& [path, handler] : websocket_routes_) {
        handler("", message_str);
    }
}

void RestAPIFramework::add_printer(const PrinterStatus& printer) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    printers_[printer.id] = printer;
    Logging::get().info("Added printer: {}", printer.name);
}

void RestAPIFramework::update_printer_status(const std::string& printer_id, const PrinterStatus& status) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    auto it = printers_.find(printer_id);
    if (it != printers_.end()) {
        it->second = status;
        broadcast_printer_status(status);
        Logging::get().debug("Updated printer status: {}", printer_id);
    }
}

void RestAPIFramework::remove_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    printers_.erase(printer_id);
    Logging::get().info("Removed printer: {}", printer_id);
}

void RestAPIFramework::add_model(const ModelInfo& model) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    models_[model.id] = model;
    Logging::get().info("Added model: {}", model.filename);
}

void RestAPIFramework::remove_model(const std::string& model_id) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    models_.erase(model_id);
    Logging::get().info("Removed model: {}", model_id);
}

void RestAPIFramework::add_print_job(const PrintJob& job) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    print_jobs_[job.id] = job;
    Logging::get().info("Added print job: {}", job.id);
}

void RestAPIFramework::update_print_job(const std::string& job_id, const PrintJob& job) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    auto it = print_jobs_.find(job_id);
    if (it != print_jobs_.end()) {
        it->second = job;
        Logging::get().debug("Updated print job: {}", job_id);
    }
}

void RestAPIFramework::remove_print_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    print_jobs_.erase(job_id);
    Logging::get().info("Removed print job: {}", job_id);
}

// Server loop implementation
void RestAPIFramework::server_loop() {
    httplib::Server server;

    // Set up routes
    server.Get("/api/printers", [this](const httplib::Request& req, httplib::Response& res) {
        APIRequest api_req{"GET", "/api/printers", {}, "", {}};
        APIResponse api_res = handle_get_printers(api_req);
        res.status = api_res.status_code;
        res.set_content(api_res.body, api_res.content_type);
    });

    server.Get("/api/printers/(.*)", [this](const httplib::Request& req, httplib::Response& res) {
        APIRequest api_req{"GET", req.path, {}, "", {}};
        APIResponse api_res = handle_get_printer(api_req);
        res.status = api_res.status_code;
        res.set_content(api_res.body, api_res.content_type);
    });

    // Add more route handlers...

    // Start the server
    server.listen("0.0.0.0", port_);
}

// Handler implementations
APIResponse RestAPIFramework::handle_get_printers(const APIRequest& request) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    json printers_array = json::array();
    for (const auto& [id, printer] : printers_) {
        printers_array.push_back(json::parse(serialize_to_json(printer)));
    }

    return create_json_response(200, printers_array.dump());
}

APIResponse RestAPIFramework::handle_get_printer(const APIRequest& request) {
    std::string printer_id = request.path.substr(request.path.find_last_of('/') + 1);

    std::lock_guard<std::mutex> lock(data_mutex_);
    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        return create_error_response(404, "Printer not found");
    }

    return create_json_response(200, serialize_to_json(it->second));
}

APIResponse RestAPIFramework::handle_update_printer(const APIRequest& request) {
    if (!authenticate_request(request)) {
        return create_error_response(401, "Unauthorized");
    }

    try {
        json data = json::parse(request.body);
        std::string printer_id = request.path.substr(request.path.find_last_of('/') + 1);

        std::lock_guard<std::mutex> lock(data_mutex_);
        auto it = printers_.find(printer_id);
        if (it == printers_.end()) {
            return create_error_response(404, "Printer not found");
        }

        // Update printer fields
        if (data.contains("name")) it->second.name = data["name"];
        if (data.contains("status")) it->second.status = data["status"];
        if (data.contains("progress")) it->second.progress = data["progress"];
        if (data.contains("temperature_bed")) it->second.temperature_bed = data["temperature_bed"];
        if (data.contains("temperature_extruder")) it->second.temperature_extruder = data["temperature_extruder"];
        if (data.contains("time_remaining")) it->second.time_remaining = data["time_remaining"];
        if (data.contains("current_file")) it->second.current_file = data["current_file"];
        if (data.contains("error_message")) it->second.error_message = data["error_message"];

        it->second.last_update = std::chrono::system_clock::now();

        return create_json_response(200, serialize_to_json(it->second));
    } catch (const json::exception& e) {
        return create_error_response(400, "Invalid JSON: " + std::string(e.what()));
    }
}

APIResponse RestAPIFramework::handle_delete_printer(const APIRequest& request) {
    if (!authenticate_request(request)) {
        return create_error_response(401, "Unauthorized");
    }

    std::string printer_id = request.path.substr(request.path.find_last_of('/') + 1);

    std::lock_guard<std::mutex> lock(data_mutex_);
    if (printers_.erase(printer_id) == 0) {
        return create_error_response(404, "Printer not found");
    }

    json response = {{"message", "Printer deleted successfully"}};
    return create_json_response(200, response.dump());
}

// Additional handler implementations would follow the same pattern...

// Utility implementations
std::string RestAPIFramework::generate_uuid() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string uuid = "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx";
    for (char& c : uuid) {
        if (c == 'x') {
            c = hex_chars[dis(gen)];
        } else if (c == 'y') {
            c = hex_chars[dis(gen) & 0x3 | 0x8];
        }
    }
    return uuid;
}

std::string RestAPIFramework::get_current_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    return ss.str();
}

APIResponse RestAPIFramework::create_json_response(int status_code, const std::string& json_content) {
    APIResponse response;
    response.status_code = status_code;
    response.body = json_content;
    response.content_type = "application/json";
    response.headers["Access-Control-Allow-Origin"] = "*";
    response.headers["Access-Control-Allow-Methods"] = "GET, POST, PUT, DELETE, OPTIONS";
    response.headers["Access-Control-Allow-Headers"] = "Content-Type, Authorization";
    return response;
}

APIResponse RestAPIFramework::create_error_response(int status_code, const std::string& error_message) {
    json error = {
        {"error", error_message},
        {"status", status_code},
        {"timestamp", get_current_timestamp()}
    };
    return create_json_response(status_code, error.dump());
}

std::string RestAPIFramework::escape_json_string(const std::string& input) const {
    std::string result;
    result.reserve(input.length() * 2);

    for (char c : input) {
        switch (c) {
            case '"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b"; break;
            case '\f': result += "\\f"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 32) {
                    char buffer[7];
                    snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned char>(c));
                    result += buffer;
                } else {
                    result += c;
                }
        }
    }
    return result;
}

// Helper method implementations
std::vector<std::string> RestAPIFramework::split_path(const std::string& path) const {
    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string part;

    while (std::getline(ss, part, '/')) {
        if (!part.empty()) {
            parts.push_back(part);
        }
    }

    return parts;
}

std::map<std::string, std::string> RestAPIFramework::parse_query_string(const std::string& query) const {
    std::map<std::string, std::string> params;
    std::stringstream ss(query);
    std::string pair;

    while (std::getline(ss, pair, '&')) {
        size_t eq_pos = pair.find('=');
        if (eq_pos != std::string::npos) {
            std::string key = pair.substr(0, eq_pos);
            std::string value = pair.substr(eq_pos + 1);
            params[key] = value;
        }
    }

    return params;
}

std::string RestAPIFramework::get_file_extension(const std::string& filename) const {
    size_t dot_pos = filename.find_last_of('.');
    if (dot_pos != std::string::npos) {
        return filename.substr(dot_pos + 1);
    }
    return "";
}

bool RestAPIFramework::is_valid_model_file(const std::string& filename) const {
    std::string ext = get_file_extension(filename);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext == "stl" || ext == "obj" || ext == "3mf" || ext == "ply" || ext == "step";
}

bool RestAPIFramework::is_valid_gcode_file(const std::string& filename) const {
    std::string ext = get_file_extension(filename);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext == "gcode" || ext == "gco";
}

std::string RestAPIFramework::get_mime_type(const std::string& filename) const {
    std::string ext = get_file_extension(filename);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == "stl") return "application/sla";
    if (ext == "obj") return "model/obj";
    if (ext == "3mf") return "model/3mf";
    if (ext == "ply") return "application/ply";
    if (ext == "step") return "application/STEP";
    if (ext == "gcode" || ext == "gco") return "text/plain";
    if (ext == "json") return "application/json";

    return "application/octet-stream";
}

} // namespace API
} // namespace TurboSnail