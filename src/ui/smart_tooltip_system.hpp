#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <unordered_map>

namespace mako {
namespace ui {

/**
 * @brief Smart Tooltip System with Intelligent Timing and Rich Content
 * 
 * Provides contextual parameter explanations with:
 * - 2-second hover delay before showing
 * - 7-second auto-hide timeout
 * - Rich content with examples and recommendations
 * - Smart positioning to avoid screen edges
 */
class SmartTooltipSystem {
public:
    /**
     * @brief Tooltip content with rich information
     */
    struct TooltipContent {
        std::string title;                    // Parameter name
        std::string brief_description;        // Short explanation (1 line)
        std::string detailed_description;     // Comprehensive explanation
        std::string current_value;           // Current parameter value
        std::string recommended_range;       // Recommended value range
        std::string unit;                    // Unit of measurement
        
        // Examples and use cases
        std::vector<std::string> examples;   // Usage examples
        std::string common_use_case;         // Most common scenario
        std::string expert_tip;              // Advanced usage tip
        
        // Impact information
        struct ParameterImpact {
            bool affects_quality = false;
            bool affects_speed = false;
            bool affects_strength = false;
            bool affects_material_usage = false;
            std::string impact_description;  // How it affects the print
        } impact;
        
        // Related parameters
        std::vector<std::string> related_parameters;  // Connected settings
        std::vector<std::string> conflicts_with;      // Potentially conflicting parameters
        
        // Visual enhancements
        std::string icon;                    // Icon name/path for visual identification
        std::string color_theme;            // Color theme ("quality", "speed", "advanced")
        bool show_preview = false;          // Whether to show mini preview
        std::string preview_type;           // Type of preview ("graph", "3d", "comparison")
    };
    
    /**
     * @brief Tooltip display configuration
     */
    struct TooltipConfig {
        // Timing settings
        std::chrono::milliseconds hover_delay{2000};      // 2 seconds before showing
        std::chrono::milliseconds display_duration{7000}; // 7 seconds auto-hide
        std::chrono::milliseconds fade_in_time{300};      // Fade in animation
        std::chrono::milliseconds fade_out_time{200};     // Fade out animation
        
        // Appearance settings
        int max_width = 400;                 // Maximum tooltip width (pixels)
        int max_height = 300;               // Maximum tooltip height (pixels)
        std::string font_family = "Segoe UI";
        int font_size = 12;
        std::string background_color = "#2C3E50";
        std::string text_color = "#FFFFFF";
        std::string accent_color = "#3498DB";
        
        // Behavior settings
        bool enable_rich_content = true;     // Show detailed content
        bool enable_animations = true;      // Use fade animations
        bool enable_smart_positioning = true; // Auto-position to avoid screen edges
        bool enable_keyboard_shortcuts = true; // Allow Ctrl+? for help
        bool show_related_parameters = true;   // Show related parameter links
        
        // Simple vs Expert mode differences
        bool simple_mode_brief_only = true; // Only brief tooltips in simple mode
        bool expert_mode_full_detail = true; // Full detailed tooltips in expert mode
    };
    
    /**
     * @brief Tooltip positioning information
     */
    struct TooltipPosition {
        int x, y;                           // Tooltip position
        std::string anchor_position;       // "top", "bottom", "left", "right"
        bool avoid_screen_edge = true;     // Adjust position to stay on screen
        int mouse_offset = 10;             // Offset from mouse cursor
    };
    
    /**
     * @brief Constructor
     * @param config Tooltip configuration
     */
    explicit SmartTooltipSystem(const TooltipConfig& config = TooltipConfig{});
    
    /**
     * @brief Register tooltip content for a parameter
     * @param parameter_id Parameter identifier
     * @param content Tooltip content
     */
    void register_tooltip(const std::string& parameter_id, const TooltipContent& content);
    
    /**
     * @brief Show tooltip for parameter
     * @param parameter_id Parameter identifier
     * @param mouse_x Mouse X coordinate
     * @param mouse_y Mouse Y coordinate
     * @param interface_mode Current interface mode (Simple/Expert)
     */
    void show_tooltip(const std::string& parameter_id, 
                     int mouse_x, int mouse_y,
                     InterfaceMode interface_mode = InterfaceMode::EXPERT);
    
    /**
     * @brief Hide current tooltip
     * @param fade_out Whether to use fade out animation
     */
    void hide_tooltip(bool fade_out = true);
    
    /**
     * @brief Handle mouse hover events
     * @param parameter_id Parameter being hovered
     * @param mouse_x Mouse X coordinate  
     * @param mouse_y Mouse Y coordinate
     * @param hover_duration How long mouse has been hovering
     */
    void on_mouse_hover(const std::string& parameter_id,
                       int mouse_x, int mouse_y,
                       std::chrono::milliseconds hover_duration);
    
    /**
     * @brief Handle mouse leave events
     * @param parameter_id Parameter mouse left from
     */
    void on_mouse_leave(const std::string& parameter_id);
    
    /**
     * @brief Update tooltip system (call each frame)
     * @param current_time Current time for timing calculations
     */
    void update(std::chrono::steady_clock::time_point current_time);
    
    /**
     * @brief Render current tooltip
     */
    void render();
    
    /**
     * @brief Check if tooltip is currently visible
     * @return true if tooltip is being displayed
     */
    bool is_tooltip_visible() const;
    
    /**
     * @brief Get current tooltip parameter
     * @return Parameter ID of currently shown tooltip (empty if none)
     */
    std::string get_current_tooltip_parameter() const;
    
    // Configuration methods
    
    /**
     * @brief Update tooltip configuration
     * @param config New configuration
     */
    void set_config(const TooltipConfig& config);
    
    /**
     * @brief Get current configuration
     * @return Current tooltip configuration
     */
    const TooltipConfig& get_config() const;
    
    /**
     * @brief Enable/disable tooltips globally
     * @param enable Whether to enable tooltips
     */
    void set_enabled(bool enable);
    
    /**
     * @brief Check if tooltips are enabled
     * @return true if tooltips are enabled
     */
    bool is_enabled() const;
    
    // Advanced tooltip features
    
    /**
     * @brief Show tooltip immediately (bypass hover delay)
     * @param parameter_id Parameter to show tooltip for
     * @param x Mouse X coordinate
     * @param y Mouse Y coordinate
     */
    void show_tooltip_immediately(const std::string& parameter_id, int x, int y);
    
    /**
     * @brief Pin tooltip (prevent auto-hide)
     * @param pinned Whether tooltip should be pinned
     */
    void set_tooltip_pinned(bool pinned);
    
    /**
     * @brief Check if tooltip is pinned
     * @return true if tooltip is pinned
     */
    bool is_tooltip_pinned() const;
    
    /**
     * @brief Show tooltip with custom content
     * @param content Custom tooltip content
     * @param x X coordinate
     * @param y Y coordinate
     */
    void show_custom_tooltip(const TooltipContent& content, int x, int y);
    
    /**
     * @brief Register tooltip content for multiple parameters at once
     * @param tooltips Map of parameter ID to tooltip content
     */
    void register_tooltips(const std::unordered_map<std::string, TooltipContent>& tooltips);
    
    // Event callbacks
    
    using TooltipShownCallback = std::function<void(const std::string& parameter_id)>;
    using TooltipHiddenCallback = std::function<void(const std::string& parameter_id)>;
    using TooltipClickCallback = std::function<void(const std::string& parameter_id, const std::string& action)>;
    
    /**
     * @brief Set callback for when tooltip is shown
     * @param callback Callback function
     */
    void set_tooltip_shown_callback(TooltipShownCallback callback);
    
    /**
     * @brief Set callback for when tooltip is hidden
     * @param callback Callback function
     */
    void set_tooltip_hidden_callback(TooltipHiddenCallback callback);
    
    /**
     * @brief Set callback for tooltip interactions
     * @param callback Callback function
     */
    void set_tooltip_click_callback(TooltipClickCallback callback);
    
private:
    TooltipConfig config_;
    std::unordered_map<std::string, TooltipContent> tooltip_contents_;
    
    // Current tooltip state
    std::string current_parameter_;
    std::string hovering_parameter_;
    TooltipPosition current_position_;
    bool tooltip_visible_ = false;
    bool tooltip_pinned_ = false;
    bool enabled_ = true;
    
    // Timing management
    std::chrono::steady_clock::time_point hover_start_time_;
    std::chrono::steady_clock::time_point tooltip_show_time_;
    bool hover_timer_active_ = false;
    bool auto_hide_timer_active_ = false;
    
    // Animation state
    double fade_alpha_ = 0.0;
    bool fading_in_ = false;
    bool fading_out_ = false;
    
    // Callbacks
    TooltipShownCallback tooltip_shown_callback_;
    TooltipHiddenCallback tooltip_hidden_callback_;
    TooltipClickCallback tooltip_click_callback_;
    
    // Internal methods
    void start_hover_timer(const std::string& parameter_id, int x, int y);
    void start_auto_hide_timer();
    void stop_timers();
    void calculate_tooltip_position(int mouse_x, int mouse_y, TooltipPosition& position);
    void render_tooltip_content(const TooltipContent& content);
    void render_simple_tooltip(const TooltipContent& content);
    void render_expert_tooltip(const TooltipContent& content);
    void update_fade_animation(std::chrono::steady_clock::time_point current_time);
    bool is_mouse_over_tooltip(int mouse_x, int mouse_y) const;
    
    // Content rendering helpers
    void render_tooltip_header(const TooltipContent& content);
    void render_tooltip_description(const TooltipContent& content);
    void render_tooltip_examples(const TooltipContent& content);
    void render_tooltip_impact(const TooltipContent& content);
    void render_tooltip_related_parameters(const TooltipContent& content);
    void render_tooltip_preview(const TooltipContent& content);
};

/**
 * @brief Predefined tooltip content for standard parameters
 */
class TooltipContentProvider {
public:
    /**
     * @brief Get all standard parameter tooltips
     * @return Map of parameter ID to tooltip content
     */
    static std::unordered_map<std::string, SmartTooltipSystem::TooltipContent> 
    get_standard_tooltips();
    
    /**
     * @brief Get adaptive layer parameter tooltips
     * @return Map of adaptive layer parameter tooltips
     */
    static std::unordered_map<std::string, SmartTooltipSystem::TooltipContent>
    get_adaptive_layer_tooltips();
    
    /**
     * @brief Get AI parameter tooltips  
     * @return Map of AI parameter tooltips
     */
    static std::unordered_map<std::string, SmartTooltipSystem::TooltipContent>
    get_ai_parameter_tooltips();
    
    /**
     * @brief Create tooltip content for a parameter
     * @param title Parameter name
     * @param brief Short description
     * @param detailed Detailed explanation
     * @param examples Usage examples
     * @param expert_tip Advanced tip
     * @return Complete tooltip content
     */
    static SmartTooltipSystem::TooltipContent create_tooltip(
        const std::string& title,
        const std::string& brief,
        const std::string& detailed,
        const std::vector<std::string>& examples = {},
        const std::string& expert_tip = "");
};

/**
 * @brief Integration with parameter control system
 */
class TooltipParameterIntegration {
public:
    /**
     * @brief Auto-generate tooltips from parameter definitions
     * @param param_system Parameter control system
     * @param tooltip_system Tooltip system to populate
     */
    static void generate_tooltips_from_parameters(
        const ParameterControlSystem& param_system,
        SmartTooltipSystem& tooltip_system);
    
    /**
     * @brief Update tooltip with current parameter value
     * @param tooltip_system Tooltip system
     * @param parameter_id Parameter that changed
     * @param new_value New parameter value
     */
    static void update_tooltip_current_value(
        SmartTooltipSystem& tooltip_system,
        const std::string& parameter_id,
        const std::string& new_value);
};

} // namespace ui
} // namespace mako