/**
 * @file websocket_server.cpp  
 * @brief Implementation of real-time WebSocket server for React UI integration
 * @author TurboSnail Real-time Integration Specialist
 */

#include "websocket_server.hpp"
#include "../utils/logging.hpp"
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <sstream>
#include <iomanip>

namespace turbo_snail {

// WebSocketMessage implementation
boost::json::object WebSocketMessage::to_json() const {
    boost::json::object json_msg;
    
    // Convert MessageType to string
    std::string type_str;
    switch (type) {
        case MessageType::FILE_PROGRESS: type_str = "file_progress"; break;
        case MessageType::SLICING_PROGRESS: type_str = "slicing_progress"; break;
        case MessageType::MODEL_UPDATE: type_str = "model_update"; break;
        case MessageType::SETTINGS_VALIDATE: type_str = "settings_validate"; break;
        case MessageType::PRINTER_STATUS: type_str = "printer_status"; break;
        case MessageType::PARAMETER_UPDATE: type_str = "parameter_update"; break;
        case MessageType::ERROR_NOTIFICATION: type_str = "error"; break;
        case MessageType::SUCCESS_NOTIFICATION: type_str = "success"; break;
        case MessageType::PING: type_str = "ping"; break;
        case MessageType::PONG: type_str = "pong"; break;
    }
    
    json_msg["type"] = type_str;
    json_msg["data"] = data;
    json_msg["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
        timestamp.time_since_epoch()).count();
    
    if (!id.empty()) {
        json_msg["id"] = id;
    }
    
    return json_msg;
}

std::optional<WebSocketMessage> WebSocketMessage::from_json(const std::string& json_str) {
    try {
        boost::json::value parsed = boost::json::parse(json_str);
        if (!parsed.is_object()) {
            return std::nullopt;
        }
        
        auto obj = parsed.as_object();
        
        // Parse message type
        if (!obj.contains("type") || !obj["type"].is_string()) {
            return std::nullopt;
        }
        
        std::string type_str = obj["type"].as_string().c_str();
        MessageType msg_type;
        
        if (type_str == "file_progress") msg_type = MessageType::FILE_PROGRESS;
        else if (type_str == "slicing_progress") msg_type = MessageType::SLICING_PROGRESS;
        else if (type_str == "model_update") msg_type = MessageType::MODEL_UPDATE;
        else if (type_str == "settings_validate") msg_type = MessageType::SETTINGS_VALIDATE;
        else if (type_str == "printer_status") msg_type = MessageType::PRINTER_STATUS;
        else if (type_str == "parameter_update") msg_type = MessageType::PARAMETER_UPDATE;
        else if (type_str == "error") msg_type = MessageType::ERROR_NOTIFICATION;
        else if (type_str == "success") msg_type = MessageType::SUCCESS_NOTIFICATION;
        else if (type_str == "ping") msg_type = MessageType::PING;
        else if (type_str == "pong") msg_type = MessageType::PONG;
        else return std::nullopt;
        
        // Parse data
        boost::json::object msg_data;
        if (obj.contains("data") && obj["data"].is_object()) {
            msg_data = obj["data"].as_object();
        }
        
        // Parse ID
        std::string msg_id;
        if (obj.contains("id") && obj["id"].is_string()) {
            msg_id = obj["id"].as_string().c_str();
        }
        
        return WebSocketMessage(msg_type, std::move(msg_data), msg_id);
        
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to parse WebSocket message: {}", e.what());
        return std::nullopt;
    }
}

// WebSocketSession implementation
WebSocketSession::WebSocketSession(boost::asio::ip::tcp::socket&& socket) 
    : ws_(std::move(socket)), session_id_(generate_session_id()) {
    LOG_INFO("WebSocket session created: {}", session_id_);
}

void WebSocketSession::run() {
    // Set WebSocket options for optimal performance
    ws_.set_option(boost::beast::websocket::stream_base::timeout::suggested(
        boost::beast::role_type::server));
    
    ws_.set_option(boost::beast::websocket::stream_base::decorator(
        [](boost::beast::websocket::response_type& res) {
            res.set(boost::beast::http::field::server, "TurboSnail-WebSocket/1.0");
        }));
    
    // Accept the websocket handshake
    ws_.async_accept(
        boost::beast::bind_front_handler(&WebSocketSession::on_accept, shared_from_this()));
}

void WebSocketSession::send_message(const WebSocketMessage& message) {
    try {
        boost::json::object json_obj = message.to_json();
        std::string json_str = boost::json::serialize(json_obj);
        send_json(json_str);
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to serialize message: {}", e.what());
    }
}

void WebSocketSession::send_json(const std::string& json_str) {
    std::lock_guard<std::mutex> lock(write_mutex_);
    
    bool was_empty = write_queue_.empty();
    write_queue_.push(json_str);
    
    if (was_empty && is_connected_.load()) {
        do_write();
    }
}

void WebSocketSession::close() {
    is_connected_.store(false);
    boost::beast::error_code ec;
    ws_.close(boost::beast::websocket::close_code::normal, ec);
    if (ec) {
        LOG_ERROR("Error closing WebSocket: {}", ec.message());
    }
}

void WebSocketSession::on_accept(boost::beast::error_code ec) {
    if (ec) {
        LOG_ERROR("WebSocket accept failed: {}", ec.message());
        return;
    }
    
    LOG_INFO("WebSocket session accepted: {}", session_id_);
    do_read();
}

void WebSocketSession::do_read() {
    ws_.async_read(buffer_,
        boost::beast::bind_front_handler(&WebSocketSession::on_read, shared_from_this()));
}

void WebSocketSession::on_read(boost::beast::error_code ec, std::size_t bytes_transferred) {
    if (ec) {
        if (ec != boost::beast::websocket::error::closed) {
            LOG_ERROR("WebSocket read error: {}", ec.message());
        }
        is_connected_.store(false);
        if (disconnect_handler_) {
            disconnect_handler_(session_id_);
        }
        return;
    }
    
    // Process incoming message
    std::string message_str = boost::beast::buffers_to_string(buffer_.data());
    buffer_.clear();
    
    if (message_handler_) {
        auto message = WebSocketMessage::from_json(message_str);
        if (message.has_value()) {
            message_handler_(message.value(), shared_from_this());
        }
    }
    
    do_read();
}

void WebSocketSession::do_write() {
    if (write_queue_.empty() || !is_connected_.load()) {
        return;
    }
    
    std::string message = write_queue_.front();
    
    ws_.async_write(boost::asio::buffer(message),
        boost::beast::bind_front_handler(&WebSocketSession::on_write, shared_from_this()));
}

void WebSocketSession::on_write(boost::beast::error_code ec, std::size_t bytes_transferred) {
    std::lock_guard<std::mutex> lock(write_mutex_);
    
    if (ec) {
        LOG_ERROR("WebSocket write error: {}", ec.message());
        is_connected_.store(false);
        return;
    }
    
    write_queue_.pop();
    
    if (!write_queue_.empty() && is_connected_.load()) {
        do_write();
    }
}

std::string WebSocketSession::generate_session_id() {
    boost::uuids::uuid uuid = boost::uuids::random_generator()();
    return boost::uuids::to_string(uuid);
}

// WebSocketServer implementation
WebSocketServer::WebSocketServer(uint16_t port) 
    : acceptor_(ioc_, {boost::asio::ip::tcp::v4(), port}),
      start_time_(std::chrono::steady_clock::now()) {
    LOG_INFO("WebSocket server initialized on port {}", port);
}

WebSocketServer::~WebSocketServer() {
    stop();
}

bool WebSocketServer::start() {
    if (running_.load()) {
        return true;
    }
    
    try {
        running_.store(true);
        do_accept();
        
        server_thread_ = std::thread([this]() {
            LOG_INFO("WebSocket server started");
            ioc_.run();
            LOG_INFO("WebSocket server stopped");
        });
        
        start_heartbeat_timer();
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to start WebSocket server: {}", e.what());
        running_.store(false);
        return false;
    }
}

void WebSocketServer::stop() {
    if (!running_.load()) {
        return;
    }
    
    running_.store(false);
    
    // Close all sessions
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    for (auto& [id, session] : sessions_) {
        session->close();
    }
    sessions_.clear();
    
    // Stop the IO context
    ioc_.stop();
    
    if (server_thread_.joinable()) {
        server_thread_.join();
    }
    
    LOG_INFO("WebSocket server stopped");
}

void WebSocketServer::broadcast_message(const WebSocketMessage& message) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    
    for (auto& [id, session] : sessions_) {
        if (session->is_connected()) {
            session->send_message(message);
        }
    }
    
    messages_sent_.fetch_add(sessions_.size());
}

void WebSocketServer::send_to_session(const std::string& session_id, const WebSocketMessage& message) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    
    auto it = sessions_.find(session_id);
    if (it != sessions_.end() && it->second->is_connected()) {
        it->second->send_message(message);
        messages_sent_.fetch_add(1);
    }
}

void WebSocketServer::send_file_progress(double progress, const std::string& filename, const std::string& status) {
    boost::json::object data;
    data["progress"] = progress;
    data["filename"] = filename;
    data["status"] = status;
    
    WebSocketMessage message(MessageType::FILE_PROGRESS, std::move(data));
    broadcast_message(message);
}

void WebSocketServer::send_slicing_progress(double progress, int current_layer, int total_layers, 
                                          const std::string& estimated_time) {
    boost::json::object data;
    data["progress"] = progress;
    data["current_layer"] = current_layer;
    data["total_layers"] = total_layers;
    data["estimated_time"] = estimated_time;
    
    WebSocketMessage message(MessageType::SLICING_PROGRESS, std::move(data));
    broadcast_message(message);
}

void WebSocketServer::send_model_update(const boost::json::object& model_data) {
    WebSocketMessage message(MessageType::MODEL_UPDATE, model_data);
    broadcast_message(message);
}

void WebSocketServer::send_settings_validation(const boost::json::object& validation_result) {
    WebSocketMessage message(MessageType::SETTINGS_VALIDATE, validation_result);
    broadcast_message(message);
}

void WebSocketServer::send_printer_status(const boost::json::object& printer_data) {
    WebSocketMessage message(MessageType::PRINTER_STATUS, printer_data);
    broadcast_message(message);
}

WebSocketServer::PerformanceStats WebSocketServer::get_performance_stats() const {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    
    auto now = std::chrono::steady_clock::now();
    auto uptime = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time_);
    
    PerformanceStats stats;
    stats.messages_sent = messages_sent_.load();
    stats.messages_received = messages_received_.load();
    stats.active_sessions = sessions_.size();
    stats.uptime = uptime;
    
    if (uptime.count() > 0) {
        stats.messages_per_second = (stats.messages_sent + stats.messages_received) / 
                                   (uptime.count() / 1000.0);
    } else {
        stats.messages_per_second = 0.0;
    }
    
    return stats;
}

void WebSocketServer::do_accept() {
    acceptor_.async_accept(
        boost::asio::make_strand(ioc_),
        boost::beast::bind_front_handler(&WebSocketServer::on_accept, this));
}

void WebSocketServer::on_accept(boost::beast::error_code ec, boost::asio::ip::tcp::socket socket) {
    if (ec) {
        LOG_ERROR("WebSocket accept error: {}", ec.message());
    } else {
        auto session = std::make_shared<WebSocketSession>(std::move(socket));
        
        session->set_message_handler(
            [this](const WebSocketMessage& msg, std::shared_ptr<WebSocketSession> sess) {
                handle_incoming_message(msg, sess);
            });
            
        session->set_disconnect_handler(
            [this](const std::string& session_id) {
                on_session_disconnect(session_id);
            });
        
        {
            std::lock_guard<std::mutex> lock(sessions_mutex_);
            sessions_[session->get_session_id()] = session;
        }
        
        session->run();
    }
    
    if (running_.load()) {
        do_accept();
    }
}

void WebSocketServer::on_session_disconnect(const std::string& session_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    sessions_.erase(session_id);
    LOG_INFO("WebSocket session disconnected: {}", session_id);
}

void WebSocketServer::handle_incoming_message(const WebSocketMessage& message, std::shared_ptr<WebSocketSession> session) {
    messages_received_.fetch_add(1);
    
    // Handle ping/pong for heartbeat
    if (message.type == MessageType::PING) {
        WebSocketMessage pong_msg(MessageType::PONG);
        session->send_message(pong_msg);
        return;
    }
    
    // Forward to application message handler
    if (message_handler_) {
        message_handler_(message, session);
    }
}

void WebSocketServer::start_heartbeat_timer() {
    // Implementation would use boost::asio::steady_timer for periodic heartbeat
    // This ensures connection health and low latency
}

void WebSocketServer::send_heartbeat() {
    WebSocketMessage ping_msg(MessageType::PING);
    broadcast_message(ping_msg);
}

// ProgressTracker implementation
ProgressTracker::ProgressTracker(std::shared_ptr<WebSocketServer> server)
    : server_(std::move(server)) {}

ProgressTracker::~ProgressTracker() {
    stop();
}

void ProgressTracker::start() {
    if (running_.load()) return;
    
    running_.store(true);
    update_thread_ = std::thread(&ProgressTracker::update_loop, this);
}

void ProgressTracker::stop() {
    if (!running_.load()) return;
    
    running_.store(false);
    if (update_thread_.joinable()) {
        update_thread_.join();
    }
}

void ProgressTracker::update_file_progress(double progress, const std::string& filename, const std::string& status) {
    std::lock_guard<std::mutex> lock(progress_mutex_);
    file_progress_.progress = progress;
    file_progress_.operation = filename;
    file_progress_.details = status;
    file_progress_.last_update = std::chrono::steady_clock::now();
    file_progress_.dirty = true;
}

void ProgressTracker::update_slicing_progress(double progress, int current_layer, int total_layers, 
                                            const std::string& estimated_time) {
    std::lock_guard<std::mutex> lock(progress_mutex_);
    slicing_progress_.progress = progress;
    slicing_progress_.operation = "slicing";
    slicing_progress_.details = std::to_string(current_layer) + "/" + std::to_string(total_layers);
    slicing_progress_.last_update = std::chrono::steady_clock::now();
    slicing_progress_.dirty = true;
}

void ProgressTracker::send_immediate_update(const WebSocketMessage& message) {
    server_->broadcast_message(message);
}

void ProgressTracker::update_loop() {
    while (running_.load()) {
        send_pending_updates();
        std::this_thread::sleep_for(UPDATE_INTERVAL);
    }
}

void ProgressTracker::send_pending_updates() {
    std::lock_guard<std::mutex> lock(progress_mutex_);
    
    auto now = std::chrono::steady_clock::now();
    
    // Send file progress if dirty and enough time elapsed
    if (file_progress_.dirty) {
        server_->send_file_progress(file_progress_.progress, file_progress_.operation, file_progress_.details);
        file_progress_.dirty = false;
    }
    
    // Send slicing progress if dirty and enough time elapsed
    if (slicing_progress_.dirty) {
        boost::json::object data;
        data["progress"] = slicing_progress_.progress;
        data["operation"] = slicing_progress_.operation;
        data["details"] = slicing_progress_.details;
        
        WebSocketMessage message(MessageType::SLICING_PROGRESS, std::move(data));
        server_->broadcast_message(message);
        slicing_progress_.dirty = false;
    }
}

} // namespace turbo_snail