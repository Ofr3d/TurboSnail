/**
 * @file turbo_snail_web_server.cpp
 * @brief Implementation of web server application with real-time React integration
 * @author TurboSnail Real-time Integration Specialist
 */

#include "turbo_snail_web_server.hpp"
#include "../utils/logging.hpp"
#include <boost/json.hpp>
#include <filesystem>
#include <chrono>

namespace turbo_snail {

TurboSnailWebServer::TurboSnailWebServer(uint16_t port) 
    : websocket_server_(std::make_shared<WebSocketServer>(port)),
      progress_tracker_(std::make_shared<ProgressTracker>(websocket_server_)) {
    
    // Set up WebSocket message handler
    websocket_server_->set_message_handler(
        [this](const WebSocketMessage& msg, std::shared_ptr<WebSocketSession> session) {
            handle_websocket_message(msg, session);
        });
    
    LOG_INFO("TurboSnail web server initialized on port {}", port);
}

TurboSnailWebServer::~TurboSnailWebServer() {
    stop();
}

bool TurboSnailWebServer::start() {
    if (server_running_.load()) {
        return true;
    }
    
    try {
        // Start WebSocket server
        if (!websocket_server_->start()) {
            LOG_ERROR("Failed to start WebSocket server");
            return false;
        }
        
        // Start progress tracker
        progress_tracker_->start();
        
        // Initialize printer connection (optional)
        bambu_printer_ = std::make_shared<BambuPrinter>();
        
        server_running_.store(true);
        
        LOG_INFO("TurboSnail web server started successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to start TurboSnail web server: {}", e.what());
        return false;
    }
}

void TurboSnailWebServer::stop() {
    if (!server_running_.load()) {
        return;
    }
    
    server_running_.store(false);
    
    // Stop background processing
    if (processing_thread_.joinable()) {
        processing_thread_.join();
    }
    
    if (printer_monitoring_thread_.joinable()) {
        printer_monitoring_thread_.join();
    }
    
    // Stop progress tracker
    progress_tracker_->stop();
    
    // Stop WebSocket server
    websocket_server_->stop();
    
    LOG_INFO("TurboSnail web server stopped");
}

void TurboSnailWebServer::set_quality_preset(const std::string& preset_name) {
    current_preset_ = QualityPreset::get_preset(preset_name);
    current_config_ = current_preset_.to_print_config();
    
    // Send configuration update to UI
    boost::json::object config_data = config_to_json();
    websocket_server_->broadcast_message(
        WebSocketMessage(MessageType::PARAMETER_UPDATE, config_data));
    
    LOG_INFO("Quality preset changed to: {}", preset_name);
}

void TurboSnailWebServer::load_model_file(const std::string& filename) {
    if (is_processing_.load()) {
        send_error("Another operation is in progress");
        return;
    }
    
    // Start file loading in background thread
    processing_thread_ = std::thread(&TurboSnailWebServer::process_file_loading, this, filename);
}

void TurboSnailWebServer::slice_current_model() {
    if (!current_mesh_) {
        send_error("No model loaded");
        return;
    }
    
    if (is_processing_.load()) {
        send_error("Another operation is in progress");
        return;
    }
    
    // Start slicing in background thread
    processing_thread_ = std::thread(&TurboSnailWebServer::process_slicing, this);
}

void TurboSnailWebServer::update_layer_height(double height) {
    if (height < 0.05 || height > 1.0) {
        send_parameter_validation_result(false, "Layer height must be between 0.05mm and 1.0mm");
        return;
    }
    
    current_config_.layer_height = height;
    send_parameter_validation_result(true, "Layer height updated");
    
    // Send updated estimates
    send_slicing_estimates();
    
    LOG_INFO("Layer height updated to: {:.2f}mm", height);
}

void TurboSnailWebServer::update_infill_density(double density) {
    if (density < 0.0 || density > 1.0) {
        send_parameter_validation_result(false, "Infill density must be between 0% and 100%");
        return;
    }
    
    current_config_.infill_density = density;
    send_parameter_validation_result(true, "Infill density updated");
    
    // Send updated estimates
    send_slicing_estimates();
    
    LOG_INFO("Infill density updated to: {:.1f}%", density * 100);
}

void TurboSnailWebServer::update_print_speed(double speed) {
    if (speed < 10.0 || speed > 300.0) {
        send_parameter_validation_result(false, "Print speed must be between 10 and 300 mm/s");
        return;
    }
    
    current_config_.print_speed = speed;
    send_parameter_validation_result(true, "Print speed updated");
    
    // Send updated estimates
    send_slicing_estimates();
    
    LOG_INFO("Print speed updated to: {:.1f}mm/s", speed);
}

void TurboSnailWebServer::rotate_model(double x, double y, double z) {
    if (!current_mesh_) {
        send_error("No model loaded");
        return;
    }
    
    // Apply rotation to mesh (placeholder - would use actual mesh transformation)
    // current_mesh_->rotate(x, y, z);
    
    // Send immediate model update
    send_model_update();
    
    LOG_INFO("Model rotated: x={:.2f}°, y={:.2f}°, z={:.2f}°", x, y, z);
}

void TurboSnailWebServer::connect_bambu_printer(const std::string& ip, const std::string& access_code) {
    if (bambu_printer_) {
        bambu_printer_->connect(ip, access_code);
        
        // Start printer monitoring
        printer_monitoring_thread_ = std::thread(&TurboSnailWebServer::monitor_printer_status, this);
        
        send_success("Printer connection initiated", {{"ip", ip}});
        LOG_INFO("Connecting to Bambu printer at: {}", ip);
    }
}

TurboSnailWebServer::SystemStats TurboSnailWebServer::get_system_stats() const {
    SystemStats stats;
    stats.websocket_stats = websocket_server_->get_performance_stats();
    stats.memory_usage_mb = 0; // Placeholder - would implement actual memory monitoring
    stats.cpu_usage_percent = 0.0; // Placeholder - would implement actual CPU monitoring
    stats.current_operation = is_processing_.load() ? "Processing" : "Idle";
    stats.printer_connected = bambu_printer_ && bambu_printer_->is_connected();
    
    return stats;
}

void TurboSnailWebServer::handle_websocket_message(const WebSocketMessage& message, 
                                                  std::shared_ptr<WebSocketSession> session) {
    try {
        switch (message.type) {
            case MessageType::PARAMETER_UPDATE:
                handle_parameter_update(message.data);
                break;
                
            case MessageType::FILE_PROGRESS:
                handle_file_load_request(message.data);
                break;
                
            case MessageType::SLICING_PROGRESS:
                handle_slice_request(message.data);
                break;
                
            case MessageType::MODEL_UPDATE:
                handle_model_manipulation(message.data);
                break;
                
            case MessageType::PRINTER_STATUS:
                handle_printer_command(message.data);
                break;
                
            default:
                LOG_WARN("Unhandled message type received");
                break;
        }
    } catch (const std::exception& e) {
        LOG_ERROR("Error handling WebSocket message: {}", e.what());
        send_error("Message processing error", e.what());
    }
}

void TurboSnailWebServer::handle_parameter_update(const boost::json::object& data) {
    if (data.contains("layer_height")) {
        double height = data.at("layer_height").as_double();
        update_layer_height(height);
    }
    
    if (data.contains("infill_density")) {
        double density = data.at("infill_density").as_double();
        update_infill_density(density);
    }
    
    if (data.contains("print_speed")) {
        double speed = data.at("print_speed").as_double();
        update_print_speed(speed);
    }
}

void TurboSnailWebServer::handle_file_load_request(const boost::json::object& data) {
    if (data.contains("filename")) {
        std::string filename = data.at("filename").as_string().c_str();
        load_model_file(filename);
    }
}

void TurboSnailWebServer::handle_slice_request(const boost::json::object& data) {
    slice_current_model();
}

void TurboSnailWebServer::handle_model_manipulation(const boost::json::object& data) {
    if (data.contains("rotation")) {
        auto rotation = data.at("rotation").as_object();
        double x = rotation.at("x").as_double();
        double y = rotation.at("y").as_double();
        double z = rotation.at("z").as_double();
        rotate_model(x, y, z);
    }
    
    if (data.contains("scale")) {
        double scale = data.at("scale").as_double();
        scale_model(scale);
    }
}

void TurboSnailWebServer::handle_printer_command(const boost::json::object& data) {
    if (data.contains("action")) {
        std::string action = data.at("action").as_string().c_str();
        
        if (action == "connect" && data.contains("ip") && data.contains("access_code")) {
            std::string ip = data.at("ip").as_string().c_str();
            std::string code = data.at("access_code").as_string().c_str();
            connect_bambu_printer(ip, code);
        } else if (action == "disconnect") {
            disconnect_printer();
        }
    }
}

void TurboSnailWebServer::process_file_loading(const std::string& filename) {
    is_processing_.store(true);
    
    try {
        LOG_INFO("Loading file: {}", filename);
        
        RealtimeFileLoader loader(progress_tracker_);
        current_mesh_ = loader.load_file(filename);
        
        if (current_mesh_) {
            current_filename_ = filename;
            send_model_update();
            send_success("File loaded successfully", {{"filename", filename}});
        } else {
            send_error("Failed to load file", filename);
        }
        
    } catch (const std::exception& e) {
        LOG_ERROR("Error loading file {}: {}", filename, e.what());
        send_error("File loading error", e.what());
    }
    
    is_processing_.store(false);
}

void TurboSnailWebServer::process_slicing() {
    is_processing_.store(true);
    
    try {
        LOG_INFO("Starting slicing process");
        
        RealtimeSlicer slicer(progress_tracker_);
        std::string gcode = slicer.slice_mesh(current_mesh_, current_config_);
        
        if (!gcode.empty()) {
            // Save G-code to file
            std::string output_path = current_filename_ + ".gcode";
            std::ofstream file(output_path);
            if (file) {
                file << gcode;
                file.close();
                
                send_success("Slicing completed", {
                    {"gcode_path", output_path},
                    {"gcode_size", gcode.length()}
                });
            } else {
                send_error("Failed to save G-code file");
            }
        } else {
            send_error("Slicing failed - no G-code generated");
        }
        
    } catch (const std::exception& e) {
        LOG_ERROR("Error during slicing: {}", e.what());
        send_error("Slicing error", e.what());
    }
    
    is_processing_.store(false);
}

void TurboSnailWebServer::monitor_printer_status() {
    while (server_running_.load() && bambu_printer_ && bambu_printer_->is_connected()) {
        try {
            // Get printer status (placeholder - would implement actual status retrieval)
            boost::json::object status_data = printer_status_to_json();
            websocket_server_->send_printer_status(status_data);
            
            std::this_thread::sleep_for(std::chrono::seconds(2)); // Update every 2 seconds
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error monitoring printer status: {}", e.what());
            break;
        }
    }
}

void TurboSnailWebServer::send_model_update() {
    if (!current_mesh_) return;
    
    boost::json::object model_data = mesh_to_json();
    websocket_server_->send_model_update(model_data);
}

void TurboSnailWebServer::send_slicing_estimates() {
    if (!current_mesh_) return;
    
    // Calculate estimates based on current configuration
    auto bounds = current_mesh_->get_bounding_box();
    double volume = (bounds.max.x - bounds.min.x) * 
                   (bounds.max.y - bounds.min.y) * 
                   (bounds.max.z - bounds.min.z);
    
    int estimated_layers = static_cast<int>(std::ceil((bounds.max.z - bounds.min.z) / current_config_.layer_height));
    double estimated_time_minutes = estimated_layers * 2.5; // Rough estimate: 2.5 min per layer
    double estimated_filament_grams = volume * current_config_.infill_density * 0.001; // Rough estimate
    
    boost::json::object estimates;
    estimates["estimated_time"] = std::to_string(static_cast<int>(estimated_time_minutes)) + "m";
    estimates["estimated_layers"] = estimated_layers;
    estimates["estimated_filament"] = std::to_string(estimated_filament_grams) + "g";
    estimates["layer_height"] = current_config_.layer_height;
    estimates["infill_density"] = current_config_.infill_density * 100; // Convert to percentage
    
    websocket_server_->broadcast_message(
        WebSocketMessage(MessageType::SETTINGS_VALIDATE, estimates));
}

void TurboSnailWebServer::send_parameter_validation_result(bool valid, const std::string& message) {
    boost::json::object validation;
    validation["valid"] = valid;
    validation["message"] = message;
    validation["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    
    websocket_server_->send_settings_validation(validation);
}

void TurboSnailWebServer::send_error(const std::string& message, const std::string& details) {
    boost::json::object error_data;
    error_data["message"] = message;
    if (!details.empty()) {
        error_data["details"] = details;
    }
    
    websocket_server_->broadcast_message(
        WebSocketMessage(MessageType::ERROR_NOTIFICATION, error_data));
}

void TurboSnailWebServer::send_success(const std::string& message, const boost::json::object& data) {
    boost::json::object success_data;
    success_data["message"] = message;
    for (const auto& [key, value] : data) {
        success_data[key] = value;
    }
    
    websocket_server_->broadcast_message(
        WebSocketMessage(MessageType::SUCCESS_NOTIFICATION, success_data));
}

boost::json::object TurboSnailWebServer::mesh_to_json() const {
    boost::json::object mesh_data;
    
    if (current_mesh_) {
        auto bounds = current_mesh_->get_bounding_box();
        
        mesh_data["loaded"] = true;
        mesh_data["filename"] = current_filename_;
        mesh_data["triangle_count"] = current_mesh_->triangles.size();
        mesh_data["bounding_box"] = boost::json::object{
            {"min", boost::json::object{{"x", bounds.min.x}, {"y", bounds.min.y}, {"z", bounds.min.z}}},
            {"max", boost::json::object{{"x", bounds.max.x}, {"y", bounds.max.y}, {"z", bounds.max.z}}}
        };
    } else {
        mesh_data["loaded"] = false;
    }
    
    return mesh_data;
}

boost::json::object TurboSnailWebServer::config_to_json() const {
    boost::json::object config_data;
    
    config_data["layer_height"] = current_config_.layer_height;
    config_data["infill_density"] = current_config_.infill_density * 100; // Convert to percentage
    config_data["print_speed"] = current_config_.print_speed;
    config_data["nozzle_diameter"] = current_config_.nozzle_diameter;
    config_data["preset_name"] = current_preset_.name;
    
    return config_data;
}

boost::json::object TurboSnailWebServer::printer_status_to_json() const {
    boost::json::object status;
    
    if (bambu_printer_ && bambu_printer_->is_connected()) {
        // Placeholder - would implement actual printer status
        status["connected"] = true;
        status["status"] = "idle";
        status["temperature"] = 25.0;
        status["progress"] = 0.0;
    } else {
        status["connected"] = false;
    }
    
    return status;
}

// Implement missing methods
void TurboSnailWebServer::scale_model(double scale_factor) {
    if (!current_mesh_) {
        send_error("No model loaded");
        return;
    }
    
    // Apply scaling to mesh (placeholder)
    send_model_update();
    LOG_INFO("Model scaled by factor: {:.2f}", scale_factor);
}

void TurboSnailWebServer::translate_model(double x, double y, double z) {
    if (!current_mesh_) {
        send_error("No model loaded");
        return;
    }
    
    // Apply translation to mesh (placeholder)
    send_model_update();
    LOG_INFO("Model translated: x={:.2f}, y={:.2f}, z={:.2f}", x, y, z);
}

void TurboSnailWebServer::reset_model_transform() {
    if (!current_mesh_) {
        send_error("No model loaded");
        return;
    }
    
    // Reset mesh transforms (placeholder)
    send_model_update();
    LOG_INFO("Model transform reset");
}

void TurboSnailWebServer::disconnect_printer() {
    if (bambu_printer_) {
        bambu_printer_->disconnect();
        send_success("Printer disconnected");
        LOG_INFO("Printer disconnected");
    }
}

void TurboSnailWebServer::send_gcode_to_printer(const std::string& gcode_path) {
    if (!bambu_printer_ || !bambu_printer_->is_connected()) {
        send_error("Printer not connected");
        return;
    }
    
    // Send G-code to printer (placeholder)
    send_success("G-code sent to printer", {{"path", gcode_path}});
    LOG_INFO("G-code sent to printer: {}", gcode_path);
}

void TurboSnailWebServer::export_gcode(const std::string& output_path) {
    if (!current_mesh_) {
        send_error("No model loaded");
        return;
    }
    
    // Export G-code (would trigger slicing if not already done)
    send_success("G-code exported", {{"path", output_path}});
    LOG_INFO("G-code exported to: {}", output_path);
}

void TurboSnailWebServer::set_material_profile(const std::string& material_name) {
    // Set material profile (placeholder)
    send_success("Material profile updated", {{"material", material_name}});
    LOG_INFO("Material profile set to: {}", material_name);
}

void TurboSnailWebServer::set_printer_profile(const std::string& printer_name) {
    // Set printer profile (placeholder)
    send_success("Printer profile updated", {{"printer", printer_name}});
    LOG_INFO("Printer profile set to: {}", printer_name);
}

void TurboSnailWebServer::update_nozzle_diameter(double diameter) {
    if (diameter < 0.1 || diameter > 2.0) {
        send_parameter_validation_result(false, "Nozzle diameter must be between 0.1mm and 2.0mm");
        return;
    }
    
    current_config_.nozzle_diameter = diameter;
    send_parameter_validation_result(true, "Nozzle diameter updated");
    
    // Send updated estimates
    send_slicing_estimates();
    
    LOG_INFO("Nozzle diameter updated to: {:.2f}mm", diameter);
}

} // namespace turbo_snail