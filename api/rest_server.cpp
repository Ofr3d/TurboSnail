/**
 * @file rest_server.cpp
 * @brief REST API Server Implementation for TurboSnail Web Interface
 */

#include "rest_server.hpp"

// HTTP library - using local httplib header
#include "httplib.h"

// JSON library - simple JSON implementation
#include <sstream>
#include <iomanip>
#include <regex>
#include <filesystem>
#include <fstream>
#include <random>
#include <chrono>

namespace turbo_snail {
namespace api {

// Simple JSON utility functions
namespace json_utils {
    
std::string escape_json_string(const std::string& input) {
    std::string output;
    for (char c : input) {
        switch (c) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default: output += c; break;
        }
    }
    return output;
}

std::string to_json_object(const std::map<std::string, std::string>& obj) {
    std::stringstream ss;
    ss << "{";
    bool first = true;
    for (const auto& [key, value] : obj) {
        if (!first) ss << ",";
        ss << "\"" << escape_json_string(key) << "\":\"" << escape_json_string(value) << "\"";
        first = false;
    }
    ss << "}";
    return ss.str();
}

std::string to_json_array(const std::vector<std::string>& arr) {
    std::stringstream ss;
    ss << "[";
    bool first = true;
    for (const auto& item : arr) {
        if (!first) ss << ",";
        ss << "\"" << escape_json_string(item) << "\"";
        first = false;
    }
    ss << "]";
    return ss.str();
}

std::map<std::string, std::string> parse_simple_json(const std::string& json) {
    std::map<std::string, std::string> result;
    
    // Simple regex-based JSON parsing for key-value pairs
    std::regex key_value_regex(R"("([^"]+)"\s*:\s*"([^"]*)")");
    std::sregex_iterator iter(json.begin(), json.end(), key_value_regex);
    std::sregex_iterator end;
    
    for (; iter != end; ++iter) {
        std::smatch match = *iter;
        result[match[1].str()] = match[2].str();
    }
    
    return result;
}

} // namespace json_utils

RestApiServer::RestApiServer(const ServerConfig& config)
    : config_(config)
    , logger_(utils::Logger::instance())
    , backend_(std::make_unique<GUI::BackendIntegration>())
{
    // Create directories if they don't exist
    std::filesystem::create_directories(config_.upload_directory);
    std::filesystem::create_directories(config_.output_directory);
    
    logger_.info("REST API Server initialized on " + config_.host + ":" + std::to_string(config_.port));
}

RestApiServer::~RestApiServer() {
    stop();
}

bool RestApiServer::start() {
    if (running_) {
        logger_.warn("REST API Server is already running");
        return false;
    }
    
    logger_.info("Starting REST API Server...");
    
    server_thread_ = std::make_unique<std::thread>([this]() {
        httplib::Server server;
        
        // Configure server
        server.set_mount_point("/", "./web");  // Serve static files
        server.set_file_extension_and_mimetype_mapping("gcode", "text/plain");
        
        // Add CORS middleware
        if (config_.enable_cors) {
            server.set_pre_routing_handler([this](const httplib::Request& req, httplib::Response& res) {
                add_cors_headers(res.headers);
                return httplib::Server::HandlerResponse::Unhandled;
            });
            
            // Handle preflight requests
            server.Options(".*", [this](const httplib::Request& req, httplib::Response& res) {
                add_cors_headers(res.headers);
                return;
            });
        }
        
        // File Management Endpoints
        server.Post("/api/upload", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_file_upload(req.get_header_value("Content-Type"), req.body, req.headers);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Get("/api/files", [this](const httplib::Request& req, httplib::Response& res) {
            std::map<std::string, std::string> params;
            for (const auto& p : req.params) {
                params[p.first] = p.second;
            }
            auto response = handle_file_list(params);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Get(R"(/api/files/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_file_info(req.matches[1]);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Delete(R"(/api/files/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_file_delete(req.matches[1]);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        // Model Analysis Endpoints
        server.Post(R"(/api/models/([^/]+)/analyze)", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_model_analyze(req.matches[1]);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Post(R"(/api/models/([^/]+)/repair)", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_model_repair(req.matches[1]);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        // Slicing Endpoints
        server.Post("/api/slice", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_slice_start(req.body);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Get(R"(/api/slice/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_slice_status(req.matches[1]);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Delete(R"(/api/slice/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_slice_cancel(req.matches[1]);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Get("/api/slice", [this](const httplib::Request& req, httplib::Response& res) {
            std::map<std::string, std::string> params;
            for (const auto& p : req.params) {
                params[p.first] = p.second;
            }
            auto response = handle_slice_list(params);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        // Configuration Endpoints
        server.Get("/api/settings", [this](const httplib::Request& req, httplib::Response& res) {
            std::map<std::string, std::string> params;
            for (const auto& p : req.params) {
                params[p.first] = p.second;
            }
            auto response = handle_settings_get(params);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Post("/api/settings", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_settings_update(req.body);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        // Preset Management
        server.Get(R"(/api/presets/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_presets_list(req.matches[1]);
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        // Material and Printer Management
        server.Get("/api/materials", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_materials_list();
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Get("/api/printers", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_printers_list();
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        // G-code Endpoints
        server.Get(R"(/api/gcode/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_gcode_download(req.matches[1]);
            if (response.success && response.data.count("filepath")) {
                // Serve the actual G-code file
                std::ifstream file(response.data["filepath"]);
                if (file) {
                    res.body = std::string(std::istreambuf_iterator<char>(file), 
                                         std::istreambuf_iterator<char>());
                    res.set_header("Content-Type", "text/plain");
                    res.set_header("Content-Disposition", 
                                 "attachment; filename=\"" + response.data["filename"] + "\"");
                } else {
                    res.status = 404;
                    res.body = to_json(create_error_response(404, "G-code file not found"));
                }
            } else {
                res.status = response.status_code;
                res.body = to_json(response);
                res.set_header("Content-Type", "application/json");
            }
        });
        
        // System Information
        server.Get("/api/system/info", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_system_info();
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        server.Get("/api/system/health", [this](const httplib::Request& req, httplib::Response& res) {
            auto response = handle_system_health();
            res.status = response.status_code;
            res.body = to_json(response);
            res.set_header("Content-Type", "application/json");
        });
        
        // Start server
        running_ = true;
        logger_.info("REST API Server started on http://" + config_.host + ":" + std::to_string(config_.port));
        
        if (!server.listen(config_.host, config_.port)) {
            logger_.error("Failed to start REST API Server");
            running_ = false;
        }
    });
    
    // Wait a bit for server to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    return running_;
}

void RestApiServer::stop() {
    if (!running_) return;
    
    logger_.info("Stopping REST API Server...");
    running_ = false;
    
    if (server_thread_ && server_thread_->joinable()) {
        server_thread_->join();
    }
    
    // Stop worker threads
    for (auto& worker : worker_threads_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    worker_threads_.clear();
    
    logger_.info("REST API Server stopped");
}

std::map<std::string, std::string> RestApiServer::get_server_status() const {
    std::map<std::string, std::string> status;
    status["running"] = running_ ? "true" : "false";
    status["host"] = config_.host;
    status["port"] = std::to_string(config_.port);
    status["uploaded_files"] = std::to_string(uploaded_files_.size());
    status["active_jobs"] = std::to_string(slicing_jobs_.size());
    status["websocket_clients"] = std::to_string(websocket_clients_.size());
    return status;
}

// File Management Handlers
ApiResponse RestApiServer::handle_file_upload(const std::string& content_type, 
                                            const std::string& body,
                                            const std::map<std::string, std::string>& headers) {
    try {
        // Parse multipart form data (simplified)
        std::string boundary;
        auto pos = content_type.find("boundary=");
        if (pos != std::string::npos) {
            boundary = "--" + content_type.substr(pos + 9);
        } else {
            return create_error_response(400, "Invalid multipart request");
        }
        
        // Extract file content and filename (simplified parsing)
        auto boundary_pos = body.find(boundary);
        if (boundary_pos == std::string::npos) {
            return create_error_response(400, "Invalid file upload format");
        }
        
        // Find filename
        std::string filename;
        std::regex filename_regex(R"(filename="([^"]+)")");
        std::smatch match;
        if (std::regex_search(body, match, filename_regex)) {
            filename = match[1].str();
        } else {
            return create_error_response(400, "No filename provided");
        }
        
        // Check file extension
        std::string extension = get_file_extension(filename);
        if (!is_supported_format(extension)) {
            return create_error_response(400, "Unsupported file format: " + extension);
        }
        
        // Find file content (simplified - just get content after double CRLF)
        auto content_start = body.find("\r\n\r\n");
        if (content_start == std::string::npos) {
            return create_error_response(400, "Invalid file content");
        }
        content_start += 4;
        
        auto content_end = body.find("\r\n--" + boundary.substr(2), content_start);
        if (content_end == std::string::npos) {
            content_end = body.length();
        }
        
        std::string file_content = body.substr(content_start, content_end - content_start);
        
        // Save file
        std::string upload_id = generate_unique_id();
        std::string saved_path = save_uploaded_file(filename, file_content);
        
        // Create file record
        UploadedFile uploaded_file;
        uploaded_file.filename = filename;
        uploaded_file.filepath = saved_path;
        uploaded_file.content_type = get_mime_type(extension);
        uploaded_file.file_size = file_content.size();
        uploaded_file.upload_id = upload_id;
        uploaded_file.upload_time = std::chrono::system_clock::now();
        
        {
            std::lock_guard<std::mutex> lock(files_mutex_);
            uploaded_files_[upload_id] = uploaded_file;
        }
        
        logger_.info("File uploaded: " + filename + " (ID: " + upload_id + ")");
        
        std::map<std::string, std::string> response_data;
        response_data["upload_id"] = upload_id;
        response_data["filename"] = filename;
        response_data["file_size"] = std::to_string(file_content.size());
        response_data["content_type"] = uploaded_file.content_type;
        
        return create_success_response("File uploaded successfully", response_data);
        
    } catch (const std::exception& e) {
        logger_.error("File upload error: " + std::string(e.what()));
        return create_error_response(500, "File upload failed: " + std::string(e.what()));
    }
}

ApiResponse RestApiServer::handle_file_list(const std::map<std::string, std::string>& params) {
    std::lock_guard<std::mutex> lock(files_mutex_);
    
    std::map<std::string, std::string> response_data;
    std::vector<std::string> file_list;
    
    for (const auto& [id, file] : uploaded_files_) {
        file_list.push_back(to_json(file));
    }
    
    response_data["files"] = json_utils::to_json_array(file_list);
    response_data["count"] = std::to_string(uploaded_files_.size());
    
    return create_success_response("Files retrieved successfully", response_data);
}

ApiResponse RestApiServer::handle_file_info(const std::string& file_id) {
    std::lock_guard<std::mutex> lock(files_mutex_);
    
    auto it = uploaded_files_.find(file_id);
    if (it == uploaded_files_.end()) {
        return create_error_response(404, "File not found");
    }
    
    const auto& file = it->second;
    std::map<std::string, std::string> response_data;
    response_data["upload_id"] = file.upload_id;
    response_data["filename"] = file.filename;
    response_data["filepath"] = file.filepath;
    response_data["content_type"] = file.content_type;
    response_data["file_size"] = std::to_string(file.file_size);
    
    return create_success_response("File info retrieved", response_data);
}

ApiResponse RestApiServer::handle_file_delete(const std::string& file_id) {
    std::lock_guard<std::mutex> lock(files_mutex_);
    
    auto it = uploaded_files_.find(file_id);
    if (it == uploaded_files_.end()) {
        return create_error_response(404, "File not found");
    }
    
    // Delete physical file
    try {
        std::filesystem::remove(it->second.filepath);
    } catch (const std::exception& e) {
        logger_.warn("Failed to delete physical file: " + std::string(e.what()));
    }
    
    uploaded_files_.erase(it);
    
    return create_success_response("File deleted successfully");
}

// Model Analysis Handlers
ApiResponse RestApiServer::handle_model_analyze(const std::string& file_id) {
    std::lock_guard<std::mutex> lock(files_mutex_);
    
    auto it = uploaded_files_.find(file_id);
    if (it == uploaded_files_.end()) {
        return create_error_response(404, "File not found");
    }
    
    try {
        // Load and analyze model using backend
        if (!backend_->LoadModel(it->second.filepath)) {
            return create_error_response(500, "Failed to load model for analysis");
        }
        
        auto model_info = backend_->GetModelInfo();
        
        std::map<std::string, std::string> response_data;
        response_data["triangle_count"] = std::to_string(model_info.triangle_count);
        response_data["vertex_count"] = std::to_string(model_info.vertex_count);
        response_data["volume"] = std::to_string(model_info.volume);
        response_data["surface_area"] = std::to_string(model_info.surface_area);
        response_data["is_manifold"] = model_info.is_manifold ? "true" : "false";
        response_data["has_errors"] = model_info.has_errors ? "true" : "false";
        response_data["x_size"] = std::to_string(model_info.bounds.x_max - model_info.bounds.x_min);
        response_data["y_size"] = std::to_string(model_info.bounds.y_max - model_info.bounds.y_min);
        response_data["z_size"] = std::to_string(model_info.bounds.z_max - model_info.bounds.z_min);
        
        return create_success_response("Model analyzed successfully", response_data);
        
    } catch (const std::exception& e) {
        logger_.error("Model analysis error: " + std::string(e.what()));
        return create_error_response(500, "Model analysis failed: " + std::string(e.what()));
    }
}

ApiResponse RestApiServer::handle_model_repair(const std::string& file_id) {
    std::lock_guard<std::mutex> lock(files_mutex_);
    
    auto it = uploaded_files_.find(file_id);
    if (it == uploaded_files_.end()) {
        return create_error_response(404, "File not found");
    }
    
    try {
        if (!backend_->LoadModel(it->second.filepath)) {
            return create_error_response(500, "Failed to load model for repair");
        }
        
        backend_->RepairModel();
        
        return create_success_response("Model repaired successfully");
        
    } catch (const std::exception& e) {
        logger_.error("Model repair error: " + std::string(e.what()));
        return create_error_response(500, "Model repair failed: " + std::string(e.what()));
    }
}

// Slicing Handlers
ApiResponse RestApiServer::handle_slice_start(const std::string& body) {
    try {
        auto params = json_utils::parse_simple_json(body);
        
        if (params.find("file_id") == params.end()) {
            return create_error_response(400, "Missing file_id parameter");
        }
        
        std::string file_id = params["file_id"];
        
        // Find uploaded file
        std::lock_guard<std::mutex> files_lock(files_mutex_);
        auto file_it = uploaded_files_.find(file_id);
        if (file_it == uploaded_files_.end()) {
            return create_error_response(404, "File not found");
        }
        
        // Parse print configuration
        config::PrintConfig print_config;
        // TODO: Parse configuration from params
        
        // Create slicing job
        std::string job_id = create_slicing_job(file_it->second.filepath, print_config);
        
        // Start slicing in background thread
        worker_threads_.emplace_back([this, job_id]() {
            execute_slicing_job(job_id);
        });
        
        std::map<std::string, std::string> response_data;
        response_data["job_id"] = job_id;
        response_data["status"] = "started";
        
        return create_success_response("Slicing job started", response_data);
        
    } catch (const std::exception& e) {
        logger_.error("Slice start error: " + std::string(e.what()));
        return create_error_response(500, "Failed to start slicing: " + std::string(e.what()));
    }
}

ApiResponse RestApiServer::handle_slice_status(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    
    auto it = slicing_jobs_.find(job_id);
    if (it == slicing_jobs_.end()) {
        return create_error_response(404, "Job not found");
    }
    
    const auto& job = *it->second;
    std::map<std::string, std::string> response_data;
    response_data["job_id"] = job_id;
    response_data["status"] = job.status;
    response_data["progress"] = std::to_string(job.progress.load());
    response_data["current_step"] = job.current_step;
    
    if (job.status == "completed") {
        response_data["total_layers"] = std::to_string(job.results.total_layers);
        response_data["print_time"] = std::to_string(job.results.print_time_estimate);
        response_data["filament_length"] = std::to_string(job.results.filament_length);
    } else if (job.status == "error") {
        response_data["error_message"] = job.error_message;
    }
    
    return create_success_response("Job status retrieved", response_data);
}

ApiResponse RestApiServer::handle_slice_cancel(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    
    auto it = slicing_jobs_.find(job_id);
    if (it == slicing_jobs_.end()) {
        return create_error_response(404, "Job not found");
    }
    
    it->second->is_running = false;
    it->second->status = "cancelled";
    
    return create_success_response("Job cancelled successfully");
}

ApiResponse RestApiServer::handle_slice_list(const std::map<std::string, std::string>& params) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    
    std::vector<std::string> job_list;
    for (const auto& [id, job] : slicing_jobs_) {
        job_list.push_back(to_json(*job));
    }
    
    std::map<std::string, std::string> response_data;
    response_data["jobs"] = json_utils::to_json_array(job_list);
    response_data["count"] = std::to_string(slicing_jobs_.size());
    
    return create_success_response("Jobs retrieved successfully", response_data);
}

// Configuration Handlers
ApiResponse RestApiServer::handle_settings_get(const std::map<std::string, std::string>& params) {
    const auto& config = backend_->GetCurrentConfig();
    
    // TODO: Convert PrintConfig to JSON response
    std::map<std::string, std::string> response_data;
    response_data["layer_height"] = "0.2";  // Example values
    response_data["infill_density"] = "0.15";
    response_data["print_speed"] = "50";
    
    return create_success_response("Settings retrieved", response_data);
}

ApiResponse RestApiServer::handle_settings_update(const std::string& body) {
    try {
        auto params = json_utils::parse_simple_json(body);
        
        // TODO: Parse and apply settings to backend
        // config::PrintConfig new_config = parse_print_config(body);
        // backend_->UpdatePrintConfig(new_config);
        
        return create_success_response("Settings updated successfully");
        
    } catch (const std::exception& e) {
        return create_error_response(500, "Failed to update settings: " + std::string(e.what()));
    }
}

ApiResponse RestApiServer::handle_presets_list(const std::string& type) {
    try {
        std::vector<std::string> preset_names;
        
        if (type == "quality") {
            auto categorized = config::QualityPresetManager::get_categorized_presets();
            for (const auto& [category, presets] : categorized) {
                preset_names.insert(preset_names.end(), presets.begin(), presets.end());
            }
        }
        
        std::map<std::string, std::string> response_data;
        response_data["presets"] = json_utils::to_json_array(preset_names);
        response_data["type"] = type;
        
        return create_success_response("Presets retrieved", response_data);
        
    } catch (const std::exception& e) {
        return create_error_response(500, "Failed to retrieve presets: " + std::string(e.what()));
    }
}

ApiResponse RestApiServer::handle_materials_list() {
    try {
        auto materials = config::MaterialProfileManager::load_material_database();
        
        std::vector<std::string> material_names;
        for (const auto& material : materials) {
            material_names.push_back(material.name);
        }
        
        std::map<std::string, std::string> response_data;
        response_data["materials"] = json_utils::to_json_array(material_names);
        response_data["count"] = std::to_string(materials.size());
        
        return create_success_response("Materials retrieved", response_data);
        
    } catch (const std::exception& e) {
        return create_error_response(500, "Failed to retrieve materials: " + std::string(e.what()));
    }
}

ApiResponse RestApiServer::handle_printers_list() {
    try {
        auto printers = config::PrinterProfileManager::load_printer_database();
        
        std::vector<std::string> printer_names;
        for (const auto& printer : printers) {
            printer_names.push_back(printer.name);
        }
        
        std::map<std::string, std::string> response_data;
        response_data["printers"] = json_utils::to_json_array(printer_names);
        response_data["count"] = std::to_string(printers.size());
        
        return create_success_response("Printers retrieved", response_data);
        
    } catch (const std::exception& e) {
        return create_error_response(500, "Failed to retrieve printers: " + std::string(e.what()));
    }
}

ApiResponse RestApiServer::handle_gcode_download(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    
    auto it = slicing_jobs_.find(job_id);
    if (it == slicing_jobs_.end()) {
        return create_error_response(404, "Job not found");
    }
    
    const auto& job = *it->second;
    if (job.status != "completed" || job.results.gcode_path.empty()) {
        return create_error_response(400, "G-code not available");
    }
    
    std::map<std::string, std::string> response_data;
    response_data["filepath"] = job.results.gcode_path;
    response_data["filename"] = std::filesystem::path(job.results.gcode_path).filename().string();
    
    return create_success_response("G-code ready for download", response_data);
}

ApiResponse RestApiServer::handle_system_info() {
    std::map<std::string, std::string> response_data;
    response_data["version"] = "1.0.0";
    response_data["build"] = "Debug";
    response_data["platform"] = "Windows";
    response_data["api_version"] = "1.0";
    
    auto gpu_status = backend_->GetGPUStatus();
    response_data["gpu_available"] = gpu_status.available ? "true" : "false";
    response_data["gpu_enabled"] = gpu_status.enabled ? "true" : "false";
    response_data["gpu_device"] = gpu_status.device_name;
    
    return create_success_response("System info retrieved", response_data);
}

ApiResponse RestApiServer::handle_system_health() {
    std::map<std::string, std::string> response_data;
    response_data["status"] = "healthy";
    response_data["uptime"] = "unknown";  // TODO: Track uptime
    response_data["memory_usage"] = "unknown";  // TODO: Get memory usage
    response_data["active_jobs"] = std::to_string(slicing_jobs_.size());
    
    return create_success_response("System is healthy", response_data);
}

// Job Management
std::string RestApiServer::create_slicing_job(const std::string& model_path, const config::PrintConfig& config) {
    std::string job_id = generate_unique_id();
    
    auto job = std::make_shared<SlicingJob>();
    job->job_id = job_id;
    job->model_path = model_path;
    job->output_path = config_.output_directory + "/" + job_id + ".gcode";
    job->config = config;
    job->is_running = false;
    job->progress = 0.0f;
    job->status = "pending";
    job->created_time = std::chrono::system_clock::now();
    
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    slicing_jobs_[job_id] = job;
    
    logger_.info("Created slicing job: " + job_id);
    return job_id;
}

void RestApiServer::execute_slicing_job(const std::string& job_id) {
    std::shared_ptr<SlicingJob> job;
    {
        std::lock_guard<std::mutex> lock(jobs_mutex_);
        auto it = slicing_jobs_.find(job_id);
        if (it == slicing_jobs_.end()) return;
        job = it->second;
    }
    
    try {
        job->is_running = true;
        job->status = "running";
        update_job_progress(job_id, 0.0f, "Loading model...");
        
        // Load model
        if (!backend_->LoadModel(job->model_path)) {
            fail_slicing_job(job_id, "Failed to load model");
            return;
        }
        
        update_job_progress(job_id, 0.2f, "Analyzing geometry...");
        
        // Configure backend with job settings
        backend_->UpdatePrintConfig(job->config);
        
        update_job_progress(job_id, 0.3f, "Starting slice operation...");
        
        // Set progress callback
        backend_->SetProgressCallback([this, job_id](const GUI::BackendIntegration::SliceProgress& progress) {
            update_job_progress(job_id, progress.progress, progress.current_step);
        });
        
        // Set completion callback
        backend_->SetCompletionCallback([this, job_id](const GUI::BackendIntegration::SliceResult& result) {
            if (result.success) {
                SlicingJob::Results job_results;
                job_results.total_layers = result.total_layers;
                job_results.print_time_estimate = result.estimated_print_time;
                job_results.filament_length = result.estimated_filament_length;
                job_results.gcode_path = result.gcode_path;
                
                complete_slicing_job(job_id, job_results);
            } else {
                fail_slicing_job(job_id, result.error_message);
            }
        });
        
        // Start slicing
        backend_->StartSlicing(job->output_path);
        
        // Wait for completion (the callbacks will handle the actual completion)
        while (job->is_running && job->status == "running") {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
    } catch (const std::exception& e) {
        fail_slicing_job(job_id, "Slicing error: " + std::string(e.what()));
    }
}

void RestApiServer::update_job_progress(const std::string& job_id, float progress, const std::string& step) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    auto it = slicing_jobs_.find(job_id);
    if (it != slicing_jobs_.end()) {
        it->second->progress = progress;
        it->second->current_step = step;
        
        // Broadcast to WebSocket clients
        broadcast_job_progress(job_id, *it->second);
    }
}

void RestApiServer::complete_slicing_job(const std::string& job_id, const SlicingJob::Results& results) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    auto it = slicing_jobs_.find(job_id);
    if (it != slicing_jobs_.end()) {
        it->second->is_running = false;
        it->second->status = "completed";
        it->second->progress = 1.0f;
        it->second->current_step = "Completed";
        it->second->results = results;
        it->second->completed_time = std::chrono::system_clock::now();
        
        logger_.info("Slicing job completed: " + job_id);
        broadcast_job_progress(job_id, *it->second);
    }
}

void RestApiServer::fail_slicing_job(const std::string& job_id, const std::string& error) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    auto it = slicing_jobs_.find(job_id);
    if (it != slicing_jobs_.end()) {
        it->second->is_running = false;
        it->second->status = "error";
        it->second->error_message = error;
        it->second->completed_time = std::chrono::system_clock::now();
        
        logger_.error("Slicing job failed: " + job_id + " - " + error);
        broadcast_job_progress(job_id, *it->second);
    }
}

// WebSocket Broadcasting (placeholder - requires WebSocket implementation)
void RestApiServer::broadcast_job_progress(const std::string& job_id, const SlicingJob& job) {
    // TODO: Implement WebSocket broadcasting
    // For now, just log the progress
    logger_.debug("Job " + job_id + " progress: " + std::to_string(job.progress.load()) + " - " + job.current_step);
}

void RestApiServer::send_to_client(const std::string& client_id, const std::string& message) {
    // TODO: Implement WebSocket client messaging
}

// Utility Functions
std::string RestApiServer::generate_unique_id() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* chars = "0123456789abcdef";
    
    std::string id;
    for (int i = 0; i < 32; ++i) {
        id += chars[dis(gen)];
    }
    return id;
}

std::string RestApiServer::get_file_extension(const std::string& filename) {
    auto pos = filename.find_last_of('.');
    if (pos != std::string::npos) {
        std::string ext = filename.substr(pos + 1);
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        return ext;
    }
    return "";
}

std::string RestApiServer::get_mime_type(const std::string& extension) {
    static std::map<std::string, std::string> mime_types = {
        {"stl", "application/octet-stream"},
        {"obj", "application/octet-stream"},
        {"3mf", "application/vnd.ms-package.3dmanufacturing-3dmodel+xml"},
        {"ply", "application/octet-stream"},
        {"step", "application/step"},
        {"stp", "application/step"}
    };
    
    auto it = mime_types.find(extension);
    return it != mime_types.end() ? it->second : "application/octet-stream";
}

bool RestApiServer::is_supported_format(const std::string& extension) {
    static std::set<std::string> supported = {"stl", "obj", "3mf", "ply", "step", "stp"};
    return supported.count(extension) > 0;
}

std::string RestApiServer::save_uploaded_file(const std::string& filename, const std::string& content) {
    std::string safe_filename = generate_unique_id() + "_" + filename;
    std::filesystem::path filepath = std::filesystem::path(config_.upload_directory) / safe_filename;
    
    std::ofstream file(filepath, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot create file: " + filepath.string());
    }
    
    file.write(content.data(), content.size());
    file.close();
    
    return filepath.string();
}

ApiResponse RestApiServer::create_error_response(int status_code, const std::string& message) {
    ApiResponse response;
    response.success = false;
    response.message = message;
    response.status_code = status_code;
    return response;
}

ApiResponse RestApiServer::create_success_response(const std::string& message, 
                                                 const std::map<std::string, std::string>& data) {
    ApiResponse response;
    response.success = true;
    response.message = message;
    response.status_code = 200;
    response.data = data;
    return response;
}

// JSON Conversion
std::string RestApiServer::to_json(const ApiResponse& response) {
    std::stringstream ss;
    ss << "{";
    ss << "\"success\":" << (response.success ? "true" : "false") << ",";
    ss << "\"message\":\"" << json_utils::escape_json_string(response.message) << "\"";
    
    if (!response.data.empty()) {
        ss << ",\"data\":" << json_utils::to_json_object(response.data);
    }
    
    ss << "}";
    return ss.str();
}

std::string RestApiServer::to_json(const SlicingJob& job) {
    std::stringstream ss;
    ss << "{";
    ss << "\"job_id\":\"" << job.job_id << "\",";
    ss << "\"status\":\"" << job.status << "\",";
    ss << "\"progress\":" << job.progress.load() << ",";
    ss << "\"current_step\":\"" << json_utils::escape_json_string(job.current_step) << "\"";
    
    if (job.status == "completed") {
        ss << ",\"results\":{";
        ss << "\"total_layers\":" << job.results.total_layers << ",";
        ss << "\"print_time_estimate\":" << job.results.print_time_estimate << ",";
        ss << "\"filament_length\":" << job.results.filament_length << ",";
        ss << "\"gcode_lines\":" << job.results.gcode_lines;
        ss << "}";
    } else if (job.status == "error") {
        ss << ",\"error_message\":\"" << json_utils::escape_json_string(job.error_message) << "\"";
    }
    
    ss << "}";
    return ss.str();
}

std::string RestApiServer::to_json(const UploadedFile& file) {
    std::stringstream ss;
    ss << "{";
    ss << "\"upload_id\":\"" << file.upload_id << "\",";
    ss << "\"filename\":\"" << json_utils::escape_json_string(file.filename) << "\",";
    ss << "\"content_type\":\"" << file.content_type << "\",";
    ss << "\"file_size\":" << file.file_size;
    ss << "}";
    return ss.str();
}

std::map<std::string, std::string> RestApiServer::parse_json_params(const std::string& json) {
    return json_utils::parse_simple_json(json);
}

config::PrintConfig RestApiServer::parse_print_config(const std::string& json) {
    // TODO: Implement proper PrintConfig parsing from JSON
    config::PrintConfig config;
    return config;
}

void RestApiServer::add_cors_headers(std::map<std::string, std::string>& headers) {
    headers["Access-Control-Allow-Origin"] = "*";  // TODO: Use configured origins
    headers["Access-Control-Allow-Methods"] = "GET, POST, PUT, DELETE, OPTIONS";
    headers["Access-Control-Allow-Headers"] = "Content-Type, Authorization";
    headers["Access-Control-Max-Age"] = "86400";
}

bool RestApiServer::is_origin_allowed(const std::string& origin) {
    return std::find(config_.allowed_origins.begin(), config_.allowed_origins.end(), origin) 
           != config_.allowed_origins.end();
}

// API Server Manager
ApiServerManager& ApiServerManager::instance() {
    static ApiServerManager instance;
    return instance;
}

bool ApiServerManager::start_server(const RestApiServer::ServerConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (server_) {
        return false; // Already running
    }
    
    server_ = std::make_unique<RestApiServer>(config);
    return server_->start();
}

void ApiServerManager::stop_server() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (server_) {
        server_->stop();
        server_.reset();
    }
}

bool ApiServerManager::is_server_running() {
    std::lock_guard<std::mutex> lock(mutex_);
    return server_ && server_->is_running();
}

} // namespace api
} // namespace turbo_snail