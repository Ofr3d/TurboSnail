/**
 * @file websocket_server_simple.cpp
 * @brief Simplified WebSocket server implementation without logging dependencies
 */

#include <iostream>
#include <memory>
#include <string>
#include <functional>
#include <unordered_map>
#include <queue>
#include <mutex>
#include <thread>
#include <atomic>
#include <chrono>

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/strand.hpp>
#include <boost/json.hpp>
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>

namespace turbo_snail {

enum class MessageType {
    FILE_PROGRESS,
    SLICING_PROGRESS,
    MODEL_UPDATE,
    SETTINGS_VALIDATE,
    PRINTER_STATUS,
    PARAMETER_UPDATE,
    ERROR_NOTIFICATION,
    SUCCESS_NOTIFICATION,
    PING,
    PONG
};

struct WebSocketMessage {
    MessageType type;
    boost::json::object data;
    std::chrono::system_clock::time_point timestamp;
    std::string id;
    
    WebSocketMessage(MessageType msg_type, boost::json::object msg_data = {}, 
                     const std::string& msg_id = "")
        : type(msg_type), data(std::move(msg_data)), 
          timestamp(std::chrono::system_clock::now()), id(msg_id) {}
    
    boost::json::object to_json() const {
        boost::json::object json_msg;
        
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
    
    static std::optional<WebSocketMessage> from_json(const std::string& json_str) {
        try {
            boost::json::value parsed = boost::json::parse(json_str);
            if (!parsed.is_object()) {
                return std::nullopt;
            }
            
            auto obj = parsed.as_object();
            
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
            
            boost::json::object msg_data;
            if (obj.contains("data") && obj["data"].is_object()) {
                msg_data = obj["data"].as_object();
            }
            
            std::string msg_id;
            if (obj.contains("id") && obj["id"].is_string()) {
                msg_id = obj["id"].as_string().c_str();
            }
            
            return WebSocketMessage(msg_type, std::move(msg_data), msg_id);
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to parse WebSocket message: " << e.what() << std::endl;
            return std::nullopt;
        }
    }
};

class WebSocketSession : public std::enable_shared_from_this<WebSocketSession> {
private:
    boost::beast::websocket::stream<boost::beast::tcp_stream> ws_;
    boost::beast::flat_buffer buffer_;
    std::queue<std::string> write_queue_;
    std::mutex write_mutex_;
    std::string session_id_;
    std::atomic<bool> is_connected_{true};
    
    std::function<void(const WebSocketMessage&, std::shared_ptr<WebSocketSession>)> message_handler_;
    std::function<void(const std::string&)> disconnect_handler_;
    
public:
    explicit WebSocketSession(boost::asio::ip::tcp::socket&& socket) 
        : ws_(std::move(socket)) {
        boost::uuids::uuid uuid = boost::uuids::random_generator()();
        session_id_ = boost::uuids::to_string(uuid);
        std::cout << "WebSocket session created: " << session_id_ << std::endl;
    }
    
    void run() {
        ws_.set_option(boost::beast::websocket::stream_base::timeout::suggested(
            boost::beast::role_type::server));
        
        ws_.set_option(boost::beast::websocket::stream_base::decorator(
            [](boost::beast::websocket::response_type& res) {
                res.set(boost::beast::http::field::server, "TurboSnail-WebSocket/1.0");
            }));
        
        ws_.async_accept(
            boost::beast::bind_front_handler(&WebSocketSession::on_accept, shared_from_this()));
    }
    
    void send_message(const WebSocketMessage& message) {
        try {
            boost::json::object json_obj = message.to_json();
            std::string json_str = boost::json::serialize(json_obj);
            send_json(json_str);
        } catch (const std::exception& e) {
            std::cerr << "Failed to serialize message: " << e.what() << std::endl;
        }
    }
    
    void send_json(const std::string& json_str) {
        std::lock_guard<std::mutex> lock(write_mutex_);
        
        bool was_empty = write_queue_.empty();
        write_queue_.push(json_str);
        
        if (was_empty && is_connected_.load()) {
            do_write();
        }
    }
    
    void close() {
        is_connected_.store(false);
        boost::beast::error_code ec;
        ws_.close(boost::beast::websocket::close_code::normal, ec);
        if (ec) {
            std::cerr << "Error closing WebSocket: " << ec.message() << std::endl;
        }
    }
    
    const std::string& get_session_id() const { return session_id_; }
    bool is_connected() const { return is_connected_.load(); }
    
    void set_message_handler(std::function<void(const WebSocketMessage&, std::shared_ptr<WebSocketSession>)> handler) {
        message_handler_ = std::move(handler);
    }
    
    void set_disconnect_handler(std::function<void(const std::string&)> handler) {
        disconnect_handler_ = std::move(handler);
    }

private:
    void on_accept(boost::beast::error_code ec) {
        if (ec) {
            std::cerr << "WebSocket accept failed: " << ec.message() << std::endl;
            return;
        }
        
        std::cout << "WebSocket session accepted: " << session_id_ << std::endl;
        do_read();
    }
    
    void do_read() {
        ws_.async_read(buffer_,
            boost::beast::bind_front_handler(&WebSocketSession::on_read, shared_from_this()));
    }
    
    void on_read(boost::beast::error_code ec, std::size_t bytes_transferred) {
        if (ec) {
            if (ec != boost::beast::websocket::error::closed) {
                std::cerr << "WebSocket read error: " << ec.message() << std::endl;
            }
            is_connected_.store(false);
            if (disconnect_handler_) {
                disconnect_handler_(session_id_);
            }
            return;
        }
        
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
    
    void do_write() {
        if (write_queue_.empty() || !is_connected_.load()) {
            return;
        }
        
        std::string message = write_queue_.front();
        
        ws_.async_write(boost::asio::buffer(message),
            boost::beast::bind_front_handler(&WebSocketSession::on_write, shared_from_this()));
    }
    
    void on_write(boost::beast::error_code ec, std::size_t bytes_transferred) {
        std::lock_guard<std::mutex> lock(write_mutex_);
        
        if (ec) {
            std::cerr << "WebSocket write error: " << ec.message() << std::endl;
            is_connected_.store(false);
            return;
        }
        
        write_queue_.pop();
        
        if (!write_queue_.empty() && is_connected_.load()) {
            do_write();
        }
    }
};

class WebSocketServer {
private:
    boost::asio::io_context ioc_;
    boost::asio::ip::tcp::acceptor acceptor_;
    std::unordered_map<std::string, std::shared_ptr<WebSocketSession>> sessions_;
    std::mutex sessions_mutex_;
    std::thread server_thread_;
    std::atomic<bool> running_{false};
    
    std::atomic<uint64_t> messages_sent_{0};
    std::atomic<uint64_t> messages_received_{0};
    std::chrono::steady_clock::time_point start_time_;
    
    std::function<void(const WebSocketMessage&, std::shared_ptr<WebSocketSession>)> message_handler_;
    
public:
    explicit WebSocketServer(uint16_t port = 8080)
        : acceptor_(ioc_, {boost::asio::ip::tcp::v4(), port}),
          start_time_(std::chrono::steady_clock::now()) {
        std::cout << "WebSocket server initialized on port " << port << std::endl;
    }
    
    ~WebSocketServer() {
        stop();
    }
    
    bool start() {
        if (running_.load()) {
            return true;
        }
        
        try {
            running_.store(true);
            do_accept();
            
            server_thread_ = std::thread([this]() {
                std::cout << "WebSocket server started" << std::endl;
                ioc_.run();
                std::cout << "WebSocket server stopped" << std::endl;
            });
            
            return true;
        } catch (const std::exception& e) {
            std::cerr << "Failed to start WebSocket server: " << e.what() << std::endl;
            running_.store(false);
            return false;
        }
    }
    
    void stop() {
        if (!running_.load()) {
            return;
        }
        
        running_.store(false);
        
        {
            std::lock_guard<std::mutex> lock(sessions_mutex_);
            for (auto& [id, session] : sessions_) {
                session->close();
            }
            sessions_.clear();
        }
        
        ioc_.stop();
        
        if (server_thread_.joinable()) {
            server_thread_.join();
        }
        
        std::cout << "WebSocket server stopped" << std::endl;
    }
    
    bool is_running() const { return running_.load(); }
    
    void broadcast_message(const WebSocketMessage& message) {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        
        for (auto& [id, session] : sessions_) {
            if (session->is_connected()) {
                session->send_message(message);
            }
        }
        
        messages_sent_.fetch_add(sessions_.size());
    }
    
    void send_to_session(const std::string& session_id, const WebSocketMessage& message) {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        
        auto it = sessions_.find(session_id);
        if (it != sessions_.end() && it->second->is_connected()) {
            it->second->send_message(message);
            messages_sent_.fetch_add(1);
        }
    }
    
    struct PerformanceStats {
        uint64_t messages_sent;
        uint64_t messages_received;
        size_t active_sessions;
        std::chrono::milliseconds uptime;
        double messages_per_second;
    };
    
    PerformanceStats get_performance_stats() const {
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
    
    void set_message_handler(std::function<void(const WebSocketMessage&, std::shared_ptr<WebSocketSession>)> handler) {
        message_handler_ = std::move(handler);
    }
    
private:
    void do_accept() {
        acceptor_.async_accept(
            boost::asio::make_strand(ioc_),
            boost::beast::bind_front_handler(&WebSocketServer::on_accept, this));
    }
    
    void on_accept(boost::beast::error_code ec, boost::asio::ip::tcp::socket socket) {
        if (ec) {
            std::cerr << "WebSocket accept error: " << ec.message() << std::endl;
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
    
    void on_session_disconnect(const std::string& session_id) {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        sessions_.erase(session_id);
        std::cout << "WebSocket session disconnected: " << session_id << std::endl;
    }
    
    void handle_incoming_message(const WebSocketMessage& message, std::shared_ptr<WebSocketSession> session) {
        messages_received_.fetch_add(1);
        
        if (message.type == MessageType::PING) {
            WebSocketMessage pong_msg(MessageType::PONG);
            session->send_message(pong_msg);
            return;
        }
        
        if (message_handler_) {
            message_handler_(message, session);
        }
    }
};

} // namespace turbo_snail