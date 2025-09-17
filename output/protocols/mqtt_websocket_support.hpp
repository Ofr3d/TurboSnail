#pragma once

#include <string>
#include <memory>
#include <vector>
#include <map>
#include <queue>
#include <mutex>
#include <atomic>
#include <chrono>
#include <functional>
#include <thread>
#include <condition_variable>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast.hpp>
#include <boost/beast/websocket.hpp>
#include <nlohmann/json.hpp>

namespace turbo_snail::protocols {

// Protocol types
enum class ProtocolType {
    HTTP,
    HTTPS,
    WEBSOCKET,
    WEBSOCKET_SECURE,
    MQTT,
    MQTT_SECURE,
    SERIAL,
    USB
};

// Protocol negotiation result
struct ProtocolNegotiation {
    ProtocolType selected_protocol;
    bool secure;
    std::string endpoint;
    int port;
    std::map<std::string, std::string> parameters;
    double priority_score;
};

// MQTT message
struct MqttMessage {
    std::string topic;
    std::string payload;
    int qos = 0;      // Quality of Service level
    bool retain = false;
    int message_id = 0;
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, std::string> properties;

    bool is_valid() const {
        return !topic.empty() && !payload.empty();
    }
};

// MQTT QoS levels
enum class MqttQoS {
    AT_MOST_ONCE = 0,  // Fire and forget
    AT_LEAST_ONCE = 1, // Acknowledged delivery
    EXACTLY_ONCE = 2   // Guaranteed delivery
};

// WebSocket message
struct WebSocketMessage {
    enum class OpCode {
        CONTINUATION = 0x0,
        TEXT = 0x1,
        BINARY = 0x2,
        CLOSE = 0x8,
        PING = 0x9,
        PONG = 0xA
    };

    OpCode opcode = OpCode::TEXT;
    std::string data;
    bool fin = true;  // Final fragment
    bool masked = false;
    std::chrono::system_clock::time_point timestamp;
};

// Protocol metrics
struct ProtocolMetrics {
    std::atomic<uint64_t> messages_sent{0};
    std::atomic<uint64_t> messages_received{0};
    std::atomic<uint64_t> bytes_sent{0};
    std::atomic<uint64_t> bytes_received{0};
    std::atomic<uint64_t> connection_errors{0};
    std::atomic<uint64_t> protocol_errors{0};
    std::atomic<double> average_latency_ms{0.0};
    std::chrono::system_clock::time_point last_activity;
};

// MQTT client implementation
class MqttClient {
public:
    struct MqttConfig {
        std::string broker_host;
        int broker_port = 1883;
        bool use_ssl = false;
        std::string client_id;
        std::string username;
        std::string password;
        int keep_alive = 60;
        int connect_timeout = 5000;
        int read_timeout = 30000;
        bool clean_session = true;
        std::string will_topic;
        std::string will_message;
        int will_qos = 0;
        bool will_retain = false;
    };

    struct Subscription {
        std::string topic;
        MqttQoS qos;
        std::function<void(const MqttMessage&)> callback;
        bool active = false;
        std::chrono::system_clock::time_point subscribed_at;
    };

    static MqttClient& instance();

    // Connection management
    bool connect(const MqttConfig& config);
    void disconnect();
    bool is_connected() const;
    bool reconnect();

    // Publishing
    bool publish(const std::string& topic, const std::string& payload, MqttQoS qos = MqttQoS::AT_LEAST_ONCE, bool retain = false);
    bool publish(const MqttMessage& message);

    // Subscriptions
    bool subscribe(const std::string& topic, MqttQoS qos, std::function<void(const MqttMessage&)> callback);
    bool unsubscribe(const std::string& topic);
    std::vector<std::string> get_subscriptions() const;

    // Will message
    void set_will_message(const std::string& topic, const std::string& message, MqttQoS qos = MqttQoS::AT_LEAST_ONCE, bool retain = false);

    // Metrics
    ProtocolMetrics get_metrics() const;
    void reset_metrics();

    // Configuration
    const MqttConfig& get_config() const;
    void reconfigure(const MqttConfig& config);

    // Connection health
    bool is_healthy() const;
    std::chrono::system_clock::time_point get_last_activity() const;

private:
    MqttClient() = default;
    ~MqttClient();

    MqttConfig config_;
    std::unique_ptr<boost::asio::io_context> io_context_;
    std::unique_ptr<boost::asio::ip::tcp::socket> socket_;
    std::unique_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> ssl_socket_;
    std::unique_ptr<boost::asio::ssl::context> ssl_context_;

    // Connection state
    std::atomic<bool> connected_{false};
    std::atomic<bool> running_{false};
    std::chrono::system_clock::time_point last_activity_;

    // Subscriptions
    std::map<std::string, Subscription> subscriptions_;
    mutable std::mutex subscriptions_mutex_;

    // Message processing
    std::thread receive_thread_;
    std::thread keep_alive_thread_;
    std::queue<MqttMessage> message_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_condition_;

    // MQTT protocol state
    uint16_t message_id_counter_ = 1;
    std::map<uint16_t, std::promise<bool>> pending_responses_;

    // Metrics
    ProtocolMetrics metrics_;
    mutable std::mutex metrics_mutex_;

    // Background threads
    void message_receiver();
    void keep_alive_sender();

    // MQTT protocol implementation
    bool send_connect_packet();
    bool send_publish_packet(const MqttMessage& message);
    bool send_subscribe_packet(const std::string& topic, MqttQoS qos);
    bool send_unsubscribe_packet(const std::string& topic);
    bool send_ping_req_packet();
    bool send_disconnect_packet();

    bool receive_packet();
    void handle_publish_packet(const std::vector<uint8_t>& packet);
    void handle_puback_packet(const std::vector<uint8_t>& packet);
    void handle_pubrec_packet(const std::vector<uint8_t>& packet);
    void handle_pubrel_packet(const std::vector<uint8_t>& packet);
    void handle_pubcomp_packet(const std::vector<uint8_t>& packet);
    void handle_suback_packet(const std::vector<uint8_t>& packet);
    void handle_unsuback_packet(const std::vector<uint8_t>& packet);
    void handle_pingresp_packet(const std::vector<uint8_t>& packet);

    uint16_t get_next_message_id();
    std::vector<uint8_t> encode_mqtt_packet(const std::vector<uint8_t>& payload);
    std::vector<uint8_t> decode_mqtt_packet(std::vector<uint8_t>::const_iterator& it, std::vector<uint8_t>::const_iterator end);
};

// WebSocket client implementation
class WebSocketClient {
public:
    struct WebSocketConfig {
        std::string host;
        int port = 80;
        std::string path = "/";
        bool use_ssl = false;
        std::map<std::string, std::string> headers;
        int connect_timeout = 5000;
        int read_timeout = 30000;
        int write_timeout = 30000;
        bool enable_compression = true;
        std::string subprotocol;
        std::vector<std::string> supported_extensions;
    };

    struct WebSocketEvent {
        enum class Type {
            CONNECTED,
            DISCONNECTED,
            MESSAGE_RECEIVED,
            ERROR_OCCURRED,
            PING_RECEIVED,
            PONG_RECEIVED
        };

        Type type;
        std::chrono::system_clock::time_point timestamp;
        std::string message;
        WebSocketMessage:: OpCode opcode;
        std::string error_message;
    };

    static WebSocketClient& instance();

    // Connection management
    bool connect(const WebSocketConfig& config);
    void disconnect();
    bool is_connected() const;
    bool reconnect();

    // Message handling
    bool send_text(const std::string& text);
    bool send_binary(const std::vector<uint8_t>& data);
    bool send_ping();
    bool send_pong();

    // Event handling
    using MessageCallback = std::function<void(const WebSocketMessage&)>;
    using EventCallback = std::function<void(const WebSocketEvent&)>;

    void set_message_callback(MessageCallback callback);
    void set_event_callback(EventCallback callback);

    // Metrics
    ProtocolMetrics get_metrics() const;
    void reset_metrics();

    // Configuration
    const WebSocketConfig& get_config() const;
    void reconfigure(const WebSocketConfig& config);

    // Connection health
    bool is_healthy() const;
    std::chrono::system_clock::time_point get_last_activity() const;

private:
    WebSocketClient() = default;
    ~WebSocketClient();

    WebSocketConfig config_;
    std::unique_ptr<boost::asio::io_context> io_context_;
    std::unique_ptr<boost::beast::websocket::stream<boost::beast::tcp_stream>> ws_;
    std::unique_ptr<boost::beast::websocket::stream<boost::beast::ssl_stream<boost::beast::tcp_stream>>> wss_;

    // Connection state
    std::atomic<bool> connected_{false};
    std::atomic<bool> running_{false};
    std::chrono::system_clock::time_point last_activity_;

    // Event callbacks
    MessageCallback message_callback_;
    EventCallback event_callback_;

    // Message processing
    std::thread receive_thread_;
    std::thread ping_thread_;
    std::queue<WebSocketMessage> message_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_condition_;

    // Metrics
    ProtocolMetrics metrics_;
    mutable std::mutex metrics_mutex_;

    // Background threads
    void message_receiver();
    void ping_sender();

    // WebSocket helpers
    bool setup_websocket();
    bool send_frame(const WebSocketMessage& message);
    void handle_message(const WebSocketMessage& message);
    void handle_event(const WebSocketEvent& event);
};

// Protocol negotiator
class ProtocolNegotiator {
public:
    struct PrinterCapabilities {
        std::string manufacturer;
        std::string model;
        std::string firmware_version;
        std::vector<ProtocolType> supported_protocols;
        std::map<ProtocolType, int> protocol_ports;
        bool supports_ssl;
        bool supports_websocket;
        bool supports_mqtt;
        std::map<std::string, std::string> features;
    };

    struct NegotiationConfig {
        bool prefer_secure = true;
        bool prefer_real_time = true;
        double latency_weight = 0.4;
        double reliability_weight = 0.3;
        double bandwidth_weight = 0.2;
        double security_weight = 0.1;
        std::chrono::milliseconds timeout{5000};
    };

    static ProtocolNegotiator& instance();

    // Protocol negotiation
    std::vector<ProtocolNegotiation> negotiate_protocols(const std::string& printer_ip, const PrinterCapabilities& caps);
    ProtocolNegotiation select_best_protocol(const std::string& printer_ip, const PrinterCapabilities& caps);
    bool test_protocol(const ProtocolNegotiation& negotiation);

    // Printer capabilities discovery
    PrinterCapabilities discover_capabilities(const std::string& printer_ip);
    bool update_capabilities(const std::string& printer_ip, const PrinterCapabilities& caps);

    // Configuration
    void set_negotiation_config(const NegotiationConfig& config);
    const NegotiationConfig& get_config() const;

    // Fallback protocols
    void set_fallback_order(const std::vector<ProtocolType>& order);
    std::vector<ProtocolType> get_fallback_order() const;

private:
    ProtocolNegotiator() = default;

    NegotiationConfig config_;
    std::map<std::string, PrinterCapabilities> printer_capabilities_;
    std::vector<ProtocolType> fallback_order_ = {
        ProtocolType::HTTPS,
        ProtocolType::WEBSOCKET_SECURE,
        ProtocolType::HTTP,
        ProtocolType::WEBSOCKET,
        ProtocolType::MQTT_SECURE,
        ProtocolType::MQTT
    };
    mutable std::mutex capabilities_mutex_;

    // Negotiation scoring
    double calculate_protocol_score(ProtocolType protocol, const PrinterCapabilities& caps);
    std::chrono::milliseconds measure_latency(const std::string& host, int port, bool use_ssl);
    bool test_reliability(const std::string& host, int port, bool use_ssl);
    double estimate_bandwidth(const std::string& host, int port, bool use_ssl);
};

// Real-time printer monitoring
class RealTimeMonitor {
public:
    struct PrinterStatus {
        std::string printer_id;
        std::string state;          // idle, printing, paused, error, etc.
        double progress = 0.0;     // 0.0 to 1.0
        double bed_temp = 0.0;      // Bed temperature
        double nozzle_temp = 0.0;   // Nozzle temperature
        double target_bed_temp = 0.0;
        double target_nozzle_temp = 0.0;
        int layer_number = 0;
        int total_layers = 0;
        std::chrono::system_clock::time_point estimated_completion;
        std::string current_file;
        std::string error_message;
        std::map<std::string, std::string> additional_info;
        std::chrono::system_clock::time_point last_update;
    };

    struct MonitorConfig {
        std::chrono::milliseconds update_interval{1000};
        std::chrono::milliseconds connection_timeout{5000};
        bool enable_auto_reconnect = true;
        int max_reconnect_attempts = 5;
        bool enable_caching = true;
        std::chrono::seconds cache_ttl{300};
    };

    static RealTimeMonitor& instance();

    // Monitor management
    bool start_monitoring(const std::string& printer_id, const ProtocolNegotiation& protocol, const MonitorConfig& config = MonitorConfig{});
    void stop_monitoring(const std::string& printer_id);
    bool is_monitoring(const std::string& printer_id) const;

    // Status retrieval
    PrinterStatus get_status(const std::string& printer_id);
    std::vector<std::string> get_monitored_printers() const;

    // Event handling
    using StatusCallback = std::function<void(const PrinterStatus&)>;
    using ErrorCallback = std::function<void(const std::string&, const std::string&)>;

    void set_status_callback(const std::string& printer_id, StatusCallback callback);
    void set_error_callback(const std::string& printer_id, ErrorCallback callback);

    // Configuration
    void set_default_config(const MonitorConfig& config);
    void reconfigure_printer(const std::string& printer_id, const MonitorConfig& config);

private:
    RealTimeMonitor() = default;
    ~RealTimeMonitor();

    struct MonitorData {
        std::string printer_id;
        ProtocolNegotiation protocol;
        MonitorConfig config;
        PrinterStatus current_status;
        StatusCallback status_callback;
        ErrorCallback error_callback;

        // Connection state
        std::unique_ptr<MqttClient> mqtt_client;
        std::unique_ptr<WebSocketClient> ws_client;
        std::atomic<bool> running_{false};
        std::atomic<bool> connected_{false};

        // Monitoring thread
        std::thread monitor_thread_;
        std::chrono::system_clock::time_point last_update;

        // Retry logic
        int reconnect_attempts = 0;
        std::chrono::system_clock::time_point last_reconnect_attempt;
    };

    std::map<std::string, std::unique_ptr<MonitorData>> monitors_;
    mutable std::mutex monitors_mutex_;

    // Background monitoring
    void monitoring_worker(MonitorData& monitor);
    void setup_protocol_connection(MonitorData& monitor);
    void start_real_time_updates(MonitorData& monitor);
    void handle_status_update(MonitorData& monitor, const std::string& status_data);
    void handle_connection_error(MonitorData& monitor, const std::string& error);
    void attempt_reconnection(MonitorData& monitor);
};

// Message broker for inter-component communication
class MessageBroker {
public:
    struct Message {
        std::string topic;
        std::string payload;
        std::map<std::string, std::string> headers;
        std::chrono::system_clock::time_point timestamp;
        std::string source_id;
        int priority = 0;
    };

    struct Subscription {
        std::string topic_pattern;
        std::function<void(const Message&)> callback;
        bool active = true;
        std::chrono::system_clock::time_point subscribed_at;
    };

    static MessageBroker& instance();

    // Publishing
    void publish(const std::string& topic, const std::string& payload);
    void publish(const std::string& topic, const std::string& payload, const std::map<std::string, std::string>& headers);
    void publish(const Message& message);

    // Subscriptions
    std::string subscribe(const std::string& topic_pattern, std::function<void(const Message&)> callback);
    void unsubscribe(const std::string& subscription_id);
    void unsubscribe_topic(const std::string& topic_pattern);

    // Query
    std::vector<Message> get_messages(const std::string& topic_pattern, const std::chrono::system_clock::time_point& since);
    std::vector<std::string> get_topics() const;

    // Configuration
    void enable_persistence(bool enable);
    void set_max_history_size(size_t size);
    void set_max_history_age(std::chrono::seconds age);

private:
    MessageBroker() = default;

    std::vector<Message> message_history_;
    std::map<std::string, Subscription> subscriptions_;
    mutable std::mutex broker_mutex_;

    bool persistence_enabled_ = false;
    size_t max_history_size_ = 1000;
    std::chrono::seconds max_history_age_{3600};

    // Message matching
    bool topic_matches(const std::string& topic, const std::string& pattern);
    void deliver_message(const Message& message);
    void cleanup_old_messages();
};

} // namespace turbo_snail::protocols