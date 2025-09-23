/**
 * @file theme_manager.hpp
 * @brief Comprehensive theme management system for TurboSnail
 *
 * Provides unified theme management with multiple color schemes,
 * professional styling, and consistency across all UI components.
 */

#pragma once

#include <imgui.h>
#include <string>
#include <vector>
#include <map>
#include <functional>

namespace turbo_snail {
namespace gui {
namespace theme {

/**
 * @brief Theme color palette
 */
struct ThemePalette {
    std::string name;
    std::string description;

    // Primary colors
    ImVec4 primary;
    ImVec4 primary_dark;
    ImVec4 primary_light;

    // Secondary colors
    ImVec4 secondary;
    ImVec4 secondary_dark;
    ImVec4 secondary_light;

    // Accent colors
    ImVec4 accent;
    ImVec4 accent_warning;
    ImVec4 accent_error;
    ImVec4 accent_success;

    // Background colors
    ImVec4 background;
    ImVec4 background_dark;
    ImVec4 background_light;
    ImVec4 background_popup;

    // Text colors
    ImVec4 text;
    ImVec4 text_disabled;
    ImVec4 text_heading;
    ImVec4 text_link;

    // Border colors
    ImVec4 border;
    ImVec4 border_active;
    ImVec4 border_focus;

    // UI element colors
    ImVec4 button;
    ImVec4 button_hover;
    ImVec4 button_active;
    ImVec4 button_disabled;

    ImVec4 header;
    ImVec4 header_hover;
    ImVec4 header_active;

    ImVec4 selection;
    ImVec4 selection_background;

    // Status colors
    ImVec4 status_ready;
    ImVec4 status_busy;
    ImVec4 status_error;
    ImVec4 status_warning;
    ImVec4 status_success;

    // 3D view colors
    ImVec4 viewport_background;
    ImVec4 grid_major;
    ImVec4 grid_minor;
    ImVec4 axes_x;
    ImVec4 axes_y;
    ImVec4 axes_z;
    ImVec4 model_wireframe;
    ImVec4 model_solid;
    ImVec4 build_platform;

    // Chart colors
    ImVec4 chart_line;
    ImVec4 chart_fill;
    ImVec4 chart_grid;
    ImVec4 chart_axis;

    // Metrics colors
    ImVec4 metrics_good;
    ImVec4 metrics_warning;
    ImVec4 metrics_critical;
    ImVec4 metrics_neutral;

    // Validation colors
    ImVec4 validation_error;
    ImVec4 validation_warning;
    ImVec4 validation_success;
    ImVec4 validation_info;

    // Ribbon colors
    ImVec4 ribbon_background;
    ImVec4 ribbon_border;
    ImVec4 ribbon_text;
    ImVec4 ribbon_icon;

    // Notification colors
    ImVec4 notification_info;
    ImVec4 notification_warning;
    ImVec4 notification_error;
    ImVec4 notification_success;

    // Animation colors
    ImVec4 animation_primary;
    ImVec4 animation_secondary;

    // Theme metadata
    bool is_dark_theme = true;
    float rounding = 4.0f;
    float border_size = 1.0f;
    float frame_padding = 4.0f;
    float item_spacing = 8.0f;
    float item_inner_spacing = 4.0f;
    float indent_spacing = 21.0f;
    float scrollbar_size = 14.0f;
    float grab_min_size = 10.0f;

    // Custom flags
    bool use_animations = true;
    bool use_gradients = true;
    bool use_shadows = true;
    bool use_rounding = true;
};

/**
 * @brief Theme configuration
 */
struct ThemeConfig {
    std::string current_theme_id = "professional_dark";
    bool auto_switch = false;
    float animation_speed = 1.0f;
    bool enable_animations = true;
    bool enable_gradients = true;
    bool enable_shadows = true;
    bool enable_custom_cursors = true;

    // Component-specific settings
    bool ribbon_compact_mode = false;
    bool settings_show_descriptions = true;
    bool metrics_show_charts = true;
    bool validation_show_inline = true;

    // Color adjustments
    float brightness = 1.0f;
    float contrast = 1.0f;
    float saturation = 1.0f;
    float hue_shift = 0.0f;
};

/**
 * @brief Theme manager
 */
class ThemeManager {
public:
    ThemeManager();
    ~ThemeManager();

    // Theme management
    void initialize();
    void apply_theme(const std::string& theme_id);
    void apply_current_theme();
    void register_theme(const ThemePalette& palette);
    void unregister_theme(const std::string& theme_id);

    // Theme access
    const ThemePalette& get_current_theme() const { return current_theme_; }
    const std::map<std::string, ThemePalette>& get_available_themes() const { return themes_; }
    std::vector<std::string> get_theme_names() const;

    // Configuration
    const ThemeConfig& get_config() const { return config_; }
    void set_config(const ThemeConfig& config);
    void save_config();
    void load_config();

    // Dynamic theme switching
    void set_dark_mode(bool dark);
    bool is_dark_mode() const;
    void toggle_dark_mode();

    // Color utilities
    ImVec4 adjust_color(const ImVec4& color, float brightness, float contrast, float saturation, float hue_shift) const;
    ImVec4 blend_colors(const ImVec4& color1, const ImVec4& color2, float t) const;
    ImVec4 get_complementary_color(const ImVec4& color) const;
    ImVec4 get_analogous_color1(const ImVec4& color) const;
    ImVec4 get_analogous_color2(const ImVec4& color) const;

    // Component styling
    void apply_ribbon_style();
    void apply_settings_style();
    void apply_metrics_style();
    void apply_validation_style();
    void apply_viewport_style();
    void apply_chart_style();

    // Status colors
    ImVec4 get_status_color(const std::string& status) const;
    ImVec4 get_validation_color(bool is_valid) const;
    ImVec4 get_metrics_color(float value, float warning_threshold, float critical_threshold) const;

    // Theme creation
    ThemePalette create_theme_from_colors(const std::string& name, const ImVec4& primary_color);
    ThemePalette create_dark_theme(const std::string& name);
    ThemePalette create_light_theme(const std::string& name);
    ThemePalette create_custom_theme(const std::string& name, const std::map<std::string, ImVec4>& custom_colors);

    // Theme export/import
    bool export_theme(const std::string& theme_id, const std::string& filepath) const;
    bool import_theme(const std::string& filepath);

    // Animation support
    void update_animations(float delta_time);
    ImVec4 get_animated_color(const std::string& animation_id, float t) const;
    void register_animation(const std::string& id, const ImVec4& start_color, const ImVec4& end_color, float duration);

    // Callbacks
    void set_on_theme_changed(std::function<void(const std::string&)> callback) { on_theme_changed_ = callback; }
    void set_on_config_changed(std::function<void(const ThemeConfig&)> callback) { on_config_changed_ = callback; }

    // Theme validation
    bool validate_theme(const ThemePalette& palette) const;
    std::vector<std::string> get_theme_issues(const ThemePalette& palette) const;

    // Performance optimization
    void enable_caching(bool enable) { enable_caching_ = enable; }
    void clear_cache();

private:
    // Core data
    std::map<std::string, ThemePalette> themes_;
    ThemePalette current_theme_;
    ThemeConfig config_;

    // Animation system
    struct Animation {
        ImVec4 start_color;
        ImVec4 end_color;
        float duration;
        float elapsed;
        bool is_looping;
    };
    std::map<std::string, Animation> animations_;

    // UI state
    bool is_initialized_ = false;
    bool enable_caching_ = true;
    std::map<std::string, ImVec4> color_cache_;

    // Callbacks
    std::function<void(const std::string&)> on_theme_changed_;
    std::function<void(const ThemeConfig&)> on_config_changed_;

    // Internal methods
    void initialize_default_themes();
    void initialize_animations();
    void update_theme_system();
    void notify_theme_changed();
    void notify_config_changed();

    // Theme generation helpers
    ImVec4 generate_complementary_color(const ImVec4& base_color) const;
    ImVec4 generate_analogous_color(const ImVec4& base_color, float angle_offset) const;
    ImVec4 generate_triadic_color(const ImVec4& base_color, int index) const;
    ImVec4 adjust_saturation(const ImVec4& color, float factor) const;
    ImVec4 adjust_brightness(const ImVec4& color, float factor) const;

    // Color space conversions
    ImVec4 rgb_to_hsv(const ImVec4& rgb) const;
    ImVec4 hsv_to_rgb(const ImVec4& hsv) const;
    float color_distance(const ImVec4& color1, const ImVec4& color2) const;

    // Cache management
    ImVec4 get_cached_color(const std::string& key, const ImVec4& color);
    void cache_color(const std::string& key, const ImVec4& color);

    // File operations
    bool save_theme_to_file(const ThemePalette& theme, const std::string& filepath) const;
    bool load_theme_from_file(const std::string& filepath, ThemePalette& theme) const;
    bool save_config_to_file(const std::string& filepath) const;
    bool load_config_from_file(const std::string& filepath);
};

/**
 * @brief Theme presets
 */
class ThemePresets {
public:
    static ThemePalette get_professional_dark();
    static ThemePalette get_professional_light();
    static ThemePalette get_modern_dark();
    static ThemePalette get_modern_light();
    static ThemePalette get_high_contrast_dark();
    static ThemePalette get_high_contrast_light();
    static ThemePalette get_orca_slicer_dark();
    static ThemePalette get_orca_slicer_light();
    static ThemePalette get_prusa_slicer_dark();
    static ThemePalette get_cura_dark();
    static ThemePalette get_custom_blue();
    static ThemePalette get_custom_green();
    static ThemePalette get_custom_purple();
    static ThemePalette get_custom_orange();

    // Special themes
    static ThemePalette get_halloween_theme();
    static ThemePalette get_holiday_theme();
    static ThemePalette get_retro_theme();
    static ThemePalette get_minimal_theme();
};

/**
 * @brief Theme utilities
 */
class ThemeUtils {
public:
    // Color conversion utilities
    static std::string color_to_hex(const ImVec4& color);
    static ImVec4 hex_to_color(const std::string& hex);
    static ImVec4 rgb_to_vec4(float r, float g, float b, float a = 1.0f);
    static std::vector<float> color_to_vec(const ImVec4& color);
    static ImVec4 vec_to_color(const std::vector<float>& vec);

    // Color manipulation
    static ImVec4 lighten_color(const ImVec4& color, float amount);
    static ImVec4 darken_color(const ImVec4& color, float amount);
    static ImVec4 saturate_color(const ImVec4& color, float amount);
    static ImVec4 desaturate_color(const ImVec4& color, float amount);
    static ImVec4 invert_color(const ImVec4& color);
    static ImVec4 grayscale_color(const ImVec4& color);

    // Color analysis
    static float get_luminance(const ImVec4& color);
    static float get_saturation(const ImVec4& color);
    static bool is_dark_color(const ImVec4& color);
    static bool is_light_color(const ImVec4& color);
    static float get_contrast_ratio(const ImVec4& color1, const ImVec4& color2);

    // UI utilities
    static ImVec4 get_readable_text_color(const ImVec4& background_color);
    static ImVec4 get_highlight_color(const ImVec4& base_color);
    static ImVec4 get_shadow_color(const ImVec4& base_color);

    // Animation utilities
    static ImVec4 lerp_color(const ImVec4& color1, const ImVec4& color2, float t);
    static ImVec4 ease_in_color(const ImVec4& color1, const ImVec4& color2, float t);
    static ImVec4 ease_out_color(const ImVec4& color1, const ImVec4& color2, float t);
    static ImVec4 ease_in_out_color(const ImVec4& color1, const ImVec4& color2, float t);
};

/**
 * @brief Theme widget for theme selection
 */
class ThemeSelectorWidget {
public:
    ThemeSelectorWidget();
    ~ThemeSelectorWidget();

    void render();
    void set_theme_manager(ThemeManager* manager) { theme_manager_ = manager; }

    // Configuration
    void set_compact_mode(bool compact) { compact_mode_ = compact; }
    void set_show_previews(bool show) { show_previews_ = show; }
    void set_show_search(bool show) { show_search_ = show; }

private:
    ThemeManager* theme_manager_ = nullptr;
    bool compact_mode_ = false;
    bool show_previews_ = true;
    bool show_search_ = true;
    std::string search_filter_;
    std::string selected_theme_id_;

    void render_theme_grid();
    void render_theme_dropdown();
    void render_theme_preview(const ThemePalette& theme);
    void render_theme_search();
    bool theme_matches_search(const ThemePalette& theme) const;
};

} // namespace theme
} // namespace gui
} // namespace turbo_snail