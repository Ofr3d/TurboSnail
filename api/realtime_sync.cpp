#include "realtime_sync.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <nlohmann/json.hpp>
#include <random>
#include <chrono>
#include <fstream>
#include <sstream>

using json = nlohmann::json;

namespace TurboSnail {
namespace API {

// Global instance
std::unique_ptr<RealtimeSyncSystem> g_realtime_sync;

RealtimeSyncSystem::RealtimeSyncSystem()
    : running_(false)
    , port_(8081)
    , message_handler_(nullptr)
    , connection_handler_(nullptr)
    , disconnect_handler_(nullptr)
    , auth_handler_(nullptr) {

    // Initialize statistics
    stats_.total_connections = 0;
    stats_.mobile_connections = 0;
    stats_.desktop_connections = 0;
    stats_.messages_sent = 0;
    stats_.messages_received = 0;
    stats_.errors = 0;
    stats_.avg_response_time = 0.0;
    stats_.start_time = std::chrono::system_clock::now();

    Logging::get().info("RealtimeSyncSystem initialized");
}

RealtimeSyncSystem::~RealtimeSyncSystem() {
    shutdown();
}

bool RealtimeSyncSystem::initialize(int port) {
    port_ = port;
    running_ = true;

    // Start background threads
    server_thread_ = std::thread(&RealtimeSyncSystem::server_loop, this);
    message_processor_thread_ = std::thread(&RealtimeSyncSystem::message_processor_loop, this);
    cleanup_thread_ = std::thread(&RealtimeSyncSystem::cleanup_loop, this);

    Logging::get().info("RealtimeSyncSystem started on port {}", port_);
    return true;
}

void RealtimeSyncSystem::shutdown() {
    if (running_) {
        running_ = false;
        queue_condition_.notify_all();

        if (server_thread_.joinable()) {
            server_thread_.join();
        }
        if (message_processor_thread_.joinable()) {
            message_processor_thread_.join();
        }
        if (cleanup_thread_.joinable()) {
            cleanup_thread_.join();
        }

        Logging::get().info("RealtimeSyncSystem shutdown complete");
    }
}

std::string RealtimeSyncSystem::add_client(const WebSocketClient& client) {
    std::string client_id = generate_client_id();

    std::lock_guard<std::mutex> lock(clients_mutex_);
    WebSocketClient new_client = client;
    new_client.id = client_id;
    new_client.connected_at = std::chrono::system_clock::now();
    new_client.last_activity = new_client.connected_at;
    clients_[client_id] = new_client;

    // Update statistics
    {
        std::lock_guard<std::mutex> stats_lock(stats_mutex_);
        stats_.total_connections++;
        if (new_client.client_type == "mobile") {
            stats_.mobile_connections++;
        } else if (new_client.client_type == "desktop") {
            stats_.desktop_connections++;
        }
    }

    // Notify connection handler
    if (connection_handler_) {
        connection_handler_(new_client);
    }

    Logging::get().info("Client connected: {} ({})", client_id, new_client.client_type);
    return client_id;
}

void RealtimeSyncSystem::remove_client(const std::string& client_id) {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    auto it = clients_.find(client_id);
    if (it != clients_.end()) {
        WebSocketClient client = it->second;

        // Remove from all channels
        unsubscribe_all(client_id);

        // Update statistics
        {
            std::lock_guard<std::mutex> stats_lock(stats_mutex_);
            stats_.total_connections--;
            if (client.client_type == "mobile") {
                stats_.mobile_connections--;
            } else if (client.client_type == "desktop") {
                stats_.desktop_connections--;
            }
        }

        // Notify disconnect handler
        if (disconnect_handler_) {
            disconnect_handler_(client);
        }

        clients_.erase(it);
        Logging::get().info("Client disconnected: {}", client_id);
    }
}

void RealtimeSyncSystem::update_client_activity(const std::string& client_id) {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    auto it = clients_.find(client_id);
    if (it != clients_.end()) {
        it->second.last_activity = std::chrono::system_clock::now();
    }
}

std::vector<RealtimeSyncSystem::WebSocketClient> RealtimeSyncSystem::get_connected_clients() const {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    std::vector<WebSocketClient> clients;
    for (const auto& [id, client] : clients_) {
        clients.push_back(client);
    }
    return clients;
}

RealtimeSyncSystem::WebSocketClient RealtimeSyncSystem::get_client(const std::string& client_id) const {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    auto it = clients_.find(client_id);
    if (it != clients_.end()) {
        return it->second;
    }
    return WebSocketClient{};
}

void RealtimeSyncSystem::authenticate_client(const std::string& client_id, const std::string& token) {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    auto it = clients_.find(client_id);
    if (it != clients_.end()) {
        if (auth_handler_) {
            it->second.is_authenticated = auth_handler_(it->second, token);
        } else {
            // Default authentication
            it->second.is_authenticated = !token.empty();
        }
        it->second.auth_token = token;
    }
}

bool RealtimeSyncSystem::is_client_authenticated(const std::string& client_id) const {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    auto it = clients_.find(client_id);
    return it != clients_.end() && it->second.is_authenticated;
}

void RealtimeSyncSystem::subscribe(const std::string& client_id, const std::string& channel) {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    channels_[channel].push_back(client_id);

    // Update client subscriptions
    std::lock_guard<std::mutex> client_lock(clients_mutex_);
    auto it = clients_.find(client_id);
    if (it != clients_.end()) {
        it->second.subscriptions[channel] = std::chrono::system_clock::now();
    }

    Logging::get().debug("Client {} subscribed to channel {}", client_id, channel);
}

void RealtimeSyncSystem::unsubscribe(const std::string& client_id, const std::string& channel) {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    auto it = channels_.find(channel);
    if (it != channels_.end()) {
        auto& subscribers = it->second;
        subscribers.erase(std::remove(subscribers.begin(), subscribers.end(), client_id), subscribers.end());
        if (subscribers.empty()) {
            channels_.erase(it);
        }
    }

    // Remove from client subscriptions
    std::lock_guard<std::mutex> client_lock(clients_mutex_);
    auto client_it = clients_.find(client_id);
    if (client_it != clients_.end()) {
        client_it->second.subscriptions.erase(channel);
    }

    Logging::get().debug("Client {} unsubscribed from channel {}", client_id, channel);
}

void RealtimeSyncSystem::unsubscribe_all(const std::string& client_id) {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    for (auto& [channel, subscribers] : channels_) {
        subscribers.erase(std::remove(subscribers.begin(), subscribers.end(), client_id), subscribers.end());
    }

    // Clear client subscriptions
    std::lock_guard<std::mutex> client_lock(clients_mutex_);
    auto it = clients_.find(client_id);
    if (it != clients_.end()) {
        it->second.subscriptions.clear();
    }
}

std::vector<std::string> RealtimeSyncSystem::get_subscriptions(const std::string& client_id) const {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    auto it = clients_.find(client_id);
    if (it != clients_.end()) {
        std::vector<std::string> subscriptions;
        for (const auto& [channel, timestamp] : it->second.subscriptions) {
            subscriptions.push_back(channel);
        }
        return subscriptions;
    }
    return {};
}

std::vector<std::string> RealtimeSyncSystem::get_subscribers(const std::string& channel) const {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    auto it = channels_.find(channel);
    if (it != channels_.end()) {
        return it->second;
    }
    return {};
}

bool RealtimeSyncSystem::send_message(const std::string& client_id, const SyncMessage& message) {
    // Check if client exists and is connected
    if (!is_client_connected(client_id)) {
        Logging::get().warning("Cannot send message to disconnected client: {}", client_id);
        return false;
    }

    // Update client activity
    update_client_activity(client_id);

    // In a real implementation, this would send the message via WebSocket
    // For now, we'll queue it for processing
    queue_message(message);

    // Update statistics
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.messages_sent++;
    }

    return true;
}

bool RealtimeSyncSystem::broadcast(const SyncMessage& message) {
    // Send to all connected clients
    std::vector<std::string> client_ids;
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        for (const auto& [id, client] : clients_) {
            client_ids.push_back(id);
        }
    }

    bool success = true;
    for (const auto& client_id : client_ids) {
        if (!send_message(client_id, message)) {
            success = false;
        }
    }

    return success;
}

bool RealtimeSyncSystem::send_to_channel(const std::string& channel, const SyncMessage& message) {
    auto subscribers = get_subscribers(channel);
    bool success = true;
    for (const auto& subscriber : subscribers) {
        if (!send_message(subscriber, message)) {
            success = false;
        }
    }
    return success;
}

bool RealtimeSyncSystem::send_to_user(const std::string& user_id, const SyncMessage& message) {
    std::vector<std::string> user_clients;
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        for (const auto& [id, client] : clients_) {
            if (client.user_id == user_id) {
                user_clients.push_back(id);
            }
        }
    }

    bool success = true;
    for (const auto& client_id : user_clients) {
        if (!send_message(client_id, message)) {
            success = false;
        }
    }

    return success;
}

bool RealtimeSyncSystem::send_to_device(const std::string& device_id, const SyncMessage& message) {
    std::vector<std::string> device_clients;
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        for (const auto& [id, client] : clients_) {
            if (client.device_id == device_id) {
                device_clients.push_back(id);
            }
        }
    }

    bool success = true;
    for (const auto& client_id : device_clients) {
        if (!send_message(client_id, message)) {
            success = false;
        }
    }

    return success;
}

void RealtimeSyncSystem::update_printer_status(const std::string& printer_id, const RestAPIFramework::PrinterStatus& status) {
    SyncMessage message;
    message.id = generate_message_id();
    message.type = MessageTypes::PRINTER_STATUS;
    message.target = "channel";
    message.target_id = Channels::PRINTER_UPDATES;
    message.data = serialize_to_json(status);
    message.priority = 1;
    message.timestamp = std::chrono::system_clock::now();

    send_to_channel(Channels::PRINTER_UPDATES, message);
}

void RealtimeSyncSystem::update_print_progress(const std::string& job_id, double progress, const std::string& status) {
    json progress_data = {
        {"job_id", job_id},
        {"progress", progress},
        {"status", status},
        {"timestamp", get_current_timestamp()}
    };

    SyncMessage message;
    message.id = generate_message_id();
    message.type = MessageTypes::PRINT_PROGRESS;
    message.target = "channel";
    message.target_id = Channels::PRINT_JOBS;
    message.data = progress_data.dump();
    message.priority = 1;
    message.timestamp = std::chrono::system_clock::now();

    send_to_channel(Channels::PRINT_JOBS, message);
}

void RealtimeSyncSystem::send_print_notification(const std::string& user_id, const std::string& type, const std::string& message) {
    SyncMessage sync_message;
    sync_message.id = generate_message_id();
    sync_message.type = MessageTypes::PRINT_NOTIFICATION;
    sync_message.target = "user";
    sync_message.target_id = user_id;
    sync_message.priority = (type == "error") ? 3 : 2;
    sync_message.timestamp = std::chrono::system_clock::now();

    json notification_data = {
        {"type", type},
        {"message", message},
        {"timestamp", get_current_timestamp()}
    };
    sync_message.data = notification_data.dump();

    send_to_user(user_id, sync_message);

    // Also send push notification
    send_push_to_user(user_id, "Print Status Update", message, type);
}

void RealtimeSyncSystem::sync_settings(const std::string& user_id, const std::map<std::string, std::string>& settings) {
    json settings_data = json::object();
    for (const auto& [key, value] : settings) {
        settings_data[key] = value;
    }

    SyncMessage message;
    message.id = generate_message_id();
    message.type = MessageTypes::SETTINGS_SYNC;
    message.target = "user";
    message.target_id = user_id;
    message.data = settings_data.dump();
    message.priority = 1;
    message.timestamp = std::chrono::system_clock::now();

    send_to_user(user_id, message);
}

void RealtimeSyncSystem::send_push_notification(const PushNotification& notification) {
    std::lock_guard<std::mutex> lock(push_mutex_);
    push_notifications_.push_back(notification);

    // In a real implementation, this would integrate with Firebase Cloud Messaging,
    // Apple Push Notification Service, or similar services
    Logging::get().info("Push notification queued for {} ({})", notification.user_id, notification.device_id);
}

void RealtimeSyncSystem::send_push_to_user(const std::string& user_id, const std::string& title, const std::string& message, const std::string& type) {
    PushNotification notification;
    notification.id = generate_notification_id();
    notification.user_id = user_id;
    notification.title = title;
    notification.message = message;
    notification.type = type;
    notification.created_at = std::chrono::system_clock::now();
    notification.expires_at = std::chrono::system_clock::now() + std::chrono::hours(24);
    notification.is_sent = false;
    notification.is_delivered = false;
    notification.retry_count = 0;

    // Get all devices for this user
    std::vector<std::string> device_ids;
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        for (const auto& [id, client] : clients_) {
            if (client.user_id == user_id && !client.device_id.empty()) {
                device_ids.push_back(client.device_id);
            }
        }
    }

    // Send to all user devices
    for (const auto& device_id : device_ids) {
        notification.device_id = device_id;
        send_push_notification(notification);
    }
}

void RealtimeSyncSystem::send_push_to_device(const std::string& device_id, const std::string& title, const std::string& message, const std::string& type) {
    // Get user for this device
    std::string user_id;
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        for (const auto& [id, client] : clients_) {
            if (client.device_id == device_id) {
                user_id = client.user_id;
                break;
            }
        }
    }

    PushNotification notification;
    notification.id = generate_notification_id();
    notification.user_id = user_id;
    notification.device_id = device_id;
    notification.title = title;
    notification.message = message;
    notification.type = type;
    notification.created_at = std::chrono::system_clock::now();
    notification.expires_at = std::chrono::system_clock::now() + std::chrono::hours(24);
    notification.is_sent = false;
    notification.is_delivered = false;
    notification.retry_count = 0;

    send_push_notification(notification);
}

std::vector<RealtimeSyncSystem::PushNotification> RealtimeSyncSystem::get_pending_notifications() const {
    std::lock_guard<std::mutex> lock(push_mutex_);
    std::vector<PushNotification> pending;
    for (const auto& notification : push_notifications_) {
        if (!notification.is_sent) {
            pending.push_back(notification);
        }
    }
    return pending;
}

RealtimeSyncSystem::SyncStats RealtimeSyncSystem::get_stats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}

void RealtimeSyncSystem::reset_stats() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    stats_.total_connections = 0;
    stats_.mobile_connections = 0;
    stats_.desktop_connections = 0;
    stats_.messages_sent = 0;
    stats_.messages_received = 0;
    stats_.errors = 0;
    stats_.avg_response_time = 0.0;
    stats_.start_time = std::chrono::system_clock::now();
}

std::vector<std::string> RealtimeSyncSystem::get_active_channels() const {
    std::lock_guard<std::mutex> lock(channels_mutex_);
    std::vector<std::string> channels;
    for (const auto& [channel, subscribers] : channels_) {
        if (!subscribers.empty()) {
            channels.push_back(channel);
        }
    }
    return channels;
}

void RealtimeSyncSystem::queue_message(const SyncMessage& message) {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    if (message_queue_.size() < MAX_QUEUE_SIZE) {
        message_queue_.push(message);
        queue_condition_.notify_one();
    } else {
        Logging::get().warning("Message queue full, dropping message");
        {
            std::lock_guard<std::mutex> stats_lock(stats_mutex_);
            stats_.errors++;
        }
    }
}

void RealtimeSyncSystem::clear_queue() {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    std::queue<SyncMessage> empty;
    std::swap(message_queue_, empty);
}

void RealtimeSyncSystem::server_loop() {
    // Main server loop
    while (running_) {
        // In a real implementation, this would handle WebSocket connections
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void RealtimeSyncSystem::message_processor_loop() {
    while (running_) {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        queue_condition_.wait(lock, [this] { return !message_queue_.empty() || !running_; });

        if (!running_) break;

        if (!message_queue_.empty()) {
            SyncMessage message = message_queue_.front();
            message_queue_.pop();
            lock.unlock();

            // Process the message
            process_message(WebSocketClient{}, message); // TODO: Get actual client

            // Update statistics
            {
                std::lock_guard<std::mutex> stats_lock(stats_mutex_);
                stats_.messages_received++;
            }
        }
    }
}

void RealtimeSyncSystem::cleanup_loop() {
    while (running_) {
        cleanup_inactive_clients();
        retry_failed_notifications();
        std::this_thread::sleep_for(std::chrono::seconds(CLEANUP_INTERVAL));
    }
}

void RealtimeSyncSystem::process_message(const WebSocketClient& client, const SyncMessage& message) {
    // Handle message based on type
    if (message.type == MessageTypes::PRINTER_STATUS) {
        // Handle printer status update
    } else if (message.type == MessageTypes::PRINT_PROGRESS) {
        // Handle print progress update
    } else if (message.type == MessageTypes::SETTINGS_SYNC) {
        // Handle settings synchronization
    }

    // Call message handler if set
    if (message_handler_) {
        message_handler_(client, message);
    }
}

void RealtimeSyncSystem::cleanup_inactive_clients() {
    auto now = std::chrono::system_clock::now();
    std::vector<std::string> inactive_clients;

    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        for (const auto& [id, client] : clients_) {
            auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - client.last_activity);
            if (duration.count() > CLIENT_TIMEOUT) {
                inactive_clients.push_back(id);
            }
        }
    }

    for (const auto& client_id : inactive_clients) {
        remove_client(client_id);
    }
}

void RealtimeSyncSystem::retry_failed_notifications() {
    std::lock_guard<std::mutex> lock(push_mutex_);
    auto now = std::chrono::system_clock::now();

    for (auto& notification : push_notifications_) {
        if (!notification.is_sent && notification.retry_count < MAX_RETRY_ATTEMPTS) {
            if (now < notification.expires_at) {
                // Retry sending
                notification.retry_count++;
                // In a real implementation, retry the actual push notification
                Logging::get().debug("Retrying push notification {} (attempt {})", notification.id, notification.retry_count);
            } else {
                // Mark as expired
                notification.is_sent = true;
                Logging::get().warning("Push notification {} expired", notification.id);
            }
        }
    }
}

std::string RealtimeSyncSystem::generate_client_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "client_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string RealtimeSyncSystem::generate_message_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "msg_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string RealtimeSyncSystem::generate_notification_id() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "push_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string RealtimeSyncSystem::get_current_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    return ss.str();
}

bool RealtimeSyncSystem::is_client_connected(const std::string& client_id) const {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    return clients_.find(client_id) != clients_.end();
}

std::string RealtimeSyncSystem::serialize_message(const SyncMessage& message) const {
    json msg_json = {
        {"id", message.id},
        {"type", message.type},
        {"subtype", message.subtype},
        {"target", message.target},
        {"target_id", message.target_id},
        {"data", message.data},
        {"sender_id", message.sender_id},
        {"timestamp", std::chrono::system_clock::to_time_t(message.timestamp)},
        {"priority", message.priority},
        {"requires_ack", message.requires_ack},
        {"correlation_id", message.correlation_id}
    };
    return msg_json.dump();
}

} // namespace API
} // namespace TurboSnail