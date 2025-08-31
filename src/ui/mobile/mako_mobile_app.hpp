#pragma once

#include "../mako_interface.hpp"
#include "../../ai/optimization/genetic_optimizer.hpp"
#include "../../ai/neural/path_predictor.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace mako {
namespace ui {
namespace mobile {

// Cross-platform mobile application using React Native
class MakoMobileApp {
public:
    // Mobile platform targeting
    enum class Platform {
        IOS,
        ANDROID,
        UNIVERSAL // Both iOS and Android
    };
    
    // Mobile-specific configuration
    struct MobileConfig {
        Platform target_platform = Platform::UNIVERSAL;
        
        // Performance settings optimized for mobile
        bool enable_gpu_acceleration = true;
        bool enable_background_processing = false; // Battery optimization
        int max_concurrent_operations = 2; // Limit for mobile CPUs
        
        // UI adaptation for mobile
        bool enable_dark_mode = true;
        bool enable_haptic_feedback = true;
        bool enable_push_notifications = true;
        bool use_native_camera = true; // For model scanning
        
        // Connectivity and sync
        bool enable_cloud_sync = true;
        bool enable_offline_mode = true;
        bool auto_sync_settings = true;
        std::string cloud_endpoint = "https://api.makoslicer.com";
        
        // Battery and resource optimization
        bool enable_battery_optimization = true;
        bool reduce_animations_on_low_battery = true;
        bool pause_ai_on_background = true;
        double background_sync_interval = 300.0; // 5 minutes
    };
    
    // Mobile-optimized AI features
    struct MobileAIFeatures {
        // Simplified AI controls for mobile UI
        bool enable_one_tap_optimization = true;
        bool enable_smart_presets = true;
        bool enable_voice_commands = false; // Premium feature
        
        // Mobile-specific AI capabilities
        bool enable_camera_model_capture = true; // Use phone camera to capture models
        bool enable_ar_preview = false; // AR preview of printed result
        bool enable_real_time_quality_assessment = true;
        
        // Simplified neural network features
        bool use_mobile_optimized_models = true;
        bool enable_edge_computing = true; // On-device inference
        bool fallback_to_cloud = true; // When local compute insufficient
        
        // Battery-conscious AI
        double max_ai_processing_time = 30.0; // seconds
        bool pause_ai_on_low_battery = true;
        int battery_threshold_percentage = 20;
    };
    
    // Mobile user interface components
    enum class MobileScreen {
        SPLASH_SCREEN,
        HOME_DASHBOARD,
        MODEL_LIBRARY,
        CAMERA_CAPTURE,
        AI_OPTIMIZATION,
        PRINT_MONITORING,
        SETTINGS,
        CLOUD_SYNC,
        HELP_TUTORIAL
    };
    
    // Touch gesture support
    enum class TouchGesture {
        TAP,                    // Single tap
        DOUBLE_TAP,            // Double tap
        LONG_PRESS,            // Long press and hold
        SWIPE_LEFT,            // Swipe gestures
        SWIPE_RIGHT,
        SWIPE_UP,
        SWIPE_DOWN,
        PINCH_ZOOM_IN,         // Pinch to zoom
        PINCH_ZOOM_OUT,
        ROTATE_CLOCKWISE,      // Rotation gestures
        ROTATE_COUNTER_CLOCKWISE,
        PAN                    // Pan/drag gesture
    };
    
    // Mobile notification types
    enum class NotificationType {
        SLICING_COMPLETE,
        AI_OPTIMIZATION_READY,
        QUALITY_WARNING,
        SYNC_COMPLETE,
        LOW_BATTERY_WARNING,
        PRINT_FAILURE_DETECTED,
        UPDATE_AVAILABLE,
        BACKUP_REMINDER
    };
    
    // Constructor and lifecycle
    MakoMobileApp(const MobileConfig& config = MobileConfig{});
    ~MakoMobileApp();
    
    // Application lifecycle management
    bool initialize();
    void launch();
    void suspend(); // App goes to background
    void resume();  // App returns to foreground
    void terminate();
    
    // Screen navigation and management
    void navigate_to_screen(MobileScreen screen);
    void push_screen(MobileScreen screen);
    void pop_screen();
    void set_root_screen(MobileScreen screen);
    
    // Model management optimized for mobile
    struct MobileModelInfo {
        std::string model_id;
        std::string filename;
        size_t file_size;
        bool is_cached_locally;
        bool needs_cloud_sync;
        std::string thumbnail_path;
        int64_t last_modified;
    };
    
    std::vector<MobileModelInfo> get_model_library();
    bool load_model_from_file(const std::string& file_path);
    bool load_model_from_camera(); // Use camera to scan 3D model
    bool download_model_from_cloud(const std::string& model_id);
    void delete_local_model(const std::string& model_id);
    
    // Mobile-optimized AI interface
    struct QuickOptimizationPreset {
        std::string name;
        std::string description;
        std::string icon_name;
        ai::GeneticOptimizer::OptimizationConfig genetic_config;
        ai::neural::PathPredictor::ModelConfig neural_config;
        bool is_premium_feature = false;
    };
    
    std::vector<QuickOptimizationPreset> get_optimization_presets();
    void apply_quick_preset(const std::string& preset_name);
    void start_one_tap_optimization(); // Intelligent automatic optimization
    
    // Touch gesture handling
    using GestureCallback = std::function<void(TouchGesture, double x, double y)>;
    void register_gesture_handler(TouchGesture gesture, GestureCallback callback);
    void enable_gesture_recognition(bool enable);
    
    // Camera and AR features
    struct CameraConfig {
        int resolution_width = 1920;
        int resolution_height = 1080;
        bool enable_flash = false;
        bool enable_autofocus = true;
        bool enable_image_stabilization = true;
    };
    
    bool initialize_camera(const CameraConfig& config);
    std::vector<uint8_t> capture_model_photo();
    geometry::Mesh reconstruct_model_from_photos(const std::vector<std::vector<uint8_t>>& photos);
    
    // AR preview functionality (requires ARCore/ARKit)
    bool enable_ar_preview(const geometry::Mesh& model);
    void update_ar_preview(const geometry::ToolPath& optimized_path);
    void disable_ar_preview();
    
    // Real-time print monitoring
    struct PrintMonitoringConfig {
        std::string printer_ip_address;
        int printer_port = 80;
        std::string api_key;
        double update_interval = 5.0; // seconds
        bool enable_failure_detection = true;
        bool enable_quality_monitoring = true;
    };
    
    bool connect_to_printer(const PrintMonitoringConfig& config);
    void start_print_monitoring();
    void stop_print_monitoring();
    
    struct PrintStatus {
        double progress_percentage;
        std::string current_layer;
        std::string estimated_time_remaining;
        double nozzle_temperature;
        double bed_temperature;
        bool is_printing;
        std::vector<std::string> active_alerts;
    };
    
    PrintStatus get_current_print_status();
    
    // Push notifications
    void register_for_push_notifications();
    void send_local_notification(NotificationType type, const std::string& message);
    void schedule_notification(NotificationType type, const std::string& message, int64_t timestamp);
    
    // Cloud synchronization
    struct CloudSyncStatus {
        bool is_connected;
        bool is_syncing;
        int models_pending_upload;
        int settings_pending_sync;
        std::string last_sync_time;
        double upload_progress; // 0.0-1.0
    };
    
    CloudSyncStatus get_sync_status();
    void force_sync_now();
    void enable_auto_sync(bool enable);
    
    // Settings and preferences
    void update_mobile_config(const MobileConfig& new_config);
    MobileConfig get_mobile_config() const;
    void reset_to_defaults();
    
    // Analytics and crash reporting (privacy-conscious)
    void enable_anonymous_analytics(bool enable);
    void report_crash(const std::string& crash_info);
    void log_usage_event(const std::string& event_name);
    
private:
    class Impl; // PIMPL for React Native bridge implementation
    std::unique_ptr<Impl> pimpl_;
    
    MobileConfig config_;
    MobileAIFeatures ai_features_;
    
    // Internal state management
    MobileScreen current_screen_;
    geometry::Mesh current_model_;
    PrintStatus current_print_status_;
    CloudSyncStatus sync_status_;
    
    // Mobile-specific optimizations
    void optimize_for_battery_life();
    void reduce_memory_usage();
    void pause_background_processes();
    void resume_background_processes();
    
    // UI adaptation
    void adapt_ui_for_screen_size();
    void configure_haptic_feedback();
    void setup_accessibility_features();
    
    // Network and connectivity
    void handle_network_change();
    void switch_to_offline_mode();
    void switch_to_online_mode();
    
    // Security and privacy
    void encrypt_local_data();
    void secure_cloud_communications();
    void manage_user_permissions();
};

// React Native component system
namespace react_native {
    
    // Main App component
    class AppComponent {
    public:
        static std::string generate_app_tsx();
        static std::string generate_navigation_config();
        static std::string generate_theme_config();
        
    private:
        static std::string generate_splash_screen();
        static std::string generate_tab_navigation();
        static std::string generate_stack_navigation();
    };
    
    // Individual screen components
    class ScreenComponents {
    public:
        // Main screens
        static std::string generate_home_screen();
        static std::string generate_model_library_screen();
        static std::string generate_camera_capture_screen();
        static std::string generate_ai_optimization_screen();
        static std::string generate_print_monitoring_screen();
        static std::string generate_settings_screen();
        
        // Modal components
        static std::string generate_model_upload_modal();
        static std::string generate_optimization_results_modal();
        static std::string generate_print_alerts_modal();
    };
    
    // Reusable UI components
    class UIComponents {
    public:
        // Model visualization
        static std::string generate_3d_model_viewer();
        static std::string generate_layer_preview();
        static std::string generate_toolpath_animation();
        
        // AI controls
        static std::string generate_quick_preset_selector();
        static std::string generate_ai_progress_indicator();
        static std::string generate_optimization_results_display();
        
        // Monitoring components
        static std::string generate_print_progress_card();
        static std::string generate_temperature_monitor();
        static std::string generate_quality_metrics_display();
        
        // Utility components
        static std::string generate_file_picker();
        static std::string generate_loading_spinner();
        static std::string generate_error_boundary();
    };
    
    // Native module bridges
    class NativeBridges {
    public:
        // Bridge to C++ MakoSlicer core
        static std::string generate_mako_core_bridge();
        
        // Platform-specific bridges
        static std::string generate_ios_camera_bridge();
        static std::string generate_android_camera_bridge();
        static std::string generate_file_system_bridge();
        static std::string generate_networking_bridge();
        
        // Performance monitoring
        static std::string generate_performance_bridge();
        static std::string generate_memory_monitor_bridge();
    };
}

// iOS-specific implementation
namespace ios {
    
    class iOSSpecific {
    public:
        // iOS app configuration
        static std::string generate_info_plist();
        static std::string generate_entitlements();
        static std::string generate_podfile();
        
        // iOS native modules
        static std::string generate_camera_module_objc();
        static std::string generate_file_manager_objc();
        static std::string generate_push_notifications_objc();
        
        // App Store optimization
        static std::string generate_app_store_metadata();
        static std::string generate_app_review_guidelines_compliance();
    };
    
    // ARKit integration for iOS
    class ARKitIntegration {
    public:
        static std::string generate_arkit_session_manager();
        static std::string generate_3d_model_ar_renderer();
        static std::string generate_ar_ui_overlay();
    };
}

// Android-specific implementation  
namespace android {
    
    class AndroidSpecific {
    public:
        // Android app configuration
        static std::string generate_android_manifest();
        static std::string generate_gradle_config();
        static std::string generate_proguard_rules();
        
        // Android native modules
        static std::string generate_camera_module_java();
        static std::string generate_file_manager_java();
        static std::string generate_push_notifications_java();
        
        // Google Play optimization
        static std::string generate_play_store_metadata();
        static std::string generate_app_bundle_config();
    };
    
    // ARCore integration for Android
    class ARCoreIntegration {
    public:
        static std::string generate_arcore_session_manager();
        static std::string generate_3d_model_ar_renderer();
        static std::string generate_ar_permissions_handler();
    };
}

// Testing and quality assurance
namespace testing {
    
    class MobileTestSuite {
    public:
        // Unit tests
        static std::string generate_component_tests();
        static std::string generate_ai_integration_tests();
        static std::string generate_performance_tests();
        
        // Integration tests
        static std::string generate_camera_integration_tests();
        static std::string generate_cloud_sync_tests();
        static std::string generate_print_monitoring_tests();
        
        // UI tests
        static std::string generate_screenshot_tests();
        static std::string generate_accessibility_tests();
        static std::string generate_gesture_tests();
    };
    
    // Performance profiling
    class PerformanceProfiler {
    public:
        static void profile_ai_computation_time();
        static void profile_memory_usage();
        static void profile_battery_consumption();
        static void profile_network_usage();
        
        static std::string generate_performance_report();
    };
}

} // namespace mobile
} // namespace ui  
} // namespace mako