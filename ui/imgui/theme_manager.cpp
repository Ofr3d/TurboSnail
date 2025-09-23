/**
 * @file theme_manager.cpp
 * @brief Implementation of the comprehensive theme management system
 */

#include "theme_manager.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace gui {
namespace theme {

// Constants
const float PI = 3.14159265358979323846f;
const float GOLDEN_RATIO = 1.618033988749895f;

// ThemeManager Implementation
ThemeManager::ThemeManager() = default;
ThemeManager::~ThemeManager() = default;

void ThemeManager::initialize() {
    if (is_initialized_) return;

    initialize_default_themes();
    initialize_animations();

    // Load saved config
    load_config();

    // Apply initial theme
    apply_current_theme();

    is_initialized_ = true;
}

void ThemeManager::apply_theme(const std::string& theme_id) {
    auto it = themes_.find(theme_id);
    if (it != themes_.end()) {
        current_theme_ = it->second;
        config_.current_theme_id = theme_id;
        apply_current_theme();
        notify_theme_changed();
    }
}

void ThemeManager::apply_current_theme() {
    auto& style = ImGui::GetStyle();

    // Apply basic colors
    style.Colors[ImGuiCol_WindowBg] = current_theme_.background;
    style.Colors[ImGuiCol_ChildBg] = current_theme_.background;
    style.Colors[ImGuiCol_PopupBg] = current_theme_.background_popup;
    style.Colors[ImGuiCol_Border] = current_theme_.border;
    style.Colors[ImGuiCol_BorderShadow] = current_theme_.border;

    // Text colors
    style.Colors[ImGuiCol_Text] = current_theme_.text;
    style.Colors[ImGuiCol_TextDisabled] = current_theme_.text_disabled;

    // Frame colors
    style.Colors[ImGuiCol_FrameBg] = current_theme_.background_light;
    style.Colors[ImGuiCol_FrameBgHovered] = current_theme_.button_hover;
    style.Colors[ImGuiCol_FrameBgActive] = current_theme_.button_active;

    // Title background
    style.Colors[ImGuiCol_TitleBg] = current_theme_.header;
    style.Colors[ImGuiCol_TitleBgActive] = current_theme_.header_active;
    style.Colors[ImGuiCol_TitleBgCollapsed] = current_theme_.header;

    // Menu bar
    style.Colors[ImGuiCol_MenuBarBg] = current_theme_.ribbon_background;

    // Scrollbar
    style.Colors[ImGuiCol_ScrollbarBg] = current_theme_.background_dark;
    style.Colors[ImGuiCol_ScrollbarGrab] = current_theme_.button;
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = current_theme_.button_hover;
    style.Colors[ImGuiCol_ScrollbarGrabActive] = current_theme_.button_active;

    // Check mark
    style.Colors[ImGuiCol_CheckMark] = current_theme_.accent;

    // Slider
    style.Colors[ImGuiCol_SliderGrab] = current_theme_.accent;
    style.Colors[ImGuiCol_SliderGrabActive] = current_theme_.accent_warning;

    // Button
    style.Colors[ImGuiCol_Button] = current_theme_.button;
    style.Colors[ImGuiCol_ButtonHovered] = current_theme_.button_hover;
    style.Colors[ImGuiCol_ButtonActive] = current_theme_.button_active;
    style.Colors[ImGuiCol_Header] = current_theme_.header;
    style.Colors[ImGuiCol_HeaderHovered] = current_theme_.header_hover;
    style.Colors[ImGuiCol_HeaderActive] = current_theme_.header_active;

    // Selection
    style.Colors[ImGuiCol_Separator] = current_theme_.border;
    style.Colors[ImGuiCol_SeparatorHovered] = current_theme_.border_active;
    style.Colors[ImGuiCol_SeparatorActive] = current_theme_.border_focus;

    // Resize grip
    style.Colors[ImGuiCol_ResizeGrip] = current_theme_.button;
    style.Colors[ImGuiCol_ResizeGripHovered] = current_theme_.button_hover;
    style.Colors[ImGuiCol_ResizeGripActive] = current_theme_.button_active;

    // Tab
    style.Colors[ImGuiCol_Tab] = current_theme_.button;
    style.Colors[ImGuiCol_TabHovered] = current_theme_.button_hover;
    style.Colors[ImGuiCol_TabActive] = current_theme_.button_active;
    style.Colors[ImGuiCol_TabUnfocused] = current_theme_.button;
    style.Colors[ImGuiCol_TabUnfocusedActive] = current_theme_.button_active;

    // Docking
    style.Colors[ImGuiCol_DockingPreview] = current_theme_.accent;
    style.Colors[ImGuiCol_DockingEmptyBg] = current_theme_.background;

    // Plot lines and histogram
    style.Colors[ImGuiCol_PlotLines] = current_theme_.chart_line;
    style.Colors[ImGuiCol_PlotLinesHovered] = current_theme_.accent;
    style.Colors[ImGuiCol_PlotHistogram] = current_theme_.chart_fill;
    style.Colors[ImGuiCol_PlotHistogramHovered] = current_theme_.accent;

    // Table
    style.Colors[ImGuiCol_TableHeaderBg] = current_theme_.header;
    style.Colors[ImGuiCol_TableBorderStrong] = current_theme_.border_active;
    style.Colors[ImGuiCol_TableBorderLight] = current_theme_.border;
    style.Colors[ImGuiCol_TableRowBg] = current_theme_.background;
    style.Colors[ImGuiCol_TableRowBgAlt] = current_theme_.background_light;

    // Apply styling properties
    style.WindowRounding = current_theme_.rounding;
    style.FrameRounding = current_theme_.rounding;
    style.PopupRounding = current_theme_.rounding;
    style.ScrollbarRounding = current_theme_.rounding;
    style.GrabRounding = current_theme_.rounding;
    style.TabRounding = current_theme_.rounding;

    style.WindowBorderSize = current_theme_.border_size;
    style.FrameBorderSize = current_theme_.border_size;
    style.PopupBorderSize = current_theme_.border_size;

    style.WindowPadding = ImVec2(current_theme_.frame_padding, current_theme_.frame_padding);
    style.FramePadding = ImVec2(current_theme_.frame_padding, current_theme_.frame_padding);
    style.ItemSpacing = ImVec2(current_theme_.item_spacing, current_theme_.item_spacing);
    style.ItemInnerSpacing = ImVec2(current_theme_.item_inner_spacing, current_theme_.item_inner_spacing);
    style.IndentSpacing = current_theme_.indent_spacing;
    style.ScrollbarSize = current_theme_.scrollbar_size;
    style.GrabMinSize = current_theme_.grab_min_size;

    // Apply component-specific styles
    apply_ribbon_style();
    apply_settings_style();
    apply_metrics_style();
    apply_validation_style();
    apply_viewport_style();
    apply_chart_style();
}

void ThemeManager::register_theme(const ThemePalette& palette) {
    themes_[palette.name] = palette;
}

void ThemeManager::unregister_theme(const std::string& theme_id) {
    themes_.erase(theme_id);
}

std::vector<std::string> ThemeManager::get_theme_names() const {
    std::vector<std::string> names;
    for (const auto& [id, theme] : themes_) {
        names.push_back(theme.name);
    }
    return names;
}

void ThemeManager::set_config(const ThemeConfig& config) {
    config_ = config;
    notify_config_changed();
}

void ThemeManager::save_config() {
    save_config_to_file("theme_config.json");
}

void ThemeManager::load_config() {
    load_config_from_file("theme_config.json");
}

void ThemeManager::set_dark_mode(bool dark) {
    std::string target_theme = dark ? "professional_dark" : "professional_light";
    if (themes_.find(target_theme) != themes_.end()) {
        apply_theme(target_theme);
    }
}

bool ThemeManager::is_dark_mode() const {
    return current_theme_.is_dark_theme;
}

void ThemeManager::toggle_dark_mode() {
    set_dark_mode(!is_dark_mode());
}

// Color utilities
ImVec4 ThemeManager::adjust_color(const ImVec4& color, float brightness, float contrast, float saturation, float hue_shift) const {
    ImVec4 hsv = rgb_to_hsv(color);

    // Apply adjustments
    hsv.y *= saturation;  // Saturation
    hsv.z *= brightness;  // Value/Brightness
    hsv.x += hue_shift;   // Hue
    if (hsv.x > 1.0f) hsv.x -= 1.0f;
    if (hsv.x < 0.0f) hsv.x += 1.0f;

    ImVec4 adjusted = hsv_to_rgb(hsv);

    // Apply contrast
    adjusted.x = ((adjusted.x - 0.5f) * contrast) + 0.5f;
    adjusted.y = ((adjusted.y - 0.5f) * contrast) + 0.5f;
    adjusted.z = ((adjusted.z - 0.5f) * contrast) + 0.5f;

    // Clamp values
    adjusted.x = std::max(0.0f, std::min(1.0f, adjusted.x));
    adjusted.y = std::max(0.0f, std::min(1.0f, adjusted.y));
    adjusted.z = std::max(0.0f, std::min(1.0f, adjusted.z));

    return adjusted;
}

ImVec4 ThemeManager::blend_colors(const ImVec4& color1, const ImVec4& color2, float t) const {
    return ImVec4(
        color1.x + (color2.x - color1.x) * t,
        color1.y + (color2.y - color1.y) * t,
        color1.z + (color2.z - color1.z) * t,
        color1.w + (color2.w - color1.w) * t
    );
}

ImVec4 ThemeManager::get_complementary_color(const ImVec4& color) const {
    ImVec4 hsv = rgb_to_hsv(color);
    hsv.x += 0.5f;  // Add 180 degrees
    if (hsv.x > 1.0f) hsv.x -= 1.0f;
    return hsv_to_rgb(hsv);
}

ImVec4 ThemeManager::get_analogous_color1(const ImVec4& color) const {
    ImVec4 hsv = rgb_to_hsv(color);
    hsv.x += 0.083f;  // Add 30 degrees
    if (hsv.x > 1.0f) hsv.x -= 1.0f;
    return hsv_to_rgb(hsv);
}

ImVec4 ThemeManager::get_analogous_color2(const ImVec4& color) const {
    ImVec4 hsv = rgb_to_hsv(color);
    hsv.x -= 0.083f;  // Subtract 30 degrees
    if (hsv.x < 0.0f) hsv.x += 1.0f;
    return hsv_to_rgb(hsv);
}

// Component styling
void ThemeManager::apply_ribbon_style() {
    // Ribbon-specific styling handled by ribbon system
}

void ThemeManager::apply_settings_style() {
    // Settings-specific styling handled by settings system
}

void ThemeManager::apply_metrics_style() {
    // Metrics-specific styling handled by metrics system
}

void ThemeManager::apply_validation_style() {
    // Validation-specific styling handled by validation system
}

void ThemeManager::apply_viewport_style() {
    // Viewport-specific styling for 3D view
}

void ThemeManager::apply_chart_style() {
    // Chart-specific styling
}

// Status colors
ImVec4 ThemeManager::get_status_color(const std::string& status) const {
    if (status == "ready") return current_theme_.status_ready;
    if (status == "busy") return current_theme_.status_busy;
    if (status == "error") return current_theme_.status_error;
    if (status == "warning") return current_theme_.status_warning;
    if (status == "success") return current_theme_.status_success;
    return current_theme_.status_ready;
}

ImVec4 ThemeManager::get_validation_color(bool is_valid) const {
    return is_valid ? current_theme_.validation_success : current_theme_.validation_error;
}

ImVec4 ThemeManager::get_metrics_color(float value, float warning_threshold, float critical_threshold) const {
    if (value >= critical_threshold) return current_theme_.metrics_critical;
    if (value >= warning_threshold) return current_theme_.metrics_warning;
    return current_theme_.metrics_good;
}

// Theme creation
ThemePalette ThemeManager::create_theme_from_colors(const std::string& name, const ImVec4& primary_color) {
    ThemePalette theme;
    theme.name = name;
    theme.primary = primary_color;

    // Generate complementary colors
    theme.primary_dark = darken_color(primary_color, 0.2f);
    theme.primary_light = lighten_color(primary_color, 0.2f);

    // Generate secondary colors
    theme.secondary = get_analogous_color1(primary_color);
    theme.secondary_dark = darken_color(theme.secondary, 0.2f);
    theme.secondary_light = lighten_color(theme.secondary, 0.2f);

    // Generate accent colors
    theme.accent = get_complementary_color(primary_color);
    theme.accent_warning = ImVec4(1.0f, 0.6f, 0.2f, 1.0f);  // Orange
    theme.accent_error = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);     // Red
    theme.accent_success = ImVec4(0.2f, 0.8f, 0.2f, 1.0f);   // Green

    // Set background colors based on primary brightness
    if (get_luminance(primary_color) > 0.5f) {
        theme.is_dark_theme = false;
        theme.background = ImVec4(0.95f, 0.95f, 0.95f, 1.0f);
        theme.text = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
    } else {
        theme.is_dark_theme = true;
        theme.background = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
        theme.text = ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    }

    // Initialize other colors with reasonable defaults
    theme.background_dark = darken_color(theme.background, 0.1f);
    theme.background_light = lighten_color(theme.background, 0.1f);
    theme.background_popup = theme.background_light;
    theme.text_disabled = ImVec4(theme.text.x, theme.text.y, theme.text.z, 0.5f);
    theme.text_heading = theme.text;
    theme.text_link = theme.primary;

    theme.border = ImVec4(0.3f, 0.3f, 0.3f, 0.5f);
    theme.border_active = theme.primary;
    theme.border_focus = theme.accent;

    theme.button = theme.primary;
    theme.button_hover = lighten_color(theme.primary, 0.1f);
    theme.button_active = darken_color(theme.primary, 0.1f);
    theme.button_disabled = ImVec4(0.5f, 0.5f, 0.5f, 0.5f);

    theme.header = theme.primary_dark;
    theme.header_hover = theme.primary;
    theme.header_active = theme.primary_light;

    theme.selection = theme.accent;
    theme.selection_background = ImVec4(theme.accent.x, theme.accent.y, theme.accent.z, 0.3f);

    // Status colors
    theme.status_ready = theme.primary;
    theme.status_busy = theme.accent_warning;
    theme.status_error = theme.accent_error;
    theme.status_warning = theme.accent_warning;
    theme.status_success = theme.accent_success;

    // 3D view colors
    theme.viewport_background = theme.background;
    theme.grid_major = ImVec4(0.4f, 0.4f, 0.4f, 0.8f);
    theme.grid_minor = ImVec4(0.3f, 0.3f, 0.3f, 0.4f);
    theme.axes_x = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    theme.axes_y = ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    theme.axes_z = ImVec4(0.2f, 0.2f, 0.8f, 1.0f);
    theme.model_wireframe = theme.primary;
    theme.model_solid = theme.secondary;
    theme.build_platform = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);

    // Chart colors
    theme.chart_line = theme.primary;
    theme.chart_fill = ImVec4(theme.primary.x, theme.primary.y, theme.primary.z, 0.3f);
    theme.chart_grid = ImVec4(0.3f, 0.3f, 0.3f, 0.3f);
    theme.chart_axis = theme.border;

    // Metrics colors
    theme.metrics_good = theme.accent_success;
    theme.metrics_warning = theme.accent_warning;
    theme.metrics_critical = theme.accent_error;
    theme.metrics_neutral = theme.border;

    // Validation colors
    theme.validation_error = theme.accent_error;
    theme.validation_warning = theme.accent_warning;
    theme.validation_success = theme.accent_success;
    theme.validation_info = theme.primary;

    // Ribbon colors
    theme.ribbon_background = theme.header;
    theme.ribbon_border = theme.border;
    theme.ribbon_text = theme.text;
    theme.ribbon_icon = theme.primary;

    // Notification colors
    theme.notification_info = theme.primary;
    theme.notification_warning = theme.accent_warning;
    theme.notification_error = theme.accent_error;
    theme.notification_success = theme.accent_success;

    // Animation colors
    theme.animation_primary = theme.primary;
    theme.animation_secondary = theme.secondary;

    return theme;
}

ThemePalette ThemeManager::create_dark_theme(const std::string& name) {
    ThemePalette theme;
    theme.name = name;
    theme.is_dark_theme = true;
    theme.background = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    theme.text = ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    theme.primary = ImVec4(0.26f, 0.59f, 0.98f, 1.0f);  // Blue
    return create_theme_from_colors(name, theme.primary);
}

ThemePalette ThemeManager::create_light_theme(const std::string& name) {
    ThemePalette theme;
    theme.name = name;
    theme.is_dark_theme = false;
    theme.background = ImVec4(0.95f, 0.95f, 0.95f, 1.0f);
    theme.text = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
    theme.primary = ImVec4(0.26f, 0.59f, 0.98f, 1.0f);  // Blue
    return create_theme_from_colors(name, theme.primary);
}

// Animation support
void ThemeManager::update_animations(float delta_time) {
    if (!config_.enable_animations) return;

    for (auto& [id, animation] : animations_) {
        animation.elapsed += delta_time;
        if (animation.elapsed >= animation.duration) {
            if (animation.is_looping) {
                animation.elapsed = 0.0f;
            }
        }
    }
}

ImVec4 ThemeManager::get_animated_color(const std::string& animation_id, float t) const {
    auto it = animations_.find(animation_id);
    if (it == animations_.end()) return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

    const auto& animation = it->second;
    float normalized_time = std::min(1.0f, animation.elapsed / animation.duration);
    return lerp_color(animation.start_color, animation.end_color, normalized_time);
}

void ThemeManager::register_animation(const std::string& id, const ImVec4& start_color, const ImVec4& end_color, float duration) {
    animations_[id] = Animation{start_color, end_color, duration, 0.0f, true};
}

// Theme validation
bool ThemeManager::validate_theme(const ThemePalette& palette) const {
    auto issues = get_theme_issues(palette);
    return issues.empty();
}

std::vector<std::string> ThemeManager::get_theme_issues(const ThemePalette& palette) const {
    std::vector<std::string> issues;

    // Check color values are in valid range
    auto colors = {
        &palette.primary, &palette.secondary, &palette.accent,
        &palette.background, &palette.text, &palette.border
    };

    for (const auto& color : colors) {
        if (color->x < 0.0f || color->x > 1.0f ||
            color->y < 0.0f || color->y > 1.0f ||
            color->z < 0.0f || color->z > 1.0f ||
            color->w < 0.0f || color->w > 1.0f) {
            issues.push_back("Color values must be between 0.0 and 1.0");
            break;
        }
    }

    // Check contrast ratios
    if (get_contrast_ratio(palette.text, palette.background) < 4.5f) {
        issues.push_back("Text and background contrast ratio is too low");
    }

    return issues;
}

// Performance optimization
void ThemeManager::clear_cache() {
    color_cache_.clear();
}

// Private methods
void ThemeManager::initialize_default_themes() {
    themes_["professional_dark"] = ThemePresets::get_professional_dark();
    themes_["professional_light"] = ThemePresets::get_professional_light();
    themes_["modern_dark"] = ThemePresets::get_modern_dark();
    themes_["modern_light"] = ThemePresets::get_modern_light();
    themes_["high_contrast_dark"] = ThemePresets::get_high_contrast_dark();
    themes_["high_contrast_light"] = ThemePresets::get_high_contrast_light();
    themes_["orca_slicer_dark"] = ThemePresets::get_orca_slicer_dark();
    themes_["orca_slicer_light"] = ThemePresets::get_orca_slicer_light();
    themes_["prusa_slicer_dark"] = ThemePresets::get_prusa_slicer_dark();
    themes_["cura_dark"] = ThemePresets::get_cura_dark();

    // Set default theme
    current_theme_ = themes_["professional_dark"];
}

void ThemeManager::initialize_animations() {
    // Register default animations
    register_animation("pulse", current_theme_.primary, current_theme_.accent, 2.0f);
    register_animation("fade", ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ImVec4(1.0f, 1.0f, 1.0f, 0.0f), 1.0f);
}

void ThemeManager::notify_theme_changed() {
    if (on_theme_changed_) {
        on_theme_changed_(config_.current_theme_id);
    }
}

void ThemeManager::notify_config_changed() {
    if (on_config_changed_) {
        on_config_changed_(config_);
    }
}

// Color space conversions
ImVec4 ThemeManager::rgb_to_hsv(const ImVec4& rgb) const {
    float r = rgb.x, g = rgb.y, b = rgb.z;
    float max = std::max({r, g, b});
    float min = std::min({r, g, b});
    float delta = max - min;

    ImVec4 hsv;
    hsv.z = max;
    hsv.w = rgb.w;

    if (delta == 0) {
        hsv.x = 0;
        hsv.y = 0;
    } else {
        hsv.y = delta / max;

        if (max == r) {
            hsv.x = fmod(((g - b) / delta), 6.0f);
        } else if (max == g) {
            hsv.x = (b - r) / delta + 2.0f;
        } else {
            hsv.x = (r - g) / delta + 4.0f;
        }

        hsv.x /= 6.0f;
        if (hsv.x < 0) hsv.x += 1.0f;
    }

    return hsv;
}

ImVec4 ThemeManager::hsv_to_rgb(const ImVec4& hsv) const {
    float h = hsv.x * 6.0f;
    float s = hsv.y;
    float v = hsv.z;

    float c = v * s;
    float x = c * (1.0f - fabs(fmod(h, 2.0f) - 1.0f));
    float m = v - c;

    float r = 0, g = 0, b = 0;

    if (h < 1) { r = c; g = x; b = 0; }
    else if (h < 2) { r = x; g = c; b = 0; }
    else if (h < 3) { r = 0; g = c; b = x; }
    else if (h < 4) { r = 0; g = x; b = c; }
    else if (h < 5) { r = x; g = 0; b = c; }
    else { r = c; g = 0; b = x; }

    return ImVec4(r + m, g + m, b + m, hsv.w);
}

float ThemeManager::color_distance(const ImVec4& color1, const ImVec4& color2) const {
    float dx = color1.x - color2.x;
    float dy = color1.y - color2.y;
    float dz = color1.z - color2.z;
    return sqrt(dx * dx + dy * dy + dz * dz);
}

// Theme generation helpers
ImVec4 ThemeManager::generate_complementary_color(const ImVec4& base_color) const {
    ImVec4 hsv = rgb_to_hsv(base_color);
    hsv.x += 0.5f;
    if (hsv.x > 1.0f) hsv.x -= 1.0f;
    return hsv_to_rgb(hsv);
}

ImVec4 ThemeManager::generate_analogous_color(const ImVec4& base_color, float angle_offset) const {
    ImVec4 hsv = rgb_to_hsv(base_color);
    hsv.x += angle_offset;
    if (hsv.x > 1.0f) hsv.x -= 1.0f;
    if (hsv.x < 0.0f) hsv.x += 1.0f;
    return hsv_to_rgb(hsv);
}

ImVec4 ThemeManager::generate_triadic_color(const ImVec4& base_color, int index) const {
    ImVec4 hsv = rgb_to_hsv(base_color);
    hsv.x += index * 0.333f;
    if (hsv.x > 1.0f) hsv.x -= 1.0f;
    return hsv_to_rgb(hsv);
}

ImVec4 ThemeManager::adjust_saturation(const ImVec4& color, float factor) const {
    ImVec4 hsv = rgb_to_hsv(color);
    hsv.y *= factor;
    hsv.y = std::max(0.0f, std::min(1.0f, hsv.y));
    return hsv_to_rgb(hsv);
}

ImVec4 ThemeManager::adjust_brightness(const ImVec4& color, float factor) const {
    ImVec4 hsv = rgb_to_hsv(color);
    hsv.z *= factor;
    hsv.z = std::max(0.0f, std::min(1.0f, hsv.z));
    return hsv_to_rgb(hsv);
}

// Cache management
ImVec4 ThemeManager::get_cached_color(const std::string& key, const ImVec4& color) {
    if (!enable_caching_) return color;

    auto it = color_cache_.find(key);
    if (it != color_cache_.end()) {
        return it->second;
    }

    color_cache_[key] = color;
    return color;
}

void ThemeManager::cache_color(const std::string& key, const ImVec4& color) {
    if (enable_caching_) {
        color_cache_[key] = color;
    }
}

// File operations
bool ThemeManager::save_theme_to_file(const ThemePalette& theme, const std::string& filepath) const {
    try {
        json j;
        j["name"] = theme.name;
        j["description"] = theme.description;
        j["is_dark_theme"] = theme.is_dark_theme;

        // Colors
        auto color_to_json = [](const ImVec4& color) {
            return std::vector<float>{color.x, color.y, color.z, color.w};
        };

        j["colors"]["primary"] = color_to_json(theme.primary);
        j["colors"]["primary_dark"] = color_to_json(theme.primary_dark);
        j["colors"]["primary_light"] = color_to_json(theme.primary_light);
        j["colors"]["secondary"] = color_to_json(theme.secondary);
        j["colors"]["accent"] = color_to_json(theme.accent);
        j["colors"]["background"] = color_to_json(theme.background);
        j["colors"]["text"] = color_to_json(theme.text);

        // Styling properties
        j["rounding"] = theme.rounding;
        j["border_size"] = theme.border_size;
        j["frame_padding"] = theme.frame_padding;

        std::ofstream file(filepath);
        file << j.dump(4);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool ThemeManager::load_theme_from_file(const std::string& filepath, ThemePalette& theme) const {
    try {
        std::ifstream file(filepath);
        json j;
        file >> j;

        theme.name = j.value("name", "Unknown Theme");
        theme.description = j.value("description", "");
        theme.is_dark_theme = j.value("is_dark_theme", true);

        // Colors
        auto json_to_color = [](const json& j_color) {
            std::vector<float> values = j_color;
            if (values.size() >= 4) {
                return ImVec4(values[0], values[1], values[2], values[3]);
            }
            return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        };

        if (j.contains("colors")) {
            const auto& colors = j["colors"];
            theme.primary = json_to_color(colors.value("primary", std::vector<float>{0.26f, 0.59f, 0.98f, 1.0f}));
            theme.secondary = json_to_color(colors.value("secondary", std::vector<float>{0.26f, 0.59f, 0.98f, 1.0f}));
            theme.accent = json_to_color(colors.value("accent", std::vector<float>{0.26f, 0.59f, 0.98f, 1.0f}));
            theme.background = json_to_color(colors.value("background", std::vector<float>{0.15f, 0.15f, 0.15f, 1.0f}));
            theme.text = json_to_color(colors.value("text", std::vector<float>{0.9f, 0.9f, 0.9f, 1.0f}));
        }

        // Styling properties
        theme.rounding = j.value("rounding", 4.0f);
        theme.border_size = j.value("border_size", 1.0f);
        theme.frame_padding = j.value("frame_padding", 4.0f);

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool ThemeManager::save_config_to_file(const std::string& filepath) const {
    try {
        json j;
        j["current_theme_id"] = config_.current_theme_id;
        j["auto_switch"] = config_.auto_switch;
        j["animation_speed"] = config_.animation_speed;
        j["enable_animations"] = config_.enable_animations;
        j["enable_gradients"] = config_.enable_gradients;
        j["enable_shadows"] = config_.enable_shadows;
        j["enable_custom_cursors"] = config_.enable_custom_cursors;
        j["ribbon_compact_mode"] = config_.ribbon_compact_mode;
        j["settings_show_descriptions"] = config_.settings_show_descriptions;
        j["metrics_show_charts"] = config_.metrics_show_charts;
        j["validation_show_inline"] = config_.validation_show_inline;

        std::ofstream file(filepath);
        file << j.dump(4);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool ThemeManager::load_config_from_file(const std::string& filepath) {
    try {
        std::ifstream file(filepath);
        if (!file.is_open()) return false;

        json j;
        file >> j;

        config_.current_theme_id = j.value("current_theme_id", "professional_dark");
        config_.auto_switch = j.value("auto_switch", false);
        config_.animation_speed = j.value("animation_speed", 1.0f);
        config_.enable_animations = j.value("enable_animations", true);
        config_.enable_gradients = j.value("enable_gradients", true);
        config_.enable_shadows = j.value("enable_shadows", true);
        config_.enable_custom_cursors = j.value("enable_custom_cursors", true);
        config_.ribbon_compact_mode = j.value("ribbon_compact_mode", false);
        config_.settings_show_descriptions = j.value("settings_show_descriptions", true);
        config_.metrics_show_charts = j.value("metrics_show_charts", true);
        config_.validation_show_inline = j.value("validation_show_inline", true);

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// ThemePresets Implementation
ThemePalette ThemePresets::get_professional_dark() {
    ThemePalette theme;
    theme.name = "Professional Dark";
    theme.description = "Dark theme with professional blue accent colors";
    theme.is_dark_theme = true;

    // Primary colors
    theme.primary = ImVec4(0.26f, 0.59f, 0.98f, 1.0f);      // Blue
    theme.primary_dark = ImVec4(0.18f, 0.42f, 0.76f, 1.0f);
    theme.primary_light = ImVec4(0.35f, 0.72f, 1.0f, 1.0f);

    // Background colors
    theme.background = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    theme.background_dark = ImVec4(0.10f, 0.10f, 0.10f, 1.0f);
    theme.background_light = ImVec4(0.20f, 0.20f, 0.20f, 1.0f);
    theme.background_popup = ImVec4(0.22f, 0.22f, 0.22f, 1.0f);

    // Text colors
    theme.text = ImVec4(0.90f, 0.90f, 0.90f, 1.0f);
    theme.text_disabled = ImVec4(0.50f, 0.50f, 0.50f, 1.0f);
    theme.text_heading = ImVec4(0.95f, 0.95f, 0.95f, 1.0f);
    theme.text_link = theme.primary;

    // Border colors
    theme.border = ImVec4(0.25f, 0.25f, 0.25f, 0.50f);
    theme.border_active = theme.primary;
    theme.border_focus = ImVec4(0.40f, 0.70f, 1.0f, 1.0f);

    // Button colors
    theme.button = ImVec4(0.20f, 0.20f, 0.20f, 1.0f);
    theme.button_hover = ImVec4(0.30f, 0.30f, 0.30f, 1.0f);
    theme.button_active = ImVec4(0.35f, 0.35f, 0.35f, 1.0f);
    theme.button_disabled = ImVec4(0.15f, 0.15f, 0.15f, 0.50f);

    // Header colors
    theme.header = ImVec4(0.18f, 0.18f, 0.18f, 1.0f);
    theme.header_hover = ImVec4(0.25f, 0.25f, 0.25f, 1.0f);
    theme.header_active = ImVec4(0.30f, 0.30f, 0.30f, 1.0f);

    // Status colors
    theme.status_ready = theme.primary;
    theme.status_busy = ImVec4(1.00f, 0.60f, 0.20f, 1.0f);  // Orange
    theme.status_error = ImVec4(0.80f, 0.20f, 0.20f, 1.0f);   // Red
    theme.status_warning = ImVec4(1.00f, 0.80f, 0.20f, 1.0f); // Yellow
    theme.status_success = ImVec4(0.20f, 0.80f, 0.20f, 1.0f); // Green

    // Styling properties
    theme.rounding = 4.0f;
    theme.border_size = 1.0f;
    theme.frame_padding = 4.0f;
    theme.item_spacing = 8.0f;
    theme.item_inner_spacing = 4.0f;
    theme.indent_spacing = 21.0f;
    theme.scrollbar_size = 14.0f;
    theme.grab_min_size = 10.0f;

    return theme;
}

ThemePalette ThemePresets::get_professional_light() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Professional Light";
    theme.description = "Light theme with professional blue accent colors";
    theme.is_dark_theme = false;

    // Invert background/text
    theme.background = ImVec4(0.95f, 0.95f, 0.95f, 1.0f);
    theme.background_dark = ImVec4(0.85f, 0.85f, 0.85f, 1.0f);
    theme.background_light = ImVec4(0.98f, 0.98f, 0.98f, 1.0f);
    theme.background_popup = ImVec4(0.90f, 0.90f, 0.90f, 1.0f);

    theme.text = ImVec4(0.10f, 0.10f, 0.10f, 1.0f);
    theme.text_disabled = ImVec4(0.50f, 0.50f, 0.50f, 1.0f);
    theme.text_heading = ImVec4(0.05f, 0.05f, 0.05f, 1.0f);

    // Adjust other colors for light theme
    theme.border = ImVec4(0.60f, 0.60f, 0.60f, 0.50f);
    theme.header = ImVec4(0.85f, 0.85f, 0.85f, 1.0f);
    theme.header_hover = ImVec4(0.75f, 0.75f, 0.75f, 1.0f);
    theme.header_active = ImVec4(0.70f, 0.70f, 0.70f, 1.0f);

    theme.button = ImVec4(0.85f, 0.85f, 0.85f, 1.0f);
    theme.button_hover = ImVec4(0.75f, 0.75f, 0.75f, 1.0f);
    theme.button_active = ImVec4(0.70f, 0.70f, 0.70f, 1.0f);

    return theme;
}

ThemePalette ThemePresets::get_modern_dark() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Modern Dark";
    theme.description = "Modern dark theme with purple accent colors";
    theme.primary = ImVec4(0.60f, 0.40f, 0.80f, 1.0f);  // Purple
    theme.primary_dark = ImVec4(0.45f, 0.30f, 0.60f, 1.0f);
    theme.primary_light = ImVec4(0.75f, 0.55f, 0.95f, 1.0f);
    theme.rounding = 6.0f;
    return theme;
}

ThemePalette ThemePresets::get_modern_light() {
    ThemePalette theme = get_professional_light();
    theme.name = "Modern Light";
    theme.description = "Modern light theme with purple accent colors";
    theme.primary = ImVec4(0.60f, 0.40f, 0.80f, 1.0f);  // Purple
    theme.primary_dark = ImVec4(0.45f, 0.30f, 0.60f, 1.0f);
    theme.primary_light = ImVec4(0.75f, 0.55f, 0.95f, 1.0f);
    theme.rounding = 6.0f;
    return theme;
}

ThemePalette ThemePresets::get_high_contrast_dark() {
    ThemePalette theme = get_professional_dark();
    theme.name = "High Contrast Dark";
    theme.description = "High contrast dark theme for accessibility";
    theme.background = ImVec4(0.00f, 0.00f, 0.00f, 1.0f);
    theme.text = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
    theme.primary = ImVec4(1.00f, 1.00f, 0.00f, 1.0f);  // Yellow
    theme.border = ImVec4(1.00f, 1.00f, 1.00f, 0.80f);
    theme.rounding = 2.0f;
    return theme;
}

ThemePalette ThemePresets::get_high_contrast_light() {
    ThemePalette theme = get_professional_light();
    theme.name = "High Contrast Light";
    theme.description = "High contrast light theme for accessibility";
    theme.background = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
    theme.text = ImVec4(0.00f, 0.00f, 0.00f, 1.0f);
    theme.primary = ImVec4(0.00f, 0.00f, 1.00f, 1.0f);  // Blue
    theme.border = ImVec4(0.00f, 0.00f, 0.00f, 0.80f);
    theme.rounding = 2.0f;
    return theme;
}

ThemePalette ThemePresets::get_orca_slicer_dark() {
    ThemePalette theme = get_professional_dark();
    theme.name = "OrcaSlicer Dark";
    theme.description = "Dark theme inspired by OrcaSlicer";
    theme.primary = ImVec4(0.13f, 0.59f, 0.95f, 1.0f);  // Orca Blue
    theme.primary_dark = ImVec4(0.10f, 0.45f, 0.75f, 1.0f);
    theme.primary_light = ImVec4(0.20f, 0.70f, 1.00f, 1.0f);
    theme.rounding = 4.0f;
    theme.border_size = 1.0f;
    return theme;
}

ThemePalette ThemePresets::get_orca_slicer_light() {
    ThemePalette theme = get_professional_light();
    theme.name = "OrcaSlicer Light";
    theme.description = "Light theme inspired by OrcaSlicer";
    theme.primary = ImVec4(0.13f, 0.59f, 0.95f, 1.0f);  // Orca Blue
    theme.primary_dark = ImVec4(0.10f, 0.45f, 0.75f, 1.0f);
    theme.primary_light = ImVec4(0.20f, 0.70f, 1.00f, 1.0f);
    theme.rounding = 4.0f;
    theme.border_size = 1.0f;
    return theme;
}

ThemePalette ThemePresets::get_prusa_slicer_dark() {
    ThemePalette theme = get_professional_dark();
    theme.name = "PrusaSlicer Dark";
    theme.description = "Dark theme inspired by PrusaSlicer";
    theme.primary = ImVec4(1.00f, 0.35f, 0.30f, 1.0f);  // Prusa Orange
    theme.primary_dark = ImVec4(0.80f, 0.25f, 0.20f, 1.0f);
    theme.primary_light = ImVec4(1.00f, 0.50f, 0.45f, 1.0f);
    theme.rounding = 4.0f;
    return theme;
}

ThemePalette ThemePresets::get_cura_dark() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Cura Dark";
    theme.description = "Dark theme inspired by Ultimaker Cura";
    theme.primary = ImVec4(0.90f, 0.30f, 0.24f, 1.0f);  // Ultimaker Red
    theme.primary_dark = ImVec4(0.70f, 0.20f, 0.15f, 1.0f);
    theme.primary_light = ImVec4(1.00f, 0.45f, 0.40f, 1.0f);
    theme.rounding = 4.0f;
    return theme;
}

ThemePalette ThemePresets::get_custom_blue() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Custom Blue";
    theme.description = "Custom blue theme";
    theme.primary = ImVec4(0.20f, 0.60f, 0.95f, 1.0f);  // Bright Blue
    return theme;
}

ThemePalette ThemePresets::get_custom_green() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Custom Green";
    theme.description = "Custom green theme";
    theme.primary = ImVec4(0.20f, 0.80f, 0.40f, 1.0f);  // Green
    return theme;
}

ThemePalette ThemePresets::get_custom_purple() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Custom Purple";
    theme.description = "Custom purple theme";
    theme.primary = ImVec4(0.70f, 0.40f, 0.90f, 1.0f);  // Purple
    return theme;
}

ThemePalette ThemePresets::get_custom_orange() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Custom Orange";
    theme.description = "Custom orange theme";
    theme.primary = ImVec4(1.00f, 0.60f, 0.20f, 1.0f);  // Orange
    return theme;
}

// Special themes
ThemePalette ThemePresets::get_halloween_theme() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Halloween";
    theme.description = "Halloween theme with orange and black";
    theme.primary = ImVec4(1.00f, 0.60f, 0.20f, 1.0f);  // Orange
    theme.primary_dark = ImVec4(0.80f, 0.40f, 0.10f, 1.0f);
    theme.primary_light = ImVec4(1.00f, 0.75f, 0.40f, 1.0f);
    theme.rounding = 8.0f;
    return theme;
}

ThemePalette ThemePresets::get_holiday_theme() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Holiday";
    theme.description = "Holiday theme with red and green";
    theme.primary = ImVec4(0.80f, 0.20f, 0.20f, 1.0f);  // Red
    theme.primary_dark = ImVec4(0.60f, 0.10f, 0.10f, 1.0f);
    theme.primary_light = ImVec4(1.00f, 0.40f, 0.40f, 1.0f);
    theme.rounding = 8.0f;
    return theme;
}

ThemePalette ThemePresets::get_retro_theme() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Retro";
    theme.description = "Retro theme with neon colors";
    theme.primary = ImVec4(0.00f, 1.00f, 0.50f, 1.0f);  // Neon Green
    theme.primary_dark = ImVec4(0.00f, 0.70f, 0.30f, 1.0f);
    theme.primary_light = ImVec4(0.40f, 1.00f, 0.70f, 1.0f);
    theme.rounding = 0.0f;
    theme.border_size = 2.0f;
    return theme;
}

ThemePalette ThemePresets::get_minimal_theme() {
    ThemePalette theme = get_professional_dark();
    theme.name = "Minimal";
    theme.description = "Minimal theme with monochrome colors";
    theme.primary = ImVec4(0.70f, 0.70f, 0.70f, 1.0f);  // Gray
    theme.primary_dark = ImVec4(0.50f, 0.50f, 0.50f, 1.0f);
    theme.primary_light = ImVec4(0.85f, 0.85f, 0.85f, 1.0f);
    theme.rounding = 0.0f;
    theme.border_size = 1.0f;
    return theme;
}

// ThemeSelectorWidget Implementation
ThemeSelectorWidget::ThemeSelectorWidget() = default;
ThemeSelectorWidget::~ThemeSelectorWidget() = default;

void ThemeSelectorWidget::render() {
    if (!theme_manager_) return;

    if (show_search_) {
        render_theme_search();
    }

    if (compact_mode_) {
        render_theme_dropdown();
    } else {
        render_theme_grid();
    }
}

void ThemeSelectorWidget::render_theme_grid() {
    auto& themes = theme_manager_->get_available_themes();

    ImGui::Text("Select Theme:");
    ImGui::SameLine();
    ImGui::TextDisabled("(Hover for preview)");

    ImGui::BeginChild("ThemeGrid", ImVec2(0, 150), true, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    int columns = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / 120));
    ImGui::Columns(columns, nullptr, false);

    for (const auto& [id, theme] : themes) {
        if (!search_filter_.empty() && !theme_matches_search(theme)) {
            continue;
        }

        ImGui::PushID(id.c_str());

        bool is_current = (theme_manager_->get_current_theme().name == theme.name);

        if (ImGui::Selectable(theme.name.c_str(), is_current, ImGuiSelectableFlags_None, ImVec2(100, 80))) {
            theme_manager_->apply_theme(id);
        }

        if (ImGui::IsItemHovered() && show_previews_) {
            render_theme_preview(theme);
        }

        if (is_current) {
            ImGui::SameLine();
            ImGui::Text("✓");
        }

        ImGui::NextColumn();
        ImGui::PopID();
    }

    ImGui::Columns(1);
    ImGui::EndChild();
}

void ThemeSelectorWidget::render_theme_dropdown() {
    auto& themes = theme_manager_->get_available_themes();
    const auto& current_theme = theme_manager_->get_current_theme();

    if (ImGui::BeginCombo("Theme", current_theme.name.c_str())) {
        for (const auto& [id, theme] : themes) {
            bool is_selected = (current_theme.name == theme.name);
            if (ImGui::Selectable(theme.name.c_str(), is_selected)) {
                theme_manager_->apply_theme(id);
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

void ThemeSelectorWidget::render_theme_preview(const ThemePalette& theme) {
    ImGui::SetNextWindowSize(ImVec2(200, 150));
    ImGui::SetNextWindowPos(ImGui::GetMousePos());

    ImGui::BeginTooltip();
    ImGui::Text("%s", theme.name.c_str());
    ImGui::TextDisabled("%s", theme.description.c_str());

    // Color preview
    ImGui::Separator();
    ImGui::Text("Color Palette:");

    ImVec2 color_size = ImVec2(30, 20);
    ImGui::ColorButton("Primary", theme.primary, ImGuiColorEditFlags_NoTooltip, color_size);
    ImGui::SameLine();
    ImGui::ColorButton("Secondary", theme.primary, ImGuiColorEditFlags_NoTooltip, color_size);
    ImGui::SameLine();
    ImGui::ColorButton("Accent", theme.accent, ImGuiColorEditFlags_NoTooltip, color_size);

    ImGui::EndTooltip();
}

void ThemeSelectorWidget::render_theme_search() {
    ImGui::Text("Search Themes:");
    ImGui::SameLine();

    if (ImGui::InputText("##ThemeSearch", &search_filter_, ImGuiInputTextFlags_EnterReturnsTrue)) {
        // Search updated
    }

    if (!search_filter_.empty()) {
        ImGui::SameLine();
        if (ImGui::Button("Clear")) {
            search_filter_.clear();
        }
    }
}

bool ThemeSelectorWidget::theme_matches_search(const ThemePalette& theme) const {
    std::string search_lower = search_filter_;
    std::transform(search_lower.begin(), search_lower.end(), search_lower.begin(), ::tolower);

    std::string name_lower = theme.name;
    std::transform(name_lower.begin(), name_lower.end(), name_lower.begin(), ::tolower);

    std::string desc_lower = theme.description;
    std::transform(desc_lower.begin(), desc_lower.end(), desc_lower.begin(), ::tolower);

    return name_lower.find(search_lower) != std::string::npos ||
           desc_lower.find(search_lower) != std::string::npos;
}

// ThemeUtils Implementation
std::string ThemeUtils::color_to_hex(const ImVec4& color) {
    std::stringstream ss;
    ss << "#" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(color.x * 255)
       << std::setw(2) << static_cast<int>(color.y * 255)
       << std::setw(2) << static_cast<int>(color.z * 255)
       << std::setw(2) << static_cast<int>(color.w * 255);
    return ss.str();
}

ImVec4 ThemeUtils::hex_to_color(const std::string& hex) {
    ImVec4 color(1.0f, 1.0f, 1.0f, 1.0f);

    if (hex.empty() || hex[0] != '#') return color;

    std::string hex_value = hex.substr(1);
    if (hex_value.length() == 6) {
        // RGB format
        color.x = std::stoi(hex_value.substr(0, 2), nullptr, 16) / 255.0f;
        color.y = std::stoi(hex_value.substr(2, 2), nullptr, 16) / 255.0f;
        color.z = std::stoi(hex_value.substr(4, 2), nullptr, 16) / 255.0f;
        color.w = 1.0f;
    } else if (hex_value.length() == 8) {
        // RGBA format
        color.x = std::stoi(hex_value.substr(0, 2), nullptr, 16) / 255.0f;
        color.y = std::stoi(hex_value.substr(2, 2), nullptr, 16) / 255.0f;
        color.z = std::stoi(hex_value.substr(4, 2), nullptr, 16) / 255.0f;
        color.w = std::stoi(hex_value.substr(6, 2), nullptr, 16) / 255.0f;
    }

    return color;
}

ImVec4 ThemeUtils::rgb_to_vec4(float r, float g, float b, float a) {
    return ImVec4(r, g, b, a);
}

std::vector<float> ThemeUtils::color_to_vec(const ImVec4& color) {
    return {color.x, color.y, color.z, color.w};
}

ImVec4 ThemeUtils::vec_to_color(const std::vector<float>& vec) {
    if (vec.size() >= 4) {
        return ImVec4(vec[0], vec[1], vec[2], vec[3]);
    } else if (vec.size() >= 3) {
        return ImVec4(vec[0], vec[1], vec[2], 1.0f);
    }
    return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
}

ImVec4 ThemeUtils::lighten_color(const ImVec4& color, float amount) {
    return ImVec4(
        std::min(1.0f, color.x + amount),
        std::min(1.0f, color.y + amount),
        std::min(1.0f, color.z + amount),
        color.w
    );
}

ImVec4 ThemeUtils::darken_color(const ImVec4& color, float amount) {
    return ImVec4(
        std::max(0.0f, color.x - amount),
        std::max(0.0f, color.y - amount),
        std::max(0.0f, color.z - amount),
        color.w
    );
}

ImVec4 ThemeUtils::saturate_color(const ImVec4& color, float amount) {
    // Simple saturation adjustment
    float gray = (color.x + color.y + color.z) / 3.0f;
    return ImVec4(
        gray + (color.x - gray) * amount,
        gray + (color.y - gray) * amount,
        gray + (color.z - gray) * amount,
        color.w
    );
}

ImVec4 ThemeUtils::desaturate_color(const ImVec4& color, float amount) {
    return saturate_color(color, 1.0f - amount);
}

ImVec4 ThemeUtils::invert_color(const ImVec4& color) {
    return ImVec4(1.0f - color.x, 1.0f - color.y, 1.0f - color.z, color.w);
}

ImVec4 ThemeUtils::grayscale_color(const ImVec4& color) {
    float gray = (color.x * 0.299f + color.y * 0.587f + color.z * 0.114f);
    return ImVec4(gray, gray, gray, color.w);
}

float ThemeUtils::get_luminance(const ImVec4& color) {
    return (color.x * 0.299f + color.y * 0.587f + color.z * 0.114f);
}

float ThemeUtils::get_saturation(const ImVec4& color) {
    float max = std::max({color.x, color.y, color.z});
    float min = std::min({color.x, color.y, color.z});
    float delta = max - min;

    if (delta == 0) return 0.0f;

    float sum = max + min;
    return (sum <= 1.0f) ? delta / sum : delta / (2.0f - sum);
}

bool ThemeUtils::is_dark_color(const ImVec4& color) {
    return get_luminance(color) < 0.5f;
}

bool ThemeUtils::is_light_color(const ImVec4& color) {
    return !is_dark_color(color);
}

float ThemeUtils::get_contrast_ratio(const ImVec4& color1, const ImVec4& color2) {
    float l1 = get_luminance(color1);
    float l2 = get_luminance(color2);

    if (l1 > l2) {
        return (l1 + 0.05f) / (l2 + 0.05f);
    } else {
        return (l2 + 0.05f) / (l1 + 0.05f);
    }
}

ImVec4 ThemeUtils::get_readable_text_color(const ImVec4& background_color) {
    float luminance = get_luminance(background_color);
    return luminance > 0.5f ? ImVec4(0.0f, 0.0f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
}

ImVec4 ThemeUtils::get_highlight_color(const ImVec4& base_color) {
    return lighten_color(base_color, 0.2f);
}

ImVec4 ThemeUtils::get_shadow_color(const ImVec4& base_color) {
    return darken_color(base_color, 0.2f);
}

ImVec4 ThemeUtils::lerp_color(const ImVec4& color1, const ImVec4& color2, float t) {
    return ImVec4(
        color1.x + (color2.x - color1.x) * t,
        color1.y + (color2.y - color1.y) * t,
        color1.z + (color2.z - color1.z) * t,
        color1.w + (color2.w - color1.w) * t
    );
}

ImVec4 ThemeUtils::ease_in_color(const ImVec4& color1, const ImVec4& color2, float t) {
    float eased_t = t * t;
    return lerp_color(color1, color2, eased_t);
}

ImVec4 ThemeUtils::ease_out_color(const ImVec4& color1, const ImVec4& color2, float t) {
    float eased_t = 1.0f - (1.0f - t) * (1.0f - t);
    return lerp_color(color1, color2, eased_t);
}

ImVec4 ThemeUtils::ease_in_out_color(const ImVec4& color1, const ImVec4& color2, float t) {
    float eased_t = (t < 0.5f) ? 2.0f * t * t : 1.0f - 2.0f * (1.0f - t) * (1.0f - t);
    return lerp_color(color1, color2, eased_t);
}

} // namespace theme
} // namespace gui
} // namespace turbo_snail