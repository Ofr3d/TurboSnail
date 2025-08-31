#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../ai/optimization/genetic_optimizer.hpp"
#include "../ai/neural/path_predictor.hpp"
#include "../ai/learning/reinforcement_optimizer.hpp"
#include "../algorithms/critical_zones/zone_detector.hpp"
#include <memory>
#include <functional>
#include <vector>
#include <string>

namespace mako {
namespace ui {

// UI Theme and styling
enum class UITheme {
    DARK_PROFESSIONAL,     // Dark theme for pro users
    LIGHT_CLEAN,          // Clean light theme
    HIGH_CONTRAST,        // Accessibility theme
    CYBERPUNK,            // Futuristic AI theme
    RETRO_TERMINAL        // Terminal-style theme
};

// Optimization mode presets
enum class OptimizationMode {
    SPEED_DEMON,          // Maximum speed optimization
    QUALITY_PERFECTIONIST,// Best possible surface quality
    STRENGTH_WARRIOR,     // Maximum structural strength
    BALANCED_GENIUS,      // AI-balanced multi-objective
    CUSTOM_AI,            // User-defined AI parameters
    REAL_TIME_ADAPTIVE    // Live RL optimization
};

// User experience levels
enum class ExperienceLevel {
    BEGINNER,            // Simple interface, smart defaults
    INTERMEDIATE,        // Moderate control, guided optimization
    EXPERT,              // Full control, advanced features
    AI_RESEARCHER        // All AI parameters exposed
};

// Real-time feedback types
enum class FeedbackType {
    PRINT_PROGRESS,      // Current printing status
    AI_OPTIMIZATION,     // AI is optimizing parameters
    QUALITY_PREDICTION,  // Neural network quality forecast
    STRENGTH_ANALYSIS,   // Critical zone strength assessment
    PERFORMANCE_METRICS, // Speed/quality/strength scores
    FAILURE_WARNING      // Potential failure detected
};

// Interactive 3D visualization modes
enum class VisualizationMode {
    MODEL_PREVIEW,       // Standard 3D model view
    LAYER_ANALYSIS,      // Layer-by-layer breakdown
    TOOLPATH_PREVIEW,    // Optimized path visualization
    CRITICAL_ZONES,      // Heat map of critical areas
    AI_CONFIDENCE,       // Neural network confidence map
    STRENGTH_ANALYSIS,   // Stress/weakness visualization
    SUPPORT_OPTIMIZATION,// Support structure analysis
    REAL_TIME_SIMULATION // Live printing simulation
};

// Advanced AI interface components
struct AIControlPanel {
    // Genetic Algorithm Controls
    struct GeneticControls {
        bool enable_genetic_optimization = true;
        int population_size = 100;
        int max_generations = 50;
        double mutation_rate = 0.1;
        double crossover_rate = 0.8;
        
        // Multi-objective weights (sliders)
        double speed_weight = 0.3;
        double quality_weight = 0.3;
        double strength_weight = 0.2;
        double material_weight = 0.2;
        
        bool show_pareto_front = true;
        bool enable_batch_optimization = false;
    } genetic;
    
    // Neural Network Controls
    struct NeuralControls {
        bool enable_path_prediction = true;
        std::string model_type = "transformer"; // transformer, lstm, hybrid
        bool use_material_specific_model = true;
        double confidence_threshold = 0.7;
        
        // Real-time prediction settings
        bool enable_real_time_prediction = true;
        bool show_uncertainty_bands = true;
        bool enable_failure_detection = true;
        bool use_model_ensemble = false;
    } neural;
    
    // Reinforcement Learning Controls  
    struct RLControls {
        bool enable_rl_optimization = false; // Advanced feature
        double exploration_rate = 0.1;
        bool enable_online_learning = true;
        bool use_expert_demonstrations = true;
        
        // Real-time adaptation
        bool enable_live_adaptation = false;
        double adaptation_aggressiveness = 0.5; // 0-1 scale
        bool show_action_reasoning = true;
    } reinforcement;
};

// Main application interface
class MakoInterface {
public:
    // Core interface configuration
    struct InterfaceConfig {
        UITheme theme = UITheme::DARK_PROFESSIONAL;
        ExperienceLevel user_level = ExperienceLevel::INTERMEDIATE;
        
        // Window and layout settings
        int window_width = 1400;
        int window_height = 900;
        bool enable_dark_mode = true;
        bool enable_animations = true;
        
        // Performance settings
        int max_fps = 60;
        bool enable_gpu_acceleration = true;
        bool enable_multi_threading = true;
        
        // AI visualization settings
        bool show_ai_insights = true;
        bool enable_real_time_feedback = true;
        double update_frequency = 30.0; // Hz
        
        // Advanced features
        bool enable_expert_mode = false;
        bool show_performance_metrics = true;
        bool enable_telemetry = false; // User consent required
    };
    
    // Callback function types for user interaction
    using ModelLoadCallback = std::function<void(const std::string& filename)>;
    using SlicingProgressCallback = std::function<void(double progress, const std::string& status)>;
    using AIOptimizationCallback = std::function<void(const ai::GeneticOptimizer::OptimizationResult&)>;
    using QualityPredictionCallback = std::function<void(const ai::neural::PredictionResult&)>;
    using CriticalZoneCallback = std::function<void(const std::vector<algorithms::CriticalZone>&)>;
    
    // Constructor and initialization
    MakoInterface(const InterfaceConfig& config = InterfaceConfig{});
    ~MakoInterface();
    
    // Main application lifecycle
    bool initialize();
    void run(); // Main UI loop
    void shutdown();
    
    // Model and file operations
    void load_model(const std::string& filename);
    void save_gcode(const std::string& filename);
    void import_settings(const std::string& config_file);
    void export_settings(const std::string& config_file);
    
    // AI optimization interface
    void start_genetic_optimization(const ai::GeneticOptimizer::OptimizationConfig& config);
    void enable_neural_prediction(const ai::neural::PathPredictor::ModelConfig& config);
    void activate_reinforcement_learning(const ai::learning::ReinforcementOptimizer::RLConfig& config);
    
    // Real-time feedback and monitoring
    void update_slicing_progress(double progress, const std::string& status);
    void display_ai_insights(const std::string& insight_text);
    void show_quality_prediction(const ai::neural::PredictionResult& prediction);
    void highlight_critical_zones(const std::vector<algorithms::CriticalZone>& zones);
    
    // Interactive 3D visualization
    void set_visualization_mode(VisualizationMode mode);
    void rotate_model(double x_angle, double y_angle, double z_angle);
    void zoom_to_fit();
    void focus_on_layer(int layer_number);
    void animate_toolpath(bool enable = true);
    
    // User experience customization
    void set_experience_level(ExperienceLevel level);
    void apply_theme(UITheme theme);
    void toggle_expert_mode(bool enable);
    void customize_ai_panel(const AIControlPanel& panel_config);
    
    // Performance monitoring and debugging
    void show_performance_overlay(bool enable);
    void enable_profiling_mode(bool enable);
    void export_performance_report(const std::string& filename);
    
    // Callback registration
    void set_model_load_callback(ModelLoadCallback callback);
    void set_slicing_progress_callback(SlicingProgressCallback callback);
    void set_ai_optimization_callback(AIOptimizationCallback callback);
    void set_quality_prediction_callback(QualityPredictionCallback callback);
    void set_critical_zone_callback(CriticalZoneCallback callback);
    
private:
    class Impl; // PIMPL for UI framework implementation
    std::unique_ptr<Impl> pimpl_;
    
    InterfaceConfig config_;
    AIControlPanel ai_panel_;
    
    // Internal state management
    geometry::Mesh current_model_;
    std::vector<algorithms::CriticalZone> detected_zones_;
    ai::neural::PredictionResult latest_prediction_;
    
    // UI component managers
    void initialize_main_window();
    void setup_menu_system();
    void create_ai_control_panel();
    void setup_3d_viewport();
    void initialize_real_time_feedback();
    
    // Event handlers
    void handle_model_load();
    void handle_slice_button_click();
    void handle_ai_optimization_start();
    void handle_settings_change();
    void handle_visualization_mode_change();
    
    // Real-time update systems
    void update_ai_visualization();
    void refresh_performance_metrics();
    void update_critical_zone_overlay();
    void animate_toolpath_preview();
    
    // Theme and styling
    void apply_theme_colors();
    void update_font_settings();
    void setup_animations();
    void configure_accessibility_features();
};

// Specialized UI panels and dialogs
namespace panels {
    
    // Advanced AI configuration dialog
    class AIConfigurationDialog {
    public:
        AIConfigurationDialog(MakoInterface* parent);
        
        void show_genetic_algorithm_settings();
        void show_neural_network_settings();
        void show_reinforcement_learning_settings();
        
        AIControlPanel get_configuration() const;
        void set_configuration(const AIControlPanel& config);
        
    private:
        void create_genetic_controls();
        void create_neural_controls();
        void create_rl_controls();
        void setup_real_time_preview();
    };
    
    // Material and printer configuration
    class MaterialSetupPanel {
    public:
        MaterialSetupPanel(MakoInterface* parent);
        
        void load_material_profile(const std::string& material_name);
        void save_custom_profile(const std::string& profile_name);
        void configure_printer_settings();
        
        void show_temperature_curve_editor();
        void show_retraction_optimizer();
        void show_cooling_strategy_panel();
        
    private:
        std::vector<std::string> available_materials_;
        std::string current_material_;
    };
    
    // Real-time monitoring dashboard
    class MonitoringDashboard {
    public:
        MonitoringDashboard(MakoInterface* parent);
        
        void update_print_progress(double progress);
        void update_ai_status(const std::string& status);
        void update_quality_metrics(const ai::neural::PredictionResult& prediction);
        void update_performance_graph();
        
        void show_live_quality_feed();
        void show_failure_risk_alerts();
        void show_optimization_recommendations();
        
    private:
        void setup_real_time_charts();
        void configure_alert_system();
        void initialize_performance_tracking();
    };
    
    // 3D visualization and analysis tools
    class VisualizationTools {
    public:
        VisualizationTools(MakoInterface* parent);
        
        void render_model_with_zones(const geometry::Mesh& model,
                                   const std::vector<algorithms::CriticalZone>& zones);
        
        void animate_toolpath_preview(const geometry::ToolPath& toolpath);
        void show_layer_analysis(int layer_number);
        void display_strength_heatmap();
        void show_support_optimization_preview();
        
        void enable_real_time_simulation(bool enable);
        void configure_rendering_quality(int quality_level);
        
    private:
        void setup_3d_renderer();
        void initialize_shader_programs();
        void configure_lighting_and_materials();
        void setup_post_processing_effects();
    };
}

// Utility functions for UI development
namespace ui_utils {
    
    // Color schemes and theming
    struct ColorScheme {
        uint32_t background_color;
        uint32_t text_color;
        uint32_t accent_color;
        uint32_t warning_color;
        uint32_t success_color;
        uint32_t ai_highlight_color;
    };
    
    ColorScheme get_theme_colors(UITheme theme);
    void apply_accessibility_features(const InterfaceConfig& config);
    
    // Performance utilities
    void optimize_ui_rendering();
    void enable_hardware_acceleration();
    double get_ui_framerate();
    
    // User experience helpers
    std::string format_optimization_result(const ai::GeneticOptimizer::OptimizationResult& result);
    std::string format_prediction_confidence(const ai::neural::PredictionResult& prediction);
    std::string explain_critical_zone(const algorithms::CriticalZone& zone);
    
    // File and data management
    bool save_ui_settings(const InterfaceConfig& config, const std::string& filename);
    bool load_ui_settings(InterfaceConfig& config, const std::string& filename);
    void export_session_data(const std::string& filename);
}

} // namespace ui
} // namespace mako