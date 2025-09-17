#include "protocols/mqtt_websocket_support.hpp"
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast.hpp>
#include <boost/beast/ssl.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <random>
#include <sstream>
#include <iomanip>

namespace turbo_snail::protocols {

// MqttClient implementation
MqttClient& MqttClient::instance() {
    static MqttClient instance;
    return instance;
}

bool MqttClient::connect(const MqttConfig& config) {
    std::lock_guard<std::mutex> lock(connection_mutex_);

    if (connected_) {
        return true;
    }

    config_ = config;

    try {
        // Create IO context
        io_context_ = std::make_unique<boost::asio::io_context>();

        // Create socket
        if (config_.use_ssl) {
            // Create SSL context
            ssl_context_ = std::make_unique<boost::asio::ssl::context>(boost::asio::ssl::context::tlsv12);
            ssl_context_->set_options(
                boost::asio::ssl::context::default_workarounds |
                boost::asio::ssl::context::no_sslv2 |
                boost::asio::ssl::context::no_sslv3
            );

            ssl_socket_ = std::make_unique<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>(
                *io_context_, *ssl_context_);
        } else {
            socket_ = std::make_unique<boost::asio::ip::tcp::socket>(*io_context_);
        }

        // Resolve host
        boost::asio::ip::tcp::resolver resolver(*io_context_);
        auto results = resolver.resolve(config_.broker_host, std::to_string(config_.broker_port));

        // Connect to broker
        if (config_.use_ssl) {
            boost::asio::connect(ssl_socket_->lowest_layer(), results.begin(), results.end());
            ssl_socket_->handshake(boost::asio::ssl::stream_base::client);
        } else {
            boost::asio::connect(*socket_, results.begin(), results.end());
        }

        // Send CONNECT packet
        if (!send_connect_packet()) {
            return false;
        }

        // Start background threads
        running_ = true;
        receive_thread_ = std::thread(&MqttClient::message_receiver, this);
        keep_alive_thread_ = std::thread(&MqttClient::keep_alive_sender, this);

        connected_ = true;
        last_activity_ = std::chrono::system_clock::now();

        return true;
    } catch (const std::exception& e) {
        disconnect();
        return false;
    }
}

void MqttClient::disconnect() {
    std::lock_guard<std::mutex> lock(connection_mutex_);

    if (!connected_) {
        return;
    }

    running_ = false;

    // Send DISCONNECT packet
    send_disconnect_packet();

    // Stop background threads
    if (receive_thread_.joinable()) {
        receive_thread_.join();
    }

    if (keep_alive_thread_.joinable()) {
        keep_alive_thread_.join();
    }

    // Close socket
    if (ssl_socket_) {
        try {
            ssl_socket_->shutdown();
            ssl_socket_->lowest_layer().close();
        } catch (const std::exception&) {
            // Ignore errors during close
        }
        ssl_socket_.reset();
    }

    if (socket_) {
        try {
            socket_->shutdown(boost::asio::ip::tcp::socket::shutdown_both);
            socket_->close();
        } catch (const std::exception&) {
            // Ignore errors during close
        }
        socket_.reset();
    }

    // Clear message queue
    {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        std::queue<MqttMessage> empty_queue;
        message_queue_.swap(empty_queue);
    }

    connected_ = false;
}

bool MqttClient::is_connected() const {
    return connected_;
}

bool MqttClient::reconnect() {
    disconnect();
    return connect(config_);
}

bool MqttClient::publish(const std::string& topic, const std::string& payload, MqttQoS qos, bool retain) {
    MqttMessage message;
    message.topic = topic;
    message.payload = payload;
    message.qos = static_cast<int>(qos);
    message.retain = retain;
    message.timestamp = std::chrono::system_clock::now();

    return publish(message);
}

bool MqttClient::publish(const MqttMessage& message) {
    if (!connected_ || !message.is_valid()) {
        return false;
    }

    return send_publish_packet(message);
}

bool MqttClient::subscribe(const std::string& topic, MqttQoS qos, std::function<void(const MqttMessage&)> callback) {
    if (!connected_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(subscriptions_mutex_);

    // Send SUBSCRIBE packet
    if (!send_subscribe_packet(topic, qos)) {
        return false;
    }

    // Add subscription
    Subscription subscription;
    subscription.topic = topic;
    subscription.qos = qos;
    subscription.callback = callback;
    subscription.active = true;
    subscription.subscribed_at = std::chrono::system_clock::now();

    subscriptions_[topic] = subscription;

    return true;
}

bool MqttClient::unsubscribe(const std::string& topic) {
    if (!connected_) {
        return false;
    }

    // Send UNSUBSCRIBE packet
    if (!send_unsubscribe_packet(topic)) {
        return false;
    }

    // Remove subscription
    std::lock_guard<std::mutex> lock(subscriptions_mutex_);
    subscriptions_.erase(topic);

    return true;
}

std::vector<std::string> MqttClient::get_subscriptions() const {
    std::lock_guard<std::mutex> lock(subscriptions_mutex_);

    std::vector<std::string> topics;
    for (const auto& [topic, subscription] : subscriptions_) {
        if (subscription.active) {
            topics.push_back(topic);
        }
    }

    return topics;
}

void MqttClient::set_will_message(const std::string& topic, const std::string& message, MqttQoS qos, bool retain) {
    std::lock_guard<std::mutex> lock(connection_mutex_);
    config_.will_topic = topic;
    config_.will_message = message;
    config_.will_qos = static_cast<int>(qos);
    config_.will_retain = retain;
}

ProtocolMetrics MqttClient::get_metrics() const {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    return metrics_;
}

void MqttClient::reset_metrics() {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    metrics_ = ProtocolMetrics{};
}

const MqttClient::MqttConfig& MqttClient::get_config() const {
    return config_;
}

void MqttClient::reconfigure(const MqttConfig& config) {
    std::lock_guard<std::mutex> lock(connection_mutex_);
    config_ = config;
}

bool MqttClient::is_healthy() const {
    if (!connected_) {
        return false;
    }

    auto now = std::chrono::system_clock::now();
    auto time_since_activity = now - last_activity_;

    // Consider unhealthy if no activity for more than keep_alive * 2
    return time_since_activity < std::chrono::seconds(config_.keep_alive * 2);
}

std::chrono::system_clock::time_point MqttClient::get_last_activity() const {
    return last_activity_;
}

void MqttClient::message_receiver() {
    while (running_) {
        try {
            if (!receive_packet()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        } catch (const std::exception&) {
            // Handle receive errors
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
}

void MqttClient::keep_alive_sender() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(config_.keep_alive / 2));

        if (running_ && connected_) {
            send_ping_req_packet();
        }
    }
}

bool MqttClient::send_connect_packet() {
    // Build CONNECT packet
    std::vector<uint8_t> packet;

    // Fixed header
    packet.push_back(0x10); // CONNECT

    // Variable header (will be updated later)
    packet.push_back(0x00); // Remaining length (placeholder)
    size_t remaining_length_pos = packet.size() - 1;

    // Protocol name
    std::string protocol_name = "MQTT";
    packet.push_back(0x00);
    packet.push_back(static_cast<uint8_t>(protocol_name.size()));
    for (char c : protocol_name) {
        packet.push_back(static_cast<uint8_t>(c));
    }

    // Protocol level
    packet.push_back(0x04); // MQTT 3.1.1

    // Connect flags
    uint8_t connect_flags = 0x00;
    if (config_.clean_session) {
        connect_flags |= 0x02;
    }
    if (!config_.will_topic.empty()) {
        connect_flags |= 0x04;
        connect_flags |= (config_.will_qos << 3);
        if (config_.will_retain) {
            connect_flags |= 0x20;
        }
    }
    if (!config_.username.empty()) {
        connect_flags |= 0x80;
    }
    if (!config_.password.empty()) {
        connect_flags |= 0x40;
    }
    packet.push_back(connect_flags);

    // Keep alive
    packet.push_back(static_cast<uint8_t>(config_.keep_alive >> 8));
    packet.push_back(static_cast<uint8_t>(config_.keep_alive & 0xFF));

    // Client ID
    if (config_.client_id.empty()) {
        config_.client_id = generate_client_id();
    }
    packet.push_back(0x00);
    packet.push_back(static_cast<uint8_t>(config_.client_id.size()));
    for (char c : config_.client_id) {
        packet.push_back(static_cast<uint8_t>(c));
    }

    // Will topic and message (if present)
    if (!config_.will_topic.empty()) {
        packet.push_back(0x00);
        packet.push_back(static_cast<uint8_t>(config_.will_topic.size()));
        for (char c : config_.will_topic) {
            packet.push_back(static_cast<uint8_t>(c));
        }

        packet.push_back(0x00);
        packet.push_back(static_cast<uint8_t>(config_.will_message.size()));
        for (char c : config_.will_message) {
            packet.push_back(static_cast<uint8_t>(c));
        }
    }

    // Username and password (if present)
    if (!config_.username.empty()) {
        packet.push_back(0x00);
        packet.push_back(static_cast<uint8_t>(config_.username.size()));
        for (char c : config_.username) {
            packet.push_back(static_cast<uint8_t>(c));
        }
    }

    if (!config_.password.empty()) {
        packet.push_back(0x00);
        packet.push_back(static_cast<uint8_t>(config_.password.size()));
        for (char c : config_.password) {
            packet.push_back(static_cast<uint8_t>(c));
        }
    }

    // Update remaining length
    size_t remaining_length = packet.size() - remaining_length_pos - 1;
    packet[remaining_length_pos] = static_cast<uint8_t>(remaining_length);

    // Send packet
    auto encoded_packet = encode_mqtt_packet(packet);
    if (config_.use_ssl) {
        boost::asio::write(*ssl_socket_, boost::asio::buffer(encoded_packet));
    } else {
        boost::asio::write(*socket_, boost::asio::buffer(encoded_packet));
    }

    return true;
}

bool MqttClient::send_publish_packet(const MqttMessage& message) {
    // Build PUBLISH packet
    std::vector<uint8_t> packet;

    // Fixed header
    uint8_t fixed_header = 0x30; // PUBLISH

    if (message.qos > 0) {
        fixed_header |= (message.qos << 1);
    }
    if (message.retain) {
        fixed_header |= 0x01;
    }
    packet.push_back(fixed_header);

    // Variable header (will be updated later)
    packet.push_back(0x00); // Remaining length (placeholder)
    size_t remaining_length_pos = packet.size() - 1;

    // Topic name
    packet.push_back(0x00);
    packet.push_back(static_cast<uint8_t>(message.topic.size()));
    for (char c : message.topic) {
        packet.push_back(static_cast<uint8_t>(c));
    }

    // Message ID (if QoS > 0)
    uint16_t message_id = 0;
    if (message.qos > 0) {
        message_id = get_next_message_id();
        packet.push_back(static_cast<uint8_t>(message_id >> 8));
        packet.push_back(static_cast<uint8_t>(message_id & 0xFF));
    }

    // Payload
    for (char c : message.payload) {
        packet.push_back(static_cast<uint8_t>(c));
    }

    // Update remaining length
    size_t remaining_length = packet.size() - remaining_length_pos - 1;
    packet[remaining_length_pos] = static_cast<uint8_t>(remaining_length);

    // Send packet
    auto encoded_packet = encode_mqtt_packet(packet);
    if (config_.use_ssl) {
        boost::asio::write(*ssl_socket_, boost::asio::buffer(encoded_packet));
    } else {
        boost::asio::write(*socket_, boost::asio::buffer(encoded_packet));
    }

    last_activity_ = std::chrono::system_clock::now();

    // Update metrics
    metrics_.messages_sent++;
    metrics_.bytes_sent += encoded_packet.size();

    return true;
}

bool MqttClient::send_subscribe_packet(const std::string& topic, MqttQoS qos) {
    // Build SUBSCRIBE packet
    std::vector<uint8_t> packet;

    // Fixed header
    packet.push_back(0x82); // SUBSCRIBE

    // Variable header (will be updated later)
    packet.push_back(0x00); // Remaining length (placeholder)
    size_t remaining_length_pos = packet.size() - 1;

    // Message ID
    uint16_t message_id = get_next_message_id();
    packet.push_back(static_cast<uint8_t>(message_id >> 8));
    packet.push_back(static_cast<uint8_t>(message_id & 0xFF));

    // Topic filter and QoS
    packet.push_back(0x00);
    packet.push_back(static_cast<uint8_t>(topic.size()));
    for (char c : topic) {
        packet.push_back(static_cast<uint8_t>(c));
    }
    packet.push_back(static_cast<uint8_t>(qos));

    // Update remaining length
    size_t remaining_length = packet.size() - remaining_length_pos - 1;
    packet[remaining_length_pos] = static_cast<uint8_t>(remaining_length);

    // Send packet
    auto encoded_packet = encode_mqtt_packet(packet);
    if (config_.use_ssl) {
        boost::asio::write(*ssl_socket_, boost::asio::buffer(encoded_packet));
    } else {
        boost::asio::write(*socket_, boost::asio::buffer(encoded_packet));
    }

    return true;
}

bool MqttClient::send_unsubscribe_packet(const std::string& topic) {
    // Build UNSUBSCRIBE packet
    std::vector<uint8_t> packet;

    // Fixed header
    packet.push_back(0xA2); // UNSUBSCRIBE

    // Variable header (will be updated later)
    packet.push_back(0x00); // Remaining length (placeholder)
    size_t remaining_length_pos = packet.size() - 1;

    // Message ID
    uint16_t message_id = get_next_message_id();
    packet.push_back(static_cast<uint8_t>(message_id >> 8));
    packet.push_back(static_cast<uint8_t>(message_id & 0xFF));

    // Topic filter
    packet.push_back(0x00);
    packet.push_back(static_cast<uint8_t>(topic.size()));
    for (char c : topic) {
        packet.push_back(static_cast<uint8_t>(c));
    }

    // Update remaining length
    size_t remaining_length = packet.size() - remaining_length_pos - 1;
    packet[remaining_length_pos] = static_cast<uint8_t>(remaining_length);

    // Send packet
    auto encoded_packet = encode_mqtt_packet(packet);
    if (config_.use_ssl) {
        boost::asio::write(*ssl_socket_, boost::asio::buffer(encoded_packet));
    } else {
        boost::asio::write(*socket_, boost::asio::buffer(encoded_packet));
    }

    return true;
}

bool MqttClient::send_ping_req_packet() {
    // Build PINGREQ packet
    std::vector<uint8_t> packet = {0xC0, 0x00}; // PINGREQ with 0 remaining length

    // Send packet
    auto encoded_packet = encode_mqtt_packet(packet);
    if (config_.use_ssl) {
        boost::asio::write(*ssl_socket_, boost::asio::buffer(encoded_packet));
    } else {
        boost::asio::write(*socket_, boost::asio::buffer(encoded_packet));
    }

    last_activity_ = std::chrono::system_clock::now();

    return true;
}

bool MqttClient::send_disconnect_packet() {
    // Build DISCONNECT packet
    std::vector<uint8_t> packet = {0xE0, 0x00}; // DISCONNECT with 0 remaining length

    // Send packet
    auto encoded_packet = encode_mqtt_packet(packet);
    try {
        if (config_.use_ssl && ssl_socket_) {
            boost::asio::write(*ssl_socket_, boost::asio::buffer(encoded_packet));
        } else if (socket_) {
            boost::asio::write(*socket_, boost::asio::buffer(encoded_packet));
        }
    } catch (const std::exception&) {
        // Ignore errors during disconnect
    }

    return true;
}

bool MqttClient::receive_packet() {
    boost::asio::streambuf buffer;
    boost::system::error_code ec;

    // Read fixed header (first byte)
    if (config_.use_ssl) {
        boost::asio::read(*ssl_socket_, buffer.prepare(1), ec);
    } else {
        boost::asio::read(*socket_, buffer.prepare(1), ec);
    }

    if (ec) {
        return false;
    }

    buffer.commit(1);
    uint8_t fixed_header = *boost::asio::buffer_cast<const uint8_t*>(buffer.data());
    buffer.consume(1);

    // Read remaining length
    uint32_t remaining_length = 0;
    uint8_t byte;
    int multiplier = 1;

    do {
        if (config_.use_ssl) {
            boost::asio::read(*ssl_socket_, buffer.prepare(1), ec);
        } else {
            boost::asio::read(*socket_, buffer.prepare(1), ec);
        }

        if (ec) {
            return false;
        }

        buffer.commit(1);
        byte = *boost::asio::buffer_cast<const uint8_t*>(buffer.data());
        buffer.consume(1);

        remaining_length += (byte & 0x7F) * multiplier;
        multiplier *= 128;

        if (multiplier > 128 * 128 * 128) {
            return false; // Malformed remaining length
        }
    } while ((byte & 0x80) != 0);

    // Read remaining data
    if (remaining_length > 0) {
        if (config_.use_ssl) {
            boost::asio::read(*ssl_socket_, buffer.prepare(remaining_length), ec);
        } else {
            boost::asio::read(*socket_, buffer.prepare(remaining_length), ec);
        }

        if (ec) {
            return false;
        }

        buffer.commit(remaining_length);
    }

    // Process packet based on type
    uint8_t packet_type = (fixed_header >> 4) & 0x0F;
    std::vector<uint8_t> packet_data(boost::asio::buffer_cast<const uint8_t*>(buffer.data()),
                                    boost::asio::buffer_size(buffer.data()));

    switch (packet_type) {
        case 0x03: // PUBLISH
            handle_publish_packet(packet_data);
            break;
        case 0x04: // PUBACK
            handle_puback_packet(packet_data);
            break;
        case 0x05: // PUBREC
            handle_pubrec_packet(packet_data);
            break;
        case 0x06: // PUBREL
            handle_pubrel_packet(packet_data);
            break;
        case 0x07: // PUBCOMP
            handle_pubcomp_packet(packet_data);
            break;
        case 0x09: // SUBACK
            handle_suback_packet(packet_data);
            break;
        case 0x0B: // UNSUBACK
            handle_unsuback_packet(packet_data);
            break;
        case 0x0D: // PINGRESP
            handle_pingresp_packet(packet_data);
            break;
        default:
            // Unknown packet type
            break;
    }

    last_activity_ = std::chrono::system_clock::now();

    // Update metrics
    metrics_.messages_received++;
    metrics_.bytes_received += packet_data.size() + 2; // +2 for fixed header

    return true;
}

void MqttClient::handle_publish_packet(const std::vector<uint8_t>& packet) {
    // Parse PUBLISH packet
    if (packet.size() < 2) {
        return;
    }

    // Extract topic length
    uint16_t topic_length = (packet[0] << 8) | packet[1];
    if (packet.size() < 2 + topic_length) {
        return;
    }

    // Extract topic
    std::string topic(packet.begin() + 2, packet.begin() + 2 + topic_length);

    // Extract message ID (if present)
    uint16_t message_id = 0;
    size_t payload_start = 2 + topic_length;

    if (packet.size() > payload_start + 2) {
        message_id = (packet[payload_start] << 8) | packet[payload_start + 1];
        payload_start += 2;
    }

    // Extract payload
    std::string payload(packet.begin() + payload_start, packet.end());

    // Create message
    MqttMessage message;
    message.topic = topic;
    message.payload = payload;
    message.timestamp = std::chrono::system_clock::now();

    // Add to queue
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        message_queue_.push(message);
        queue_condition_.notify_one();
    }

    // Call callback
    std::lock_guard<std::mutex> sub_lock(subscriptions_mutex_);
    for (const auto& [sub_topic, subscription] : subscriptions_) {
        if (subscription.active && topic_matches(topic, sub_topic)) {
            try {
                subscription.callback(message);
            } catch (const std::exception&) {
                // Ignore callback errors
            }
        }
    }
}

void MqttClient::handle_puback_packet(const std::vector<uint8_t>& packet) {
    if (packet.size() >= 2) {
        uint16_t message_id = (packet[0] << 8) | packet[1];

        // Notify waiting promise
        std::lock_guard<std::mutex> lock(subscriptions_mutex_);
        auto it = pending_responses_.find(message_id);
        if (it != pending_responses_.end()) {
            it->second.set_value(true);
            pending_responses_.erase(it);
        }
    }
}

void MqttClient::handle_pubrec_packet(const std::vector<uint8_t>& packet) {
    if (packet.size() >= 2) {
        uint16_t message_id = (packet[0] << 8) | packet[1];

        // Send PUBREL packet
        std::vector<uint8_t> pubrel_packet = {0x62, 0x02};
        pubrel_packet.push_back(static_cast<uint8_t>(message_id >> 8));
        pubrel_packet.push_back(static_cast<uint8_t>(message_id & 0xFF));

        auto encoded_packet = encode_mqtt_packet(pubrel_packet);
        if (config_.use_ssl) {
            boost::asio::write(*ssl_socket_, boost::asio::buffer(encoded_packet));
        } else {
            boost::asio::write(*socket_, boost::asio::buffer(encoded_packet));
        }
    }
}

void MqttClient::handle_pubrel_packet(const std::vector<uint8_t>& packet) {
    if (packet.size() >= 2) {
        uint16_t message_id = (packet[0] << 8) | packet[1];

        // Send PUBCOMP packet
        std::vector<uint8_t> pubcomp_packet = {0x70, 0x02};
        pubcomp_packet.push_back(static_cast<uint8_t>(message_id >> 8));
        pubcomp_packet.push_back(static_cast<uint8_t>(message_id & 0xFF));

        auto encoded_packet = encode_mqtt_packet(pubcomp_packet);
        if (config_.use_ssl) {
            boost::asio::write(*ssl_socket_, boost::asio::buffer(encoded_packet));
        } else {
            boost::asio::write(*socket_, boost::asio::buffer(encoded_packet));
        }
    }
}

void MqttClient::handle_pubcomp_packet(const std::vector<uint8_t>& packet) {
    if (packet.size() >= 2) {
        uint16_t message_id = (packet[0] << 8) | packet[1];

        // Notify waiting promise
        std::lock_guard<std::mutex> lock(subscriptions_mutex_);
        auto it = pending_responses_.find(message_id);
        if (it != pending_responses_.end()) {
            it->second.set_value(true);
            pending_responses_.erase(it);
        }
    }
}

void MqttClient::handle_suback_packet(const std::vector<uint8_t>& packet) {
    if (packet.size() >= 3) {
        uint16_t message_id = (packet[0] << 8) | packet[1];
        uint8_t return_code = packet[2];

        // Update subscription status
        if (return_code <= 2) { // Valid QoS level
            std::lock_guard<std::mutex> lock(subscriptions_mutex_);
            for (auto& [topic, subscription] : subscriptions_) {
                if (subscription.active) {
                    subscription.qos = static_cast<MqttQoS>(return_code);
                    break;
                }
            }
        }

        // Notify waiting promise
        auto it = pending_responses_.find(message_id);
        if (it != pending_responses_.end()) {
            it->second.set_value(true);
            pending_responses_.erase(it);
        }
    }
}

void MqttClient::handle_unsuback_packet(const std::vector<uint8_t>& packet) {
    if (packet.size() >= 2) {
        uint16_t message_id = (packet[0] << 8) | packet[1];

        // Notify waiting promise
        std::lock_guard<std::mutex> lock(subscriptions_mutex_);
        auto it = pending_responses_.find(message_id);
        if (it != pending_responses_.end()) {
            it->second.set_value(true);
            pending_responses_.erase(it);
        }
    }
}

void MqttClient::handle_pingresp_packet(const std::vector<uint8_t>& packet) {
    // PINGRESP received, connection is healthy
    last_activity_ = std::chrono::system_clock::now();
}

uint16_t MqttClient::get_next_message_id() {
    std::lock_guard<std::mutex> lock(subscriptions_mutex_);
    return message_id_counter_++;
}

std::vector<uint8_t> MqttClient::encode_mqtt_packet(const std::vector<uint8_t>& payload) {
    std::vector<uint8_t> encoded;

    // Add fixed header and remaining length
    encoded.push_back(payload[0]);

    // Encode remaining length
    uint32_t remaining_length = payload.size() - 1;
    uint8_t encoded_length;

    do {
        encoded_length = remaining_length % 128;
        remaining_length /= 128;

        if (remaining_length > 0) {
            encoded_length |= 0x80;
        }

        encoded.push_back(encoded_length);
    } while (remaining_length > 0);

    // Add payload
    encoded.insert(encoded.end(), payload.begin() + 1, payload.end());

    return encoded;
}

std::string MqttClient::generate_client_id() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dist(0, 15);

    std::stringstream ss;
    ss << "TurboSnail_";

    for (int i = 0; i < 8; i++) {
        ss << std::hex << dist(gen);
    }

    return ss.str();
}

bool MqttClient::topic_matches(const std::string& topic, const std::string& filter) {
    // Simple wildcard matching
    size_t topic_pos = 0;
    size_t filter_pos = 0;

    while (topic_pos < topic.size() && filter_pos < filter.size()) {
        if (filter[filter_pos] == '+') {
            // Single-level wildcard
            // Skip to next level separator
            while (topic_pos < topic.size() && topic[topic_pos] != '/') {
                topic_pos++;
            }
            filter_pos++;
        } else if (filter[filter_pos] == '#') {
            // Multi-level wildcard - matches everything
            return true;
        } else if (topic[topic_pos] != filter[filter_pos]) {
            return false;
        } else {
            topic_pos++;
            filter_pos++;
        }
    }

    return topic_pos == topic.size() && filter_pos == filter.size();
}

// WebSocketClient implementation
WebSocketClient& WebSocketClient::instance() {
    static WebSocketClient instance;
    return instance;
}

bool WebSocketClient::connect(const WebSocketConfig& config) {
    std::lock_guard<std::mutex> lock(connection_mutex_);

    if (connected_) {
        return true;
    }

    config_ = config;

    try {
        // Create IO context
        io_context_ = std::make_unique<boost::asio::io_context>();

        // Create resolver
        boost::asio::ip::tcp::resolver resolver(*io_context_);
        auto results = resolver.resolve(config_.host, std::to_string(config_.port));

        // Create WebSocket
        if (config_.use_ssl) {
            // Create SSL context
            auto ssl_context = std::make_unique<boost::asio::ssl::context>(boost::asio::ssl::context::tlsv12);
            ssl_context->set_options(
                boost::asio::ssl::context::default_workarounds |
                boost::asio::ssl::context::no_sslv2 |
                boost::asio::ssl::context::no_sslv3
            );

            wss_ = std::make_unique<boost::beast::websocket::stream<boost::beast::ssl_stream<boost::beast::tcp_stream>>>(
                *io_context_, *ssl_context);

            // Connect SSL layer
            boost::beast::get_lowest_layer(*wss_).connect(results.begin(), results.end());
            wss_->next_layer().handshake(boost::asio::ssl::stream_base::client);

            // Perform WebSocket handshake
            wss_->handshake(config_.host, config_.path);
        } else {
            ws_ = std::make_unique<boost::beast::websocket::stream<boost::beast::tcp_stream>>(*io_context_);

            // Connect
            boost::beast::get_lowest_layer(*ws_).connect(results.begin(), results.end());

            // Perform WebSocket handshake
            ws_->handshake(config_.host, config_.path);
        }

        // Start background threads
        running_ = true;
        receive_thread_ = std::thread(&WebSocketClient::message_receiver, this);
        ping_thread_ = std::thread(&WebSocketClient::ping_sender, this);

        connected_ = true;
        last_activity_ = std::chrono::system_clock::now();

        // Emit connected event
        handle_event(WebSocketEvent{
            WebSocketEvent::Type::CONNECTED,
            std::chrono::system_clock::now(),
            "",
            WebSocketMessage::OpCode::TEXT,
            ""
        });

        return true;
    } catch (const std::exception& e) {
        disconnect();
        return false;
    }
}

void WebSocketClient::disconnect() {
    std::lock_guard<std::mutex> lock(connection_mutex_);

    if (!connected_) {
        return;
    }

    running_ = false;

    // Stop background threads
    if (receive_thread_.joinable()) {
        receive_thread_.join();
    }

    if (ping_thread_.joinable()) {
        ping_thread_.join();
    }

    // Close WebSocket
    try {
        if (wss_) {
            wss_->close(boost::beast::websocket::close_code::normal);
        } else if (ws_) {
            ws_->close(boost::beast::websocket::close_code::normal);
        }
    } catch (const std::exception&) {
        // Ignore errors during close
    }

    // Clear message queue
    {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        std::queue<WebSocketMessage> empty_queue;
        message_queue_.swap(empty_queue);
    }

    connected_ = false;

    // Emit disconnected event
    handle_event(WebSocketEvent{
        WebSocketEvent::Type::DISCONNECTED,
        std::chrono::system_clock::now(),
        "",
        WebSocketMessage::OpCode::CLOSE,
        ""
    });
}

bool WebSocketClient::is_connected() const {
    return connected_;
}

bool WebSocketClient::reconnect() {
    disconnect();
    return connect(config_);
}

bool WebSocketClient::send_text(const std::string& text) {
    if (!connected_) {
        return false;
    }

    WebSocketMessage message;
    message.opcode = WebSocketMessage::OpCode::TEXT;
    message.data = text;
    message.timestamp = std::chrono::system_clock::now();

    return send_frame(message);
}

bool WebSocketClient::send_binary(const std::vector<uint8_t>& data) {
    if (!connected_) {
        return false;
    }

    WebSocketMessage message;
    message.opcode = WebSocketMessage::OpCode::BINARY;
    message.data = std::string(data.begin(), data.end());
    message.timestamp = std::chrono::system_clock::now();

    return send_frame(message);
}

bool WebSocketClient::send_ping() {
    if (!connected_) {
        return false;
    }

    WebSocketMessage message;
    message.opcode = WebSocketMessage::OpCode::PING;
    message.data = "";
    message.timestamp = std::chrono::system_clock::now();

    return send_frame(message);
}

bool WebSocketClient::send_pong() {
    if (!connected_) {
        return false;
    }

    WebSocketMessage message;
    message.opcode = WebSocketMessage::OpCode::PONG;
    message.data = "";
    message.timestamp = std::chrono::system_clock::now();

    return send_frame(message);
}

void WebSocketClient::set_message_callback(MessageCallback callback) {
    std::lock_guard<std::mutex> lock(connection_mutex_);
    message_callback_ = callback;
}

void WebSocketClient::set_event_callback(EventCallback callback) {
    std::lock_guard<std::mutex> lock(connection_mutex_);
    event_callback_ = callback;
}

ProtocolMetrics WebSocketClient::get_metrics() const {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    return metrics_;
}

void WebSocketClient::reset_metrics() {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    metrics_ = ProtocolMetrics{};
}

const WebSocketClient::WebSocketConfig& WebSocketClient::get_config() const {
    return config_;
}

void WebSocketClient::reconfigure(const WebSocketConfig& config) {
    std::lock_guard<std::mutex> lock(connection_mutex_);
    config_ = config;
}

bool WebSocketClient::is_healthy() const {
    if (!connected_) {
        return false;
    }

    auto now = std::chrono::system_clock::now();
    auto time_since_activity = now - last_activity_;

    // Consider unhealthy if no activity for more than 30 seconds
    return time_since_activity < std::chrono::seconds(30);
}

std::chrono::system_clock::time_point WebSocketClient::get_last_activity() const {
    return last_activity_;
}

void WebSocketClient::message_receiver() {
    while (running_) {
        try {
            if (wss_) {
                boost::beast::flat_buffer buffer;
                wss_->read(buffer);

                WebSocketMessage message;
                message.data = boost::beast::buffers_to_string(buffer.data());
                message.timestamp = std::chrono::system_clock::now();

                // Get opcode from the last frame
                message.opcode = static_cast<WebSocketMessage::OpCode>(wss_->got_binary() ? 2 : 1);

                handle_message(message);
            } else if (ws_) {
                boost::beast::flat_buffer buffer;
                ws_->read(buffer);

                WebSocketMessage message;
                message.data = boost::beast::buffers_to_string(buffer.data());
                message.timestamp = std::chrono::system_clock::now();

                // Get opcode from the last frame
                message.opcode = static_cast<WebSocketMessage::OpCode>(ws_->got_binary() ? 2 : 1);

                handle_message(message);
            }
        } catch (const boost::beast::websocket::exception& e) {
            if (e.code() == boost::beast::websocket::error::closed) {
                // Normal closure
                break;
            } else {
                // Handle WebSocket errors
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        } catch (const std::exception&) {
            // Handle other errors
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
}

void WebSocketClient::ping_sender() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(15));

        if (running_ && connected_) {
            send_ping();
        }
    }
}

bool WebSocketClient::send_frame(const WebSocketMessage& message) {
    try {
        if (wss_) {
            wss_->write(boost::asio::buffer(message.data));
        } else if (ws_) {
            ws_->write(boost::asio::buffer(message.data));
        }

        last_activity_ = std::chrono::system_clock::now();

        // Update metrics
        metrics_.messages_sent++;
        metrics_.bytes_sent += message.data.size();

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

void WebSocketClient::handle_message(const WebSocketMessage& message) {
    last_activity_ = std::chrono::system_clock::now();

    // Update metrics
    metrics_.messages_received++;
    metrics_.bytes_received += message.data.size();

    // Add to queue
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        message_queue_.push(message);
        queue_condition_.notify_one();
    }

    // Call callback
    if (message_callback_) {
        try {
            message_callback_(message);
        } catch (const std::exception&) {
            // Ignore callback errors
        }
    }

    // Handle control frames
    if (message.opcode == WebSocketMessage::OpCode::PING) {
        send_pong();
    } else if (message.opcode == WebSocketMessage::OpCode::PONG) {
        // PONG received
    } else if (message.opcode == WebSocketMessage::OpCode::CLOSE) {
        // CLOSE frame received
        disconnect();
    }
}

void WebSocketClient::handle_event(const WebSocketEvent& event) {
    if (event_callback_) {
        try {
            event_callback_(event);
        } catch (const std::exception&) {
            // Ignore callback errors
        }
    }
}

// Additional implementation classes (ProtocolNegotiator, RealTimeMonitor, MessageBroker)
// would follow similar patterns but are omitted for brevity in this example

} // namespace turbo_snail::protocols