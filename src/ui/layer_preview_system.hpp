#pragma once

#include "../core/gcode/gcode_macro_system.hpp"
#include "../core/geometry/geometry_types.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <chrono>

namespace mako {
namespace ui {

/**
 * @brief Layer-by-Layer Preview System with Interactive Slider
 * 
 * Provides visual preview of:
 * - Layer geometry and toolpaths
 * - Active macros and parameter changes
 * - Print progress simulation
 * - Interactive timeline navigation
 * - Real-time parameter visualization
 */
class LayerPreviewSystem {
public:
    /**
     * @brief Layer information for preview
     */
    struct LayerInfo {
        int layer_number;
        double z_height;
        double layer_height;
        std::chrono::seconds estimated_print_time;
        
        // Geometry information
        geometry::Polygon layer_outline;
        std::vector<geometry::Polyline> toolpaths;
        std::vector<geometry::Point2D> travel_moves;
        
        // Print parameters at this layer
        double temperature_hotend;
        double temperature_bed;
        double print_speed;
        double flow_rate;
        double fan_speed;
        
        // Macro information
        std::vector<std::string> active_macros;
        std::vector<std::string> parameter_changes;
        std::string custom_gcode;
        
        // Statistics
        double layer_print_time_seconds;
        double material_usage_mm3;
        int toolpath_count;
        double travel_distance_mm;
        
        // Visual properties
        bool has_supports;
        bool has_infill;
        int perimeter_count;
        double infill_density;
    };
    
    /**
     * @brief Print timeline information
     */
    struct PrintTimeline {
        std::chrono::seconds total_print_time;
        int total_layers;
        double total_height_mm;
        double total_material_mm3;
        
        std::vector<LayerInfo> layers;
        std::unordered_map<int, std::chrono::seconds> layer_timestamps;
        
        // Notable events
        struct TimelineEvent {
            int layer_number;
            std::chrono::seconds timestamp;
            std::string event_type;
            std::string description;
            std::string icon;
        };
        std::vector<TimelineEvent> events;
    };
    
    /**
     * @brief Slider configuration
     */
    struct SliderConfig {
        int min_layer = 1;
        int max_layer = 100;
        int current_layer = 1;
        bool auto_play = false;
        double playback_speed = 1.0;  // 1.0 = normal speed
        bool show_travel_moves = false;
        bool show_supports = true;
        bool show_infill = true;
        bool show_macros = true;
        
        // Visual settings
        struct VisualSettings {
            std::string layer_color = "#3498DB";
            std::string toolpath_color = "#E74C3C";
            std::string travel_color = "#95A5A6";
            std::string support_color = "#F39C12";
            std::string infill_color = "#9B59B6";
            double line_width = 1.0;
            double transparency = 0.8;
        } visual;
        
        // Animation settings
        std::chrono::milliseconds animation_speed{500};
        bool smooth_transitions = true;
        bool highlight_changes = true;
    };
    
    /**
     * @brief Preview viewport settings
     */
    struct ViewportSettings {
        double zoom_level = 1.0;
        geometry::Point2D pan_offset{0.0, 0.0};
        double rotation_angle = 0.0;
        bool auto_center = true;
        bool auto_zoom_fit = true;
        
        // View modes
        enum class ViewMode {
            TOP_DOWN,      // 2D top view
            ISOMETRIC,     // 3D isometric view
            SIDE_VIEW,     // Side elevation
            CROSS_SECTION  // Cut-away view
        } view_mode = ViewMode::TOP_DOWN;
        
        // Display options
        bool show_build_plate = true;
        bool show_coordinate_system = true;
        bool show_layer_ruler = true;
        bool show_time_ruler = true;
    };
    
    /**
     * @brief Constructor
     * @param macro_system Reference to macro system
     */
    explicit LayerPreviewSystem(gcode::GCodeMacroSystem& macro_system);
    
    /**
     * @brief Initialize preview system
     * @return true if initialization successful
     */
    bool initialize();
    
    // Timeline Management
    
    /**
     * @brief Load print timeline data
     * @param layer_data Vector of layer information
     * @return true if loaded successfully
     */
    bool load_timeline(const std::vector<LayerInfo>& layer_data);
    
    /**
     * @brief Generate timeline from G-code
     * @param gcode_file Path to G-code file
     * @return true if timeline generated successfully
     */
    bool generate_timeline_from_gcode(const std::string& gcode_file);
    
    /**
     * @brief Get current print timeline
     * @return Print timeline information
     */
    const PrintTimeline& get_timeline() const { return timeline_; }
    
    // Layer Navigation
    
    /**
     * @brief Set current layer for preview
     * @param layer_number Layer to preview
     * @return true if layer exists
     */
    bool set_current_layer(int layer_number);
    
    /**
     * @brief Get current layer number
     * @return Current layer number
     */
    int get_current_layer() const { return current_layer_; }
    
    /**
     * @brief Navigate to next layer
     * @return true if moved to next layer
     */
    bool next_layer();
    
    /**
     * @brief Navigate to previous layer
     * @return true if moved to previous layer
     */
    bool previous_layer();
    
    /**
     * @brief Jump to specific layer
     * @param layer_number Target layer
     * @param animate Whether to animate transition
     * @return true if jump successful
     */
    bool jump_to_layer(int layer_number, bool animate = true);
    
    /**
     * @brief Jump to layer at specific print time
     * @param print_time Target print time
     * @return Layer number at that time (-1 if not found)
     */
    int jump_to_time(std::chrono::seconds print_time);
    
    /**
     * @brief Jump to layer at specific Z height
     * @param z_height Target Z height
     * @return Layer number at that height (-1 if not found)
     */
    int jump_to_height(double z_height);
    
    // Playback Control
    
    /**
     * @brief Start automatic playback
     * @param speed Playback speed multiplier
     */
    void start_playback(double speed = 1.0);
    
    /**
     * @brief Pause playback
     */
    void pause_playback();
    
    /**
     * @brief Stop playback and reset to first layer
     */
    void stop_playback();
    
    /**
     * @brief Check if playback is active
     * @return true if playing
     */
    bool is_playing() const { return is_playing_; }
    
    /**
     * @brief Set playback speed
     * @param speed Speed multiplier (1.0 = normal)
     */
    void set_playback_speed(double speed);
    
    /**
     * @brief Get current playback speed
     * @return Speed multiplier
     */
    double get_playback_speed() const { return playback_speed_; }
    
    // Configuration
    
    /**
     * @brief Set slider configuration
     * @param config Slider configuration
     */
    void set_slider_config(const SliderConfig& config);
    
    /**
     * @brief Get current slider configuration
     * @return Slider configuration
     */
    const SliderConfig& get_slider_config() const { return slider_config_; }
    
    /**
     * @brief Set viewport settings
     * @param settings Viewport settings
     */
    void set_viewport_settings(const ViewportSettings& settings);
    
    /**
     * @brief Get viewport settings
     * @return Viewport settings
     */
    const ViewportSettings& get_viewport_settings() const { return viewport_settings_; }
    
    // Layer Information
    
    /**
     * @brief Get layer information for specific layer
     * @param layer_number Layer to query
     * @return Layer information
     */
    LayerInfo get_layer_info(int layer_number) const;
    
    /**
     * @brief Get layers with macro changes
     * @return Vector of layer numbers with macros
     */
    std::vector<int> get_layers_with_macros() const;
    
    /**
     * @brief Get layers with parameter changes
     * @return Vector of layer numbers with parameter changes
     */
    std::vector<int> get_layers_with_parameter_changes() const;
    
    /**
     * @brief Get summary statistics for current layer
     * @return Statistics summary
     */
    struct LayerStatistics {
        std::chrono::seconds print_time_elapsed;
        std::chrono::seconds print_time_remaining;
        double completion_percentage;
        double material_used_grams;
        double material_remaining_grams;
        int layers_completed;
        int layers_remaining;
    };
    
    LayerStatistics get_current_statistics() const;
    
    // Rendering and Visualization
    
    /**
     * @brief Render current layer preview
     * @param render_context Rendering context/canvas
     */
    void render_layer_preview(void* render_context);
    
    /**
     * @brief Render timeline slider
     * @param slider_context Slider UI context
     */
    void render_timeline_slider(void* slider_context);
    
    /**
     * @brief Update animations and playback
     * @param delta_time Time since last update
     */
    void update(std::chrono::milliseconds delta_time);
    
    /**
     * @brief Export current layer as image
     * @param filename Output filename
     * @param format Image format ("png", "jpg", "svg")
     * @return true if exported successfully
     */
    bool export_layer_image(const std::string& filename, const std::string& format = "png");
    
    /**
     * @brief Export timeline animation
     * @param filename Output filename
     * @param format Animation format ("gif", "mp4")
     * @param fps Frames per second
     * @return true if exported successfully
     */
    bool export_timeline_animation(const std::string& filename, const std::string& format = "gif", int fps = 30);
    
    // Event Callbacks
    
    using LayerChangedCallback = std::function<void(int old_layer, int new_layer)>;
    using MacroTriggeredCallback = std::function<void(int layer_number, const std::string& macro_name)>;
    using ParameterChangedCallback = std::function<void(int layer_number, const std::string& parameter_name, const std::string& new_value)>;
    using PlaybackStateChangedCallback = std::function<void(bool is_playing)>;
    
    void set_layer_changed_callback(LayerChangedCallback callback);
    void set_macro_triggered_callback(MacroTriggeredCallback callback);
    void set_parameter_changed_callback(ParameterChangedCallback callback);
    void set_playback_state_changed_callback(PlaybackStateChangedCallback callback);
    
private:
    gcode::GCodeMacroSystem& macro_system_;
    PrintTimeline timeline_;
    SliderConfig slider_config_;
    ViewportSettings viewport_settings_;
    
    // Current state
    int current_layer_ = 1;
    bool is_playing_ = false;
    double playback_speed_ = 1.0;
    std::chrono::steady_clock::time_point last_update_time_;
    
    // Animation state
    bool is_animating_ = false;
    int animation_target_layer_ = 1;
    std::chrono::milliseconds animation_progress_{0};
    
    // Callbacks
    LayerChangedCallback layer_changed_callback_;
    MacroTriggeredCallback macro_triggered_callback_;
    ParameterChangedCallback parameter_changed_callback_;
    PlaybackStateChangedCallback playback_state_changed_callback_;
    
    // Internal methods
    void update_layer_display();
    void update_playback();
    void update_animations(std::chrono::milliseconds delta_time);
    void notify_layer_changed(int old_layer, int new_layer);
    void check_macro_triggers(int layer_number);
    LayerInfo generate_layer_info_from_gcode(int layer_number, const std::vector<std::string>& gcode_lines);
    void calculate_layer_statistics();
    
    // Rendering helpers
    void render_toolpaths(void* context, const LayerInfo& layer);
    void render_travel_moves(void* context, const LayerInfo& layer);
    void render_macro_indicators(void* context, const LayerInfo& layer);
    void render_parameter_changes(void* context, const LayerInfo& layer);
    void render_layer_outline(void* context, const LayerInfo& layer);
    
    // Timeline generation helpers
    std::chrono::seconds parse_print_time_from_gcode(const std::vector<std::string>& gcode_lines);
    double parse_material_usage_from_gcode(const std::vector<std::string>& gcode_lines);
    std::vector<PrintTimeline::TimelineEvent> extract_timeline_events(const std::vector<std::string>& gcode_lines);
};

/**
 * @brief Layer preview widget for UI integration
 */
class LayerPreviewWidget {
public:
    /**
     * @brief Create layer preview widget
     * @param parent_window Parent window handle
     * @param preview_system Preview system reference
     */
    LayerPreviewWidget(void* parent_window, LayerPreviewSystem& preview_system);
    
    /**
     * @brief Render widget
     */
    void render();
    
    /**
     * @brief Handle mouse events
     * @param event_type Event type ("click", "drag", "wheel")
     * @param x Mouse X coordinate
     * @param y Mouse Y coordinate
     * @param button_state Button state
     */
    void handle_mouse_event(const std::string& event_type, int x, int y, int button_state);
    
    /**
     * @brief Handle keyboard events
     * @param key_code Key code
     * @param is_pressed Whether key is pressed
     */
    void handle_keyboard_event(int key_code, bool is_pressed);
    
    /**
     * @brief Set widget size
     * @param width Widget width
     * @param height Widget height
     */
    void set_size(int width, int height);
    
private:
    LayerPreviewSystem& preview_system_;
    void* parent_window_;
    int widget_width_ = 800;
    int widget_height_ = 600;
    
    void render_main_preview();
    void render_slider_controls();
    void render_layer_info_panel();
    void render_macro_timeline();
};

/**
 * @brief Interactive timeline slider component
 */
class TimelineSlider {
public:
    struct SliderStyle {
        std::string track_color = "#E0E0E0";
        std::string fill_color = "#3498DB";
        std::string handle_color = "#2C3E50";
        std::string macro_marker_color = "#E74C3C";
        std::string parameter_marker_color = "#F39C12";
        int track_height = 6;
        int handle_size = 16;
        int marker_size = 4;
    };
    
    TimelineSlider(LayerPreviewSystem& preview_system);
    
    void render(void* context, int x, int y, int width, int height);
    bool handle_click(int x, int y, int slider_x, int slider_y, int slider_width);
    void set_style(const SliderStyle& style);
    
private:
    LayerPreviewSystem& preview_system_;
    SliderStyle style_;
    
    void render_track(void* context, int x, int y, int width, int height);
    void render_progress_fill(void* context, int x, int y, int width, int height);
    void render_layer_markers(void* context, int x, int y, int width, int height);
    void render_macro_markers(void* context, int x, int y, int width, int height);
    void render_handle(void* context, int x, int y, int width, int height);
    int layer_to_position(int layer_number, int slider_width) const;
    int position_to_layer(int position, int slider_width) const;
};

} // namespace ui
} // namespace mako