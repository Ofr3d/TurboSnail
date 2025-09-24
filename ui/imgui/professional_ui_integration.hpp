/**
 * @file professional_ui_integration.hpp
 * @brief Complete professional UI integration for TurboSnail 3D Slicer
 *
 * This file integrates all UI components into a cohesive professional interface
 * matching OrcaSlicer quality with TurboSnail enhancements.
 */

#pragma once

#include <imgui.h>
#include <memory>
#include <string>
#include <functional>
#include <chrono>

// TurboSnail includes
#include "../modern_dashboard.hpp"
#include "advanced_metrics_panel.hpp"
#include "top_ribbon_system.hpp"
#include "complete_tabbed_settings.hpp"
#include "model_viewer_3d.hpp"
#include "theme_manager.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../engine/geometry/geometry_types.hpp"

namespace turbo_snail {
namespace gui {
namespace professional {

/**
 * @brief Professional UI layout configuration
 */
struct UILayout {
    float sidebar_width = 250.0f;
    float right_panel_width = 320.0f;
    float top_ribbon_height = 80.0f;
    float bottom_status_height = 24.0f;
    float min_window_width = 1200.0f;
    float min_window_height = 800.0f;

    // Layout modes
    enum class Mode {
        DEFAULT,        // Standard layout with all panels
        COMPACT,        // Minimized sidebar and panels
        FULLSCREEN,     // Fullscreen 3D view
        FOCUS           // Focus on specific panel
    };

    Mode current_mode = Mode::DEFAULT;
    bool sidebar_visible = true;
    bool right_panel_visible = true;
    bool top_ribbon_visible = true;
    bool status_bar_visible = true;
};

/**
 * @brief Professional UI state management
 */
struct ProfessionalUIState {
    // Application state
    bool is_initialized = false;
    bool is_model_loaded = false;
    bool is_slicing = false;
    bool is_slicing_complete = false;
    bool has_unsaved_changes = false;

    // UI component states
    UILayout layout;
    std::string active_tab = "quality";
    std::string current_status = "Ready";
    float status_progress = 0.0f;

    // Performance tracking
    float fps = 0.0f;
    float frame_time = 0.0f;
    std::chrono::steady_clock::time_point last_frame_time;

    // Model data
    geometry::Mesh current_mesh;
    geometry::Mesh::BoundingBox model_bounds;
    int triangle_count = 0;
    int vertex_count = 0;
    std::string model_path;
    std::string model_name;

    // Slicing data
    config::PrintConfig print_config;
    std::string output_gcode_path;

    // Theme and styling
    int current_theme = 0;
    bool dark_mode = true;
    float ui_scale = 1.0f;
};

/**
 * @brief Complete professional UI integration
 *
 * This class integrates all UI components into a cohesive professional interface
 * with proper layout management, event handling, and state synchronization.
 */
class ProfessionalUIIntegration {
public:
    ProfessionalUIIntegration();
    ~ProfessionalUIIntegration();

    // Main rendering
    void render(HWND hwnd, float window_width, float window_height);
    void initialize(HWND hwnd);
    void shutdown();

    // Layout management
    void set_layout_mode(UILayout::Mode mode);
    void toggle_sidebar();
    void toggle_right_panel();
    void toggle_top_ribbon();
    void toggle_status_bar();

    // Model management
    bool load_model(const std::string& filepath);
    bool unload_model();
    void update_model_display();

    // Slicing management
    void start_slicing();
    void stop_slicing();
    void on_slicing_complete();
    void on_slicing_progress(float progress);

    // Settings management
    void apply_settings();
    void reset_settings();
    void load_preset(const std::string& preset_name);
    void save_preset(const std::string& preset_name);

    // Theme management
    void set_theme(int theme_index);
    void set_dark_mode(bool enabled);
    void set_ui_scale(float scale);

    // Performance monitoring
    void update_performance_metrics(float fps, float frame_time);
    void update_system_info();

    // Event callbacks
    void set_on_model_loaded(std::function<void(const std::string&)> callback);
    void set_on_slicing_started(std::function<void()> callback);
    void set_on_slicing_complete(std::function<void()> callback);
    void set_on_settings_changed(std::function<void()> callback);
    void set_on_theme_changed(std::function<void(int)> callback);

    // State access
    const ProfessionalUIState& get_state() const { return state_; }
    bool is_model_loaded() const { return state_.is_model_loaded; }
    bool is_slicing() const { return state_.is_slicing; }
    const geometry::Mesh& get_current_mesh() const { return state_.current_mesh; }
    const config::PrintConfig& get_print_config() const { return state_.print_config; }

private:
    // Core state
    ProfessionalUIState state_;
    HWND hwnd_;

    // UI Components
    std::unique_ptr<metrics::AdvancedMetricsPanel> metrics_panel_;
    std::unique_ptr<ribbon::TopRibbonSystem> ribbon_system_;
    std::unique_ptr<settings::CompleteTabbedSettings> tabbed_settings_;
    std::unique_ptr<viewer3d::ModelViewer3D> model_viewer_;
    std::unique_ptr<ThemeManager> theme_manager_;

    // Layout calculation
    void calculate_layout(float window_width, float window_height);
    void render_main_workspace();
    void render_sidebar();
    void render_right_panel();
    void render_status_bar();

    // Component rendering
    void render_top_ribbon();
    void render_model_viewer();
    void render_metrics_panel();
    void render_settings_panel();
    void render_file_browser();
    void render_tool_palette();

    // Event handling
    void handle_keyboard_input();
    void handle_mouse_input();
    void handle_drag_drop();

    // State synchronization
    void sync_ui_state();
    void update_status_message(const std::string& message, float progress = -1.0f);
    void refresh_all_panels();

    // Performance optimization
    void update_performance_optimization();
    void manage_memory_usage();
    void optimize_rendering();

    // Helper methods
    ImVec2 get_available_workspace_size() const;
    bool validate_current_layout() const;
    void save_ui_state();
    void load_ui_state();

    // Callback functions
    std::function<void(const std::string&)> on_model_loaded_;
    std::function<void()> on_slicing_started_;
    std::function<void()> on_slicing_complete_;
    std::function<void()> on_settings_changed_;
    std::function<void(int)> on_theme_changed_;

    // Performance tracking
    std::chrono::steady_clock::time_point last_performance_update_;
    float average_fps_ = 0.0f;
    float average_frame_time_ = 0.0f;

    // Layout cache
    struct LayoutCache {
        ImVec2 sidebar_pos;
        ImVec2 sidebar_size;
        ImVec2 right_panel_pos;
        ImVec2 right_panel_size;
        ImVec2 workspace_pos;
        ImVec2 workspace_size;
        ImVec2 status_bar_pos;
        ImVec2 status_bar_size;
        bool is_valid = false;
    } layout_cache_;
};

/**
 * @brief Professional UI factory
 */
class ProfessionalUIFactory {
public:
    static std::unique_ptr<ProfessionalUIIntegration> create_ui();
    static void configure_default_settings(ProfessionalUIIntegration& ui);
    static void setup_default_themes(ProfessionalUIIntegration& ui);
    static void initialize_default_callbacks(ProfessionalUIIntegration& ui);
};

/**
 * @brief Professional UI utilities
 */
class ProfessionalUIUtils {
public:
    // Layout helpers
    static ImVec2 calculate_panel_size(const ImVec2& window_size, float width_ratio);
    static ImVec2 calculate_panel_position(const ImVec2& window_size, const ImVec2& panel_size, bool is_right = false);

    // Styling helpers
    static void apply_professional_styling();
    static void setup_professional_fonts();
    static void configure_professional_colors();

    // Performance helpers
    static bool should_optimize_rendering(int triangle_count);
    static int calculate_lod_level(int triangle_count, float distance);
    static float calculate_optimal_refresh_rate(float current_fps);

    // State helpers
    static std::string format_file_size(size_t bytes);
    static std::string format_duration(std::chrono::milliseconds duration);
    static std::string get_status_icon(const std::string& status);

    // Validation helpers
    static bool validate_window_size(float width, float height);
    static bool validate_model_dimensions(const geometry::Mesh::BoundingBox& bounds);
    static bool validate_print_config(const config::PrintConfig& config);
};

/**
 * @brief Professional UI configuration
 */
struct ProfessionalUIConfig {
    // Window settings
    int default_width = 1400;
    int default_height = 900;
    bool start_maximized = false;

    // Performance settings
    bool enable_vsync = true;
    int target_fps = 60;
    bool enable_msaa = true;
    int msaa_samples = 4;

    // Feature settings
    bool enable_advanced_metrics = true;
    bool enable_real_time_validation = true;
    bool enable_auto_refresh = true;
    bool enable_tooltips = true;
    bool enable_animations = true;

    // Default theme
    int default_theme = 0;
    bool default_dark_mode = true;
    float default_ui_scale = 1.0f;

    // Layout settings
    UILayout::Mode default_layout_mode = UILayout::Mode::DEFAULT;
    bool default_sidebar_visible = true;
    bool default_right_panel_visible = true;
    bool default_top_ribbon_visible = true;
    bool default_status_bar_visible = true;
};

/**
 * @brief Professional UI manager
 *
 * Singleton manager for the professional UI system
 */
class ProfessionalUIManager {
public:
    static ProfessionalUIManager& get_instance();

    bool initialize(HWND hwnd, const ProfessionalUIConfig& config = ProfessionalUIConfig());
    void shutdown();

    ProfessionalUIIntegration* get_ui() { return ui_.get(); }
    const ProfessionalUIConfig& get_config() const { return config_; }

    void set_config(const ProfessionalUIConfig& config);
    void save_config();
    void load_config();

private:
    ProfessionalUIManager() = default;
    ~ProfessionalUIManager() = default;

    ProfessionalUIManager(const ProfessionalUIManager&) = delete;
    ProfessionalUIManager& operator=(const ProfessionalUIManager&) = delete;

    std::unique_ptr<ProfessionalUIIntegration> ui_;
    ProfessionalUIConfig config_;
    bool initialized_ = false;
};

} // namespace professional
} // namespace gui
} // namespace turbo_snail