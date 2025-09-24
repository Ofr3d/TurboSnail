/**
 * @file websocket_server.cpp
 * @brief WebSocket server implementation
 * @author TurboSnail Development Team
 */

#include "websocket_server.hpp"
#include <chrono>
#include <random>
#include <sstream>

namespace turbo_snail {

WebSocketSession::WebSocketSession(boost::asio::ip::tcp::socket socket,
                                 std::function<void(const std::string&, std::shared_ptr<WebSocketSession>)> message_handler,
                                 std::function<void(std::shared_ptr<WebSocketSession>)> close_handler)
    : ws_(std::move(socket))
    , strand_(ws_.get_executor())
    , message_handler_(std::move(message_handler))
    , close_handler_(std::move(close_handler))
{
    // Generate unique session ID
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex = "0123456789abcdef";

    for (int i = 0; i < 16; ++i) {
        session_id_ += hex[dis(gen)];
    }
}

void WebSocketSession::start() {
    ws_.async_accept(
        boost::beast::bind_front_handler(
            &WebSocketSession::on_read,
            shared_from_this()
        )
    );
}

void WebSocketSession::send(const std::string& message) {
    auto self = shared_from_this();
    boost::asio::post(
        strand_,
        [this, self, message]() {
            do_write(message);
        }
    );
}

void WebSocketSession::close() {
    auto self = shared_from_this();
    boost::asio::post(
        strand_,
        [this, self]() {
            ws_.async_close(
                boost::beast::websocket::close_reason::normal,
                boost::beast::bind_front_handler(
                    &WebSocketSession::on_close,
                    shared_from_this()
                )
            );
        }
    );
}

void WebSocketSession::do_read() {
    ws_.async_read(
        buffer_,
        boost::beast::bind_front_handler(
            &WebSocketSession::on_read,
            shared_from_this()
        )
    );
}

void WebSocketSession::do_write(std::string message) {
    auto self = shared_from_this();
    ws_.async_write(
        boost::asio::buffer(message),
        boost::beast::bind_front_handler(
            &WebSocketSession::on_write,
            shared_from_this()
        )
    );
}

void WebSocketSession::on_read(boost::beast::error_code ec, std::size_t bytes_transferred) {
    if (ec) {
        if (close_handler_) {
            close_handler_(shared_from_this());
        }
        return;
    }

    // Handle the message
    if (message_handler_) {
        message_handler_(boost::beast::buffers_to_string(buffer_.data()), shared_from_this());
    }

    buffer_.consume(buffer_.size());
    do_read();
}

void WebSocketSession::on_write(boost::beast::error_code ec, std::size_t bytes_transferred) {
    if (ec) {
        if (close_handler_) {
            close_handler_(shared_from_this());
        }
        return;
    }
}

void WebSocketSession::on_close(boost::beast::error_code ec) {
    if (close_handler_) {
        close_handler_(shared_from_this());
    }
}

WebSocketServer::WebSocketServer(unsigned short port)
    : io_context_()
    , acceptor_(io_context_, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port))
    , running_(false)
{
    stats_.total_connections = 0;
    stats_.active_connections = 0;
    stats_.messages_sent = 0;
    stats_.messages_received = 0;
    stats_.average_message_size = 0.0;
    stats_.start_time = std::chrono::system_clock::now();
}

WebSocketServer::~WebSocketServer() {
    stop();
}

bool WebSocketServer::start() {
    if (running_) {
        return false;
    }

    running_ = true;
    do_accept();

    io_thread_ = std::thread([this]() {
        io_context_.run();
    });

    return true;
}

void WebSocketServer::stop() {
    if (!running_) {
        return;
    }

    running_ = false;
    acceptor_.close();
    io_context_.stop();

    if (io_thread_.joinable()) {
        io_thread_.join();
    }

    // Close all sessions
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    for (auto& session : sessions_) {
        session->close();
    }
    sessions_.clear();
}

void WebSocketServer::do_accept() {
    acceptor_.async_accept(
        [this](boost::beast::error_code ec, boost::asio::ip::tcp::socket socket) {
            if (!running_) {
                return;
            }

            if (!ec) {
                auto session = std::make_shared<WebSocketSession>(
                    std::move(socket),
                    [this](const std::string& message, std::shared_ptr<WebSocketSession> session) {
                        handle_message(message, session);
                    },
                    [this](std::shared_ptr<WebSocketSession> session) {
                        remove_session(session);
                    }
                );

                {
                    std::lock_guard<std::mutex> lock(sessions_mutex_);
                    sessions_.push_back(session);
                    stats_.total_connections++;
                    stats_.active_connections++;
                }

                session->start();
            }

            do_accept();
        }
    );
}

void WebSocketServer::remove_session(std::shared_ptr<WebSocketSession> session) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    auto it = std::find(sessions_.begin(), sessions_.end(), session);
    if (it != sessions_.end()) {
        sessions_.erase(it);
        stats_.active_connections--;
    }
}

void WebSocketServer::handle_message(const std::string& message, std::shared_ptr<WebSocketSession> session) {
    stats_.messages_received++;
    update_stats(message.size());

    try {
        // Simple message parsing (non-JSON for simplicity)
        std::string type = "message"; // Default type

        // Try to extract type from message if it contains "type":""
        size_t type_pos = message.find("\"type\":");
        if (type_pos != std::string::npos) {
            size_t start = message.find("\"", type_pos + 7);
            if (start != std::string::npos) {
                size_t end = message.find("\"", start + 1);
                if (end != std::string::npos) {
                    type = message.substr(start + 1, end - start - 1);
                }
            }
        }

        WebSocketMessage ws_message;
        ws_message.type = type;
        ws_message.data = message;
        ws_message.session_id = session->get_session_id();
        ws_message.timestamp = std::chrono::system_clock::now();

        // Call registered handler
        auto it = handlers_.find(type);
        if (it != handlers_.end()) {
            it->second(ws_message);
        }
    } catch (const std::exception& e) {
        // Handle malformed messages
        WebSocketMessage error_message;
        error_message.type = "error";
        error_message.data = "{\"error\":\"Invalid message format\"}";
        error_message.session_id = session->get_session_id();
        error_message.timestamp = std::chrono::system_clock::now();

        auto it = handlers_.find("error");
        if (it != handlers_.end()) {
            it->second(error_message);
        }
    }
}

void WebSocketServer::broadcast(const std::string& message) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    for (auto& session : sessions_) {
        session->send(message);
    }
    stats_.messages_sent += sessions_.size();
    update_stats(message.size());
}

void WebSocketServer::send_to_session(const std::string& session_id, const std::string& message) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    for (auto& session : sessions_) {
        if (session->get_session_id() == session_id) {
            session->send(message);
            stats_.messages_sent++;
            update_stats(message.size());
            break;
        }
    }
}

void WebSocketServer::register_handler(const std::string& message_type,
                                      std::function<void(const WebSocketMessage&)> handler) {
    handlers_[message_type] = std::move(handler);
}

WebSocketServerStats WebSocketServer::get_stats() const {
    return stats_;
}

size_t WebSocketServer::get_active_connections() const {
    return stats_.active_connections;
}

void WebSocketServer::update_stats(size_t message_size) {
    // Update average message size (simplified)
    static size_t total_messages = 0;
    static size_t total_size = 0;

    total_messages++;
    total_size += message_size;
    stats_.average_message_size = static_cast<double>(total_size) / total_messages;
}

void ProgressTracker::update_file_progress(double progress, const std::string& filename, const std::string& status) {
    std::lock_guard<std::mutex> lock(mutex_);
    file_progress_[filename] = progress;
    status_messages_[filename] = status;
}

void ProgressTracker::update_slicing_progress(double progress, int current_layer, int total_layers, const std::string& estimated_time) {
    std::lock_guard<std::mutex> lock(mutex_);
    slicing_progress_["current"] = progress;
    status_messages_["slicing"] = "Layer " + std::to_string(current_layer) + "/" + std::to_string(total_layers) +
                                 " - ETA: " + estimated_time;
}

std::string ProgressTracker::get_progress_json() const {
    std::stringstream json;

    json << "{";

    {
        std::lock_guard<std::mutex> lock(mutex_);

        // File progress
        json << "\"file_progress\":{";
        bool first = true;
        for (const auto& [filename, progress] : file_progress_) {
            if (!first) json << ",";
            json << "\"" << filename << "\":" << progress;
            first = false;
        }
        json << "},";

        // Slicing progress
        json << "\"slicing_progress\":{";
        first = true;
        for (const auto& [key, progress] : slicing_progress_) {
            if (!first) json << ",";
            json << "\"" << key << "\":" << progress;
            first = false;
        }
        json << "},";

        // Status messages
        json << "\"status_messages\":{";
        first = true;
        for (const auto& [key, message] : status_messages_) {
            if (!first) json << ",";
            json << "\"" << key << "\":\"" << message << "\"";
            first = false;
        }
        json << "}";
    }

    json << "}";
    return json.str();
}

void ProgressTracker::clear_progress() {
    std::lock_guard<std::mutex> lock(mutex_);
    file_progress_.clear();
    slicing_progress_.clear();
    status_messages_.clear();
}

} // namespace turbo_snail