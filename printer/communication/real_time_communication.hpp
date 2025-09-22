#pragma once

#include "printer_interface.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <websocketpp/client.hpp>
#include <websocketpp/config/asio_client.hpp>

namespace turbo_snail {
namespace printer {
namespace communication {

// Enhanced real-time communication structures
struct RealTimeData {
    std::chrono::system_clock::time_point timestamp;
    std::string data_type;
    std::string data_format;
    std::vector<uint8_t> binary_data;
    std::string json_data;
    std::map<std::string, std::string> metadata;
    int priority;
    bool requires_acknowledgment;
    std::string message_id;
    std::chrono::system_clock::time_point expiration_time;
};

struct StreamingConfig {
    bool enabled;
    int stream_fps;
    int resolution_width;
    int resolution_height;
    int bitrate_kbps;
    std::string codec;
    bool audio_enabled;
    std::string audio_codec;
    bool supports_hardware_acceleration;
    std::map<std::string, std::string> stream_parameters;
    std::vector<std::string> supported_formats;
    std::string stream_url;
    std::string auth_token;
    int max_viewers;
    bool is_public;
};

struct BiDirectionalChannel {
    std::string channel_id;
    std::string channel_type;
    bool is_active;
    std::chrono::system_clock::time_point last_activity;
    std::map<std::string, std::string> channel_config;
    std::queue<RealTimeData> incoming_queue;
    std::queue<RealTimeData> outgoing_queue;
    std::function<void(const RealTimeData&)> data_callback;
    std::function<void(const std::string&)> error_callback;
    int max_queue_size;
    bool compression_enabled;
    std::string encryption_key;
    double latency_ms;
    int packet_loss_percent;
    double throughput_mbps;
};

struct RealTimeMetricsEnhanced {
    RealTimeMetrics base_metrics;
    double average_latency_ms;
    double max_latency_ms;
    double min_latency_ms;
    int total_packets_sent;
    int total_packets_received;
    int packets_lost;
    double packet_loss_rate;
    double jitter_ms;
    double throughput_mbps;
    int active_connections;
    int failed_connections;
    int reconnection_attempts;
    double connection_quality_score;
    std::vector<std::string> active_channels;
    std::map<std::string, double> channel_latencies;
    std::map<std::string, double> channel_throughputs;
    std::chrono::system_clock::time_point last_quality_check;
    std::vector<std::string> quality_issues;
    bool requires_attention;
};

struct CommunicationSession {
    std::string session_id;
    std::string printer_id;
    bool is_active;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point last_activity;
    std::map<std::string, BiDirectionalChannel> channels;
    RealTimeMetricsEnhanced metrics;
    std::string remote_address;
    int remote_port;
    std::string protocol_version;
    std::string authentication_token;
    std::vector<std::string> capabilities;
    std::map<std::string, std::string> session_parameters;
    bool encrypted;
    std::string encryption_method;
    int compression_level;
};

struct RealTimeCommand {
    std::string command_id;
    std::string command_type;
    std::string payload;
    std::map<std::string, std::string> parameters;
    int priority;
    std::chrono::system_clock::time_point timestamp;
    std::chrono::system_clock::time_point timeout;
    bool requires_response;
    std::string expected_response_format;
    std::function<void(const std::string&)> response_callback;
    std::function<void(const std::string&)> timeout_callback;
    int retry_count;
    int max_retries;
};

class RealTimeCommunicationManager {
public:
    RealTimeCommunicationManager();
    ~RealTimeCommunicationManager();

    // System initialization and configuration
    bool initialize();
    bool shutdown();
    bool is_initialized() const;

    // Session management
    std::string create_session(const std::string& printer_id, const ConnectionConfig& config);
    bool close_session(const std::string& session_id);
    bool is_session_active(const std::string& session_id) const;
    CommunicationSession get_session_info(const std::string& session_id) const;
    std::vector<std::string> get_active_sessions() const;

    // Bi-directional channel management
    std::string create_channel(const std::string& session_id, const std::string& channel_type,
                              const std::map<std::string, std::string>& config);
    bool close_channel(const std::string& session_id, const std::string& channel_id);
    bool send_data(const std::string& session_id, const std::string& channel_id,
                   const RealTimeData& data);
    bool receive_data(const std::string& session_id, const std::string& channel_id,
                      RealTimeData& data);
    bool is_channel_active(const std::string& session_id, const std::string& channel_id) const;

    // Real-time streaming
    bool enable_streaming(const std::string& session_id, const StreamingConfig& config);
    bool disable_streaming(const std::string& session_id);
    bool is_streaming_enabled(const std::string& session_id) const;
    std::string get_stream_url(const std::string& session_id) const;
    bool send_video_frame(const std::string& session_id, const std::vector<uint8_t>& frame_data);
    bool send_audio_data(const std::string& session_id, const std::vector<uint8_t>& audio_data);

    // Enhanced command execution
    std::string send_real_time_command(const std::string& session_id,
                                       const RealTimeCommand& command);
    bool cancel_command(const std::string& session_id, const std::string& command_id);
    bool is_command_pending(const std::string& session_id, const std::string& command_id) const;
    std::vector<RealTimeCommand> get_pending_commands(const std::string& session_id) const;

    // Quality monitoring and optimization
    RealTimeMetricsEnhanced get_session_metrics(const std::string& session_id) const;
    bool optimize_connection(const std::string& session_id);
    bool test_connection_quality(const std::string& session_id);
    std::vector<std::string> get_quality_recommendations(const std::string& session_id) const;
    bool enable_adaptive_quality(const std::string& session_id, bool enable);

    // Real-time data synchronization
    bool sync_data(const std::string& session_id, const std::string& data_type,
                   const std::string& data);
    bool request_data_sync(const std::string& session_id, const std::string& data_type);
    bool register_data_callback(const std::string& session_id, const std::string& data_type,
                               std::function<void(const std::string&)> callback);
    bool unregister_data_callback(const std::string& session_id, const std::string& data_type);

    // Event handling and notifications
    bool set_session_callback(const std::string& session_id,
                             std::function<void(const CommunicationSession&)> callback);
    bool set_channel_callback(const std::string& session_id, const std::string& channel_id,
                             std::function<void(const BiDirectionalChannel&)> callback);
    bool set_metrics_callback(const std::string& session_id,
                             std::function<void(const RealTimeMetricsEnhanced&)> callback);
    bool set_error_callback(const std::string& session_id,
                           std::function<void(const std::string&)> callback);

    // Security and authentication
    bool authenticate_session(const std::string& session_id, const std::string& token);
    bool encrypt_channel(const std::string& session_id, const std::string& channel_id,
                        const std::string& encryption_key);
    bool set_compression_level(const std::string& session_id, int level);
    bool validate_integrity(const std::string& session_id, const std::string& data_hash);

    // Performance monitoring
    double get_average_latency(const std::string& session_id) const;
    double get_throughput(const std::string& session_id) const;
    int get_packet_loss_rate(const std::string& session_id) const;
    bool is_connection_healthy(const std::string& session_id) const;

    // Configuration management
    bool update_session_config(const std::string& session_id,
                               const std::map<std::string, std::string>& config);
    std::map<std::string, std::string> get_session_config(const std::string& session_id) const;
    bool save_configuration(const std::string& filepath) const;
    bool load_configuration(const std::string& filepath);

    // Analytics and reporting
    std::map<std::string, double> get_usage_statistics() const;
    std::string generate_performance_report(const std::string& session_id) const;
    std::string generate_health_report(const std::string& session_id) const;
    double predict_connection_quality(const std::string& session_id) const;

    // Factory methods
    static std::unique_ptr<RealTimeCommunicationManager> create_websocket_manager();
    static std::unique_ptr<RealTimeCommunicationManager> create_tcp_manager();
    static std::unique_ptr<RealTimeCommunicationManager> create_udp_manager();
    static std::vector<std::string> get_supported_protocols();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Private helper methods
    void initialize_connection_pool();
    void start_background_tasks();
    void stop_background_tasks();
    bool validate_session_config(const std::map<std::string, std::string>& config) const;
    void update_session_metrics(const std::string& session_id);
    void monitor_connection_health();
    void optimize_performance();
    void handle_connection_errors(const std::string& session_id, const std::string& error);
    void process_command_queue();
    void process_data_queues();
    void manage_bandwidth_allocation();
    void implement_load_balancing();

    // WebSocket specific helpers
    bool setup_websocket_connection(const std::string& session_id);
    bool handle_websocket_message(const std::string& session_id, const std::string& message);
    bool send_websocket_message(const std::string& session_id, const std::string& message);
    void websocket_error_handler(const std::string& session_id, const std::string& error);

    // Quality optimization helpers
    double calculate_quality_score(const RealTimeMetricsEnhanced& metrics) const;
    bool adapt_quality_parameters(const std::string& session_id, double quality_score);
    bool optimize_streaming_parameters(const std::string& session_id);
    bool optimize_channel_parameters(const std::string& session_id, const std::string& channel_id);

    // Security helpers
    std::string generate_session_id() const;
    std::string encrypt_data(const std::string& data, const std::string& key) const;
    std::string decrypt_data(const std::string& encrypted_data, const std::string& key) const;
    std::string calculate_hash(const std::string& data) const;
    bool validate_session_token(const std::string& session_id, const std::string& token) const;

    // Background processing
    void metrics_collection_task();
    void connection_monitoring_task();
    void command_processing_task();
    void data_synchronization_task();
    void quality_optimization_task();
    void bandwidth_management_task();

    // Constants
    static constexpr int MAX_SESSIONS = 100;
    static constexpr int MAX_CHANNELS_PER_SESSION = 10;
    static constexpr int MAX_QUEUE_SIZE = 1000;
    static constexpr double MAX_LATENCY_MS = 1000.0;
    static constexpr double MAX_PACKET_LOSS_RATE = 0.1; // 10%
    static constexpr int QUALITY_CHECK_INTERVAL_MS = 5000;
    static constexpr int METRICS_COLLECTION_INTERVAL_MS = 1000;

    // Thread safety
    mutable std::mutex sessions_mutex_;
    mutable std::mutex metrics_mutex_;
    mutable std::mutex config_mutex_;
    std::atomic<bool> is_running_;
    std::atomic<bool> shutdown_requested_;

    // Background threads
    std::thread metrics_thread_;
    std::thread monitoring_thread_;
    std::thread command_thread_;
    std::thread sync_thread_;
    std::thread optimization_thread_;
    std::thread bandwidth_thread_;

    // Callbacks
    std::map<std::string, std::function<void(const CommunicationSession&)>> session_callbacks_;
    std::map<std::string, std::map<std::string, std::function<void(const BiDirectionalChannel&)>>> channel_callbacks_;
    std::map<std::string, std::function<void(const RealTimeMetricsEnhanced&)>> metrics_callbacks_;
    std::map<std::string, std::function<void(const std::string&)>> error_callbacks_;
};

// Enhanced printer interface with real-time capabilities
class EnhancedPrinterInterface : public PrinterInterface {
public:
    EnhancedPrinterInterface();
    ~EnhancedPrinterInterface();

    // Enhanced connection management
    bool connect_with_real_time(const ConnectionConfig& config, const StreamingConfig& stream_config);
    bool disconnect_gracefully();
    bool is_real_time_enabled() const;

    // Real-time data streaming
    bool enable_video_streaming(const StreamingConfig& config);
    bool enable_audio_streaming(const StreamingConfig& config);
    bool disable_video_streaming();
    bool disable_audio_streaming();
    bool is_video_streaming_enabled() const;
    bool is_audio_streaming_enabled() const;

    // Bi-directional communication
    std::string create_real_time_channel(const std::string& channel_type,
                                        const std::map<std::string, std::string>& config);
    bool send_real_time_data(const std::string& channel_id, const RealTimeData& data);
    bool receive_real_time_data(const std::string& channel_id, RealTimeData& data);
    bool close_real_time_channel(const std::string& channel_id);

    // Enhanced command execution
    std::string execute_real_time_command(const RealTimeCommand& command);
    bool cancel_real_time_command(const std::string& command_id);
    std::vector<RealTimeCommand> get_active_commands() const;

    // Real-time monitoring
    RealTimeMetricsEnhanced get_enhanced_metrics() const;
    bool start_real_time_monitoring(int update_interval_ms);
    bool stop_real_time_monitoring();
    bool is_real_time_monitoring_active() const;

    // Event handling
    bool set_real_time_callback(std::function<void(const RealTimeData&)> callback);
    bool set_enhanced_metrics_callback(std::function<void(const RealTimeMetricsEnhanced&)> callback);
    bool set_connection_quality_callback(std::function<void(double)> callback);

    // Quality optimization
    bool optimize_connection_quality();
    bool test_connection_performance();
    std::vector<std::string> get_optimization_suggestions() const;
    bool enable_adaptive_quality_control(bool enable);

    // Override base interface methods
    bool connect(const ConnectionConfig& config) override;
    bool disconnect() override;
    bool is_connected() const override;
    bool reconnect() override;
    PrinterCapabilities get_capabilities() const override;
    PrinterStatus get_status() const override;
    bool update_status() override;
    std::vector<std::string> get_errors() const override;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Private helpers
    void initialize_real_time_components();
    void start_real_time_processing();
    void stop_real_time_processing();
    bool establish_real_time_connection();
    void maintain_connection_quality();
    void process_incoming_data();
    void process_outgoing_data();
    void monitor_performance_metrics();

    // Real-time helpers
    void handle_video_frame(const std::vector<uint8_t>& frame_data);
    void handle_audio_data(const std::vector<uint8_t>& audio_data);
    void handle_real_time_command(const RealTimeCommand& command);
    void handle_quality_metrics(const RealTimeMetricsEnhanced& metrics);

    // Connection management
    bool negotiate_protocol_capabilities();
    bool setup_encryption_layer();
    bool setup_compression_layer();
    bool configure_quality_parameters();

    // Performance optimization
    void adapt_to_network_conditions();
    void optimize_buffer_sizes();
    void adjust_streaming_parameters();
    void implement_error_correction();

    // Constants
    static constexpr int MAX_REAL_TIME_CHANNELS = 8;
    static constexpr int REAL_TIME_UPDATE_INTERVAL_MS = 100;
    static constexpr int VIDEO_FRAME_RATE = 30;
    static constexpr int AUDIO_SAMPLE_RATE = 44100;
};

// Real-time communication factory
class RealTimeCommunicationFactory {
public:
    static std::unique_ptr<EnhancedPrinterInterface> create_bambu_real_time_interface();
    static std::unique_ptr<EnhancedPrinterInterface> create_prusa_real_time_interface();
    static std::unique_ptr<EnhancedPrinterInterface> create_klipper_real_time_interface();
    static std::unique_ptr<EnhancedPrinterInterface> create_custom_real_time_interface(const std::string& config);

    static std::vector<std::string> get_supported_real_time_printers();
    static bool supports_real_time_communication(const std::string& printer_type);
    static StreamingConfig get_default_streaming_config(const std::string& printer_type);
    static std::map<std::string, std::string> get_optimal_connection_params(const std::string& printer_type);
};

// Real-time analytics and optimization
class RealTimeAnalytics {
public:
    static double calculate_connection_quality_score(const RealTimeMetricsEnhanced& metrics);
    static std::vector<std::string> generate_optimization_recommendations(const RealTimeMetricsEnhanced& metrics);
    static double predict_optimal_streaming_bitrate(const RealTimeMetricsEnhanced& metrics);
    static std::map<std::string, double> calculate_network_characteristics(const RealTimeMetricsEnhanced& metrics);
    static bool detect_anomalies(const RealTimeMetricsEnhanced& metrics);
    static std::string generate_performance_summary(const RealTimeMetricsEnhanced& metrics);
    static double estimate_remaining_connection_lifetime(const RealTimeMetricsEnhanced& metrics);
    static std::vector<std::string> predict_potential_failures(const RealTimeMetricsEnhanced& metrics);
};

// Data synchronization and state management
class RealTimeDataSynchronizer {
public:
    static bool sync_printer_state(const std::string& session_id, const PrinterStatus& status);
    static bool sync_print_progress(const std::string& session_id, double progress);
    static bool sync_temperature_data(const std::string& session_id, const std::map<int, double>& temps);
    static bool sync_filament_status(const std::string& session_id, const std::map<int, bool>& filament_status);
    static bool request_full_state_sync(const std::string& session_id);
    static bool register_state_callback(const std::string& session_id, const std::string& state_type,
                                      std::function<void(const std::string&)> callback);
    static bool validate_state_consistency(const std::string& session_id, const std::string& expected_state);
};

} // namespace communication
} // namespace printer
} // namespace turbo_snail