#pragma once

#include "../mako_interface.hpp"
#include "../../core/geometry/geometry_types.hpp"
#include <string>
#include <functional>
#include <unordered_map>
#include <vector>
#include <memory>

namespace mako {
namespace ui {
namespace web {

// Web-based interface for browser access
class MakoWebInterface {
public:
    // Web server configuration
    struct WebConfig {
        int port = 8080;
        std::string host = "localhost";
        bool enable_ssl = false;
        std::string ssl_cert_path = "";
        std::string ssl_key_path = "";
        
        // CORS and security
        std::vector<std::string> allowed_origins = {"http://localhost:3000"};
        bool enable_cors = true;
        bool require_authentication = false;
        std::string api_key = "";
        
        // Performance settings
        int max_concurrent_users = 10;
        int max_upload_size_mb = 100;
        double websocket_timeout = 30.0; // seconds
        
        // Feature flags
        bool enable_real_time_updates = true;
        bool enable_3d_preview = true;
        bool enable_ai_controls = true;
        bool enable_file_upload = true;
    };
    
    // REST API endpoints
    struct APIEndpoints {
        // Model management
        std::string upload_model = "/api/v1/model/upload";
        std::string get_model_info = "/api/v1/model/info";
        std::string delete_model = "/api/v1/model/delete";
        
        // Slicing operations  
        std::string start_slicing = "/api/v1/slice/start";
        std::string get_slice_progress = "/api/v1/slice/progress";
        std::string download_gcode = "/api/v1/slice/download";
        
        // AI optimization
        std::string optimize_genetic = "/api/v1/ai/genetic/optimize";
        std::string predict_neural = "/api/v1/ai/neural/predict";
        std::string train_rl = "/api/v1/ai/rl/train";
        std::string get_ai_status = "/api/v1/ai/status";
        
        // Configuration
        std::string get_settings = "/api/v1/config/get";
        std::string update_settings = "/api/v1/config/update";
        std::string get_materials = "/api/v1/materials/list";
        std::string get_presets = "/api/v1/presets/list";
        
        // Real-time WebSocket
        std::string websocket = "/ws";
    };
    
    // WebSocket message types for real-time communication
    enum class MessageType {
        // Client to server
        SUBSCRIBE_UPDATES,
        UNSUBSCRIBE_UPDATES,
        REQUEST_STATUS,
        UPDATE_SETTINGS,
        CONTROL_OPTIMIZATION,
        
        // Server to client
        SLICE_PROGRESS_UPDATE,
        AI_OPTIMIZATION_RESULT,
        NEURAL_PREDICTION_UPDATE,
        CRITICAL_ZONES_DETECTED,
        QUALITY_METRICS_UPDATE,
        ERROR_NOTIFICATION,
        STATUS_UPDATE
    };
    
    // JSON message structure for WebSocket communication
    struct WebSocketMessage {
        MessageType type;
        std::string session_id;
        int64_t timestamp;
        std::unordered_map<std::string, std::string> data;
        
        std::string to_json() const;
        static WebSocketMessage from_json(const std::string& json_str);
    };
    
    // Constructor and lifecycle
    MakoWebInterface(const WebConfig& config = WebConfig{});
    ~MakoWebInterface();
    
    // Server management
    bool start_server();
    void stop_server();
    bool is_running() const;
    
    // Configuration
    void update_config(const WebConfig& new_config);
    WebConfig get_config() const;
    
    // Session management
    std::string create_session();
    bool validate_session(const std::string& session_id);
    void close_session(const std::string& session_id);
    std::vector<std::string> get_active_sessions();
    
    // File upload and management
    struct UploadResult {
        bool success = false;
        std::string file_id;
        std::string filename;
        size_t file_size = 0;
        std::string error_message;
        geometry::Mesh loaded_mesh;
    };
    
    UploadResult handle_file_upload(const std::string& session_id,
                                  const std::vector<uint8_t>& file_data,
                                  const std::string& filename);
    
    // Real-time updates and notifications
    void broadcast_slice_progress(const std::string& session_id,
                                double progress, 
                                const std::string& status);
    
    void send_ai_optimization_result(const std::string& session_id,
                                   const ai::GeneticOptimizer::OptimizationResult& result);
    
    void send_neural_prediction(const std::string& session_id,
                              const ai::neural::PredictionResult& prediction);
    
    void send_critical_zones_update(const std::string& session_id,
                                  const std::vector<algorithms::CriticalZone>& zones);
    
    // API request handlers
    std::string handle_get_model_info(const std::string& session_id, const std::string& model_id);
    std::string handle_start_slicing(const std::string& session_id, const std::string& request_json);
    std::string handle_genetic_optimization(const std::string& session_id, const std::string& config_json);
    std::string handle_neural_prediction(const std::string& session_id, const std::string& request_json);
    std::string handle_get_settings(const std::string& session_id);
    std::string handle_update_settings(const std::string& session_id, const std::string& settings_json);
    
    // Static file serving
    void serve_static_files(const std::string& web_root_path);
    void set_custom_error_pages(const std::unordered_map<int, std::string>& error_pages);
    
    // Security and authentication
    bool authenticate_request(const std::string& api_key);
    void enable_rate_limiting(int requests_per_minute = 60);
    void configure_cors_settings(const std::vector<std::string>& allowed_origins);
    
    // Analytics and monitoring
    struct UsageStats {
        int total_requests = 0;
        int active_sessions = 0;
        int models_uploaded = 0;
        int slicing_jobs_completed = 0;
        int ai_optimizations_run = 0;
        double average_response_time_ms = 0.0;
        std::string last_activity_time;
    };
    
    UsageStats get_usage_statistics() const;
    void enable_request_logging(const std::string& log_file_path);
    
private:
    class Impl; // PIMPL for web server implementation
    std::unique_ptr<Impl> pimpl_;
    
    WebConfig config_;
    APIEndpoints endpoints_;
    
    // Session management
    std::unordered_map<std::string, std::unique_ptr<MakoInterface>> session_interfaces_;
    std::unordered_map<std::string, int64_t> session_timestamps_;
    
    // Request handlers
    void setup_route_handlers();
    void setup_websocket_handlers();
    void setup_middleware();
    
    // WebSocket connection management
    void handle_websocket_connection(const std::string& session_id);
    void handle_websocket_message(const std::string& session_id, const WebSocketMessage& message);
    void cleanup_inactive_sessions();
    
    // JSON utilities
    std::string serialize_optimization_result(const ai::GeneticOptimizer::OptimizationResult& result);
    std::string serialize_prediction_result(const ai::neural::PredictionResult& prediction);
    std::string serialize_critical_zones(const std::vector<algorithms::CriticalZone>& zones);
    
    // Error handling
    std::string create_error_response(int status_code, const std::string& message);
    void log_request_error(const std::string& endpoint, const std::string& error);
};

// React-style frontend component system
namespace frontend {
    
    // Main React application structure
    class ReactApp {
    public:
        struct ComponentConfig {
            bool enable_3d_viewer = true;
            bool enable_ai_panel = true;
            bool enable_real_time_updates = true;
            bool enable_advanced_settings = false;
            UITheme default_theme = UITheme::DARK_PROFESSIONAL;
        };
        
        static std::string generate_app_html(const ComponentConfig& config = ComponentConfig{});
        static std::string generate_app_css(UITheme theme = UITheme::DARK_PROFESSIONAL);
        static std::string generate_app_js();
        
    private:
        static std::string generate_header_component();
        static std::string generate_model_viewer_component();
        static std::string generate_ai_control_panel_component();
        static std::string generate_settings_panel_component();
        static std::string generate_progress_monitor_component();
    };
    
    // Individual React components
    class Components {
    public:
        // 3D model viewer with WebGL
        static std::string model_viewer_component();
        static std::string model_viewer_controls();
        
        // AI control panels
        static std::string genetic_algorithm_panel();
        static std::string neural_network_panel();
        static std::string reinforcement_learning_panel();
        
        // Real-time monitoring
        static std::string progress_tracker_component();
        static std::string quality_metrics_display();
        static std::string critical_zones_overlay();
        
        // Settings and configuration
        static std::string material_selector_component();
        static std::string printer_config_panel();
        static std::string export_settings_dialog();
        
        // Utility components
        static std::string file_upload_dropzone();
        static std::string notification_system();
        static std::string theme_selector();
    };
    
    // WebGL 3D visualization engine
    class WebGLRenderer {
    public:
        static std::string generate_vertex_shader();
        static std::string generate_fragment_shader();
        static std::string generate_model_loader_js();
        static std::string generate_camera_controls_js();
        static std::string generate_lighting_system_js();
        
        // Specialized renderers
        static std::string generate_toolpath_renderer();
        static std::string generate_critical_zone_renderer();
        static std::string generate_layer_analyzer_renderer();
    };
}

// Mobile-responsive design utilities
namespace mobile {
    
    class ResponsiveDesign {
    public:
        static std::string generate_mobile_css();
        static std::string generate_tablet_css();
        static std::string generate_touch_controls_js();
        
        // Progressive Web App (PWA) support
        static std::string generate_service_worker();
        static std::string generate_app_manifest();
        static std::string generate_offline_fallback();
    };
    
    // Touch-optimized controls
    class TouchInterface {
    public:
        static std::string generate_touch_model_controls();
        static std::string generate_swipe_gesture_handler();
        static std::string generate_pinch_zoom_controls();
        static std::string generate_mobile_ai_panel();
    };
}

// Advanced web features
namespace advanced {
    
    // WebRTC for real-time video streaming of print progress
    class WebRTCStreaming {
    public:
        static std::string generate_webrtc_client();
        static std::string setup_peer_connection();
        static void enable_print_monitoring_stream();
    };
    
    // Web Workers for heavy computations
    class WebWorkers {
    public:
        static std::string generate_slicing_worker();
        static std::string generate_ai_computation_worker();
        static std::string generate_file_processing_worker();
    };
    
    // WebAssembly integration for high-performance computations
    class WebAssemblyIntegration {
    public:
        static void compile_core_algorithms_to_wasm();
        static std::string generate_wasm_loader();
        static void optimize_geometry_calculations();
    };
}

// Cloud integration and deployment
namespace cloud {
    
    class CloudDeployment {
    public:
        struct CloudConfig {
            std::string provider = "aws"; // aws, gcp, azure
            std::string region = "us-east-1";
            bool enable_auto_scaling = true;
            int min_instances = 1;
            int max_instances = 10;
            bool enable_load_balancer = true;
        };
        
        static std::string generate_docker_file();
        static std::string generate_kubernetes_config();
        static std::string generate_terraform_config(const CloudConfig& config);
        
        // CI/CD pipeline
        static std::string generate_github_actions();
        static std::string generate_deployment_scripts();
    };
    
    // Database integration for user data and models
    class DatabaseIntegration {
    public:
        static std::string setup_postgresql_schema();
        static std::string setup_redis_cache();
        static std::string generate_migration_scripts();
    };
}

} // namespace web
} // namespace ui
} // namespace mako