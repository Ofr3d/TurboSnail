/**
 * @file professional_main_window.hpp
 * @brief Professional main window that integrates all UI components
 *
 * This is the unified main window system that brings together all UI components
 * into a cohesive professional interface for TurboSnail.
 */

#pragma once

#include <windows.h>
#include <d3d11.h>
#include <memory>
#include <string>
#include <functional>

#include "component_registry.hpp"
#include "layout_manager.hpp"
#include "professional_ui_integration.hpp"
#include "complete_tabbed_settings.hpp"
#include "top_ribbon_system.hpp"
#include "right_metrics_panel.hpp"
#include "theme_manager.hpp"
#include "../application/slicer_app.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../utils/logging.hpp"

namespace turbo_snail {
namespace gui {
namespace professional {

/**
 * @brief Window configuration for ProfessionalMainWindow
 */
struct ProfessionalWindowConfig {
    std::string window_title = "TurboSnail - Professional 3D Slicer";
    ImVec2 window_size = ImVec2(1400, 900);
    ImVec2 min_window_size = ImVec2(800, 600);
    bool start_maximized = false;
    bool enable_d3d11_debug = false;
    bool enable_vsync = true;
    bool enable_fullscreen = false;
    bool enable_responsive_layout = true;
    LayoutConfig::Mode default_layout_mode = LayoutConfig::Mode::DEFAULT;
};

/**
 * @brief Application state for ProfessionalMainWindow
 */
struct ProfessionalWindowState {
    // Core state
    bool initialized = false;
    bool running = false;
    bool should_exit = false;

    // Window state
    HWND hwnd = nullptr;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGISwapChain* swap_chain = nullptr;
    ID3D11RenderTargetView* render_target_view = nullptr;

    // Model state
    bool model_loaded = false;
    std::string current_model_file;
    geometry::Mesh current_mesh;
    int triangle_count = 0;
    int vertex_count = 0;

    // Slicing state
    bool slicing_in_progress = false;
    bool slicing_complete = false;
    std::string current_gcode_file;
    config::PrintConfig print_config;

    // Performance tracking
    float fps = 0.0f;
    float frame_time = 0.0f;
    int frame_count = 0;
    std::chrono::steady_clock::time_point last_fps_update;
    std::chrono::steady_clock::time_point last_frame_time;

    // UI state
    bool show_demo = false;
    bool show_metrics = true;
    bool show_settings = true;
    bool show_help = false;
    std::string status_message = "Ready";
    float status_progress = 0.0f;

    // Component states
    int current_theme = 0;
    LayoutConfig::Mode current_layout_mode = LayoutConfig::Mode::DEFAULT;
};

/**
 * @brief Professional main window for TurboSnail
 *
 * This class integrates all UI components into a unified professional interface
 * with proper lifecycle management, event handling, and component communication.
 */
class ProfessionalMainWindow : public UIComponent {
public:
    ProfessionalMainWindow(const ProfessionalWindowConfig& config = ProfessionalWindowConfig());
    ~ProfessionalMainWindow();

    // UIComponent interface implementation
    bool initialize() override;
    void shutdown() override;
    void render() override;
    void update(float delta_time) override;
    bool is_initialized() const override { return state_.initialized; }
    const std::string& get_name() const override { return name_; }
    const std::string& get_type() const override { return type_; }
    void handle_event(const std::string& event_type, const void* event_data) override;

    // Main window lifecycle
    bool create_window();
    int run_message_loop();
    void close_window();

    // Window operations
    void set_window_title(const std::string& title);
    void resize_window(int width, int height);
    void maximize_window();
    void minimize_window();
    void restore_window();
    void toggle_fullscreen();

    // Model operations
    bool load_model(const std::string& filepath);
    bool unload_model();
    bool reload_model();
    const std::string& get_current_model_file() const { return state_.current_model_file; }
    bool is_model_loaded() const { return state_.model_loaded; }

    // Slicing operations
    bool start_slicing();
    bool stop_slicing();
    bool export_gcode(const std::string& filepath);
    bool is_slicing() const { return state_.slicing_in_progress; }
    bool is_slicing_complete() const { return state_.slicing_complete; }

    // UI configuration
    void set_theme(int theme_index);
    void set_layout_mode(LayoutConfig::Mode mode);
    void show_panel(const std::string& panel_id);
    void hide_panel(const std::string& panel_id);
    void toggle_panel(const std::string& panel_id);

    // Status and feedback
    void set_status_message(const std::string& message, float progress = -1.0f);
    void show_error_message(const std::string& title, const std::string& message);
    void show_info_message(const std::string& title, const std::string& message);
    void add_notification(const std::string& message, ribbon::SystemNotification::Type type = ribbon::SystemNotification::Type::INFO);

    // Component access
    ComponentRegistry& get_component_registry() { return component_registry_; }
    LayoutManager& get_layout_manager() { return layout_manager_; }
    CompleteTabbedSettings* get_settings_panel() { return settings_panel_.get(); }
    TopRibbonSystem* get_ribbon_system() { return ribbon_system_.get(); }
    metrics::RightMetricsPanel* get_right_metrics_panel() { return right_metrics_panel_.get(); }
    ThemeManager* get_theme_manager() { return theme_manager_.get(); }
    SlicerApp* get_slicer_app() { return slicer_app_.get(); }

    // State access
    const ProfessionalWindowState& get_state() const { return state_; }
    const config::PrintConfig& get_print_config() const { return state_.print_config; }
    const geometry::Mesh& get_current_mesh() const { return state_.current_mesh; }

    // Event callbacks
    void set_on_model_loaded(std::function<void(const std::string&)> callback) { on_model_loaded_ = callback; }
    void set_on_slicing_started(std::function<void()> callback) { on_slicing_started_ = callback; }
    void set_on_slicing_complete(std::function<void()> callback) { on_slicing_complete_ = callback; }
    void set_on_slicing_progress(std::function<void(float)> callback) { on_slicing_progress_ = callback; }
    void set_on_window_closed(std::function<void()> callback) { on_window_closed_ = callback; }

private:
    // Core configuration
    ProfessionalWindowConfig config_;
    ProfessionalWindowState state_;
    utils::Logger& logger_;

    // Component management
    ComponentRegistry component_registry_;
    LayoutManager layout_manager_;

    // Integrated UI components
    std::unique_ptr<SlicerApp> slicer_app_;
    std::unique_ptr<CompleteTabbedSettings> settings_panel_;
    std::unique_ptr<TopRibbonSystem> ribbon_system_;
    std::unique_ptr<metrics::RightMetricsPanel> right_metrics_panel_;
    std::unique_ptr<ThemeManager> theme_manager_;
    std::unique_ptr<ProfessionalUIIntegration> ui_integration_;

    // Component identification
    std::string name_ = "ProfessionalMainWindow";
    std::string type_ = "MainWindow";

    // Callback functions
    std::function<void(const std::string&)> on_model_loaded_;
    std::function<void()> on_slicing_started_;
    std::function<void()> on_slicing_complete_;
    std::function<void(float)> on_slicing_progress_;
    std::function<void()> on_window_closed_;

    // D3D11 initialization
    bool initialize_d3d11();
    void shutdown_d3d11();
    bool create_swap_chain();
    void create_render_target();
    void cleanup_render_target();

    // ImGui initialization
    bool initialize_imgui();
    void shutdown_imgui();

    // Window procedure
    static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handle_window_message(UINT msg, WPARAM wParam, LPARAM lParam);

    // Main rendering loop
    void render_frame();
    void render_main_ui();
    void render_3d_viewport();
    void render_status_bar();
    void render_debug_overlay();

    // Frame timing
    void update_frame_timing();
    void update_performance_metrics();
    float calculate_delta_time();

    // Event handling
    void handle_keyboard_input();
    void handle_mouse_input();
    void handle_file_drop(const std::string& filepath);
    void handle_window_resize(int width, int height);

    // Component integration
    void register_core_components();
    void setup_component_callbacks();
    void initialize_ui_layout();
    void setup_theme_integration();
    void setup_ribbon_integration();
    void setup_settings_integration();
    void setup_metrics_panel_integration();

    // File operations
    std::string show_file_open_dialog();
    std::string show_file_save_dialog(const std::string& default_name = "");
    std::string show_folder_dialog();

    // Slicing integration
    void setup_slicing_callbacks();
    void on_slicing_state_changed(bool in_progress, bool complete, float progress);
    void update_slicing_statistics();

    // Status and notifications
    void update_status_display();
    void show_file_operations_menu();
    void show_view_menu();
    void show_settings_menu();
    void show_help_menu();

    // Layout management
    void update_layout_for_window_size();
    void save_window_state();
    void restore_window_state();

    // Input handling
    void process_input_events();
    void handle_shortcuts();
    bool is_key_pressed(int vkey) const;

    // Utility methods
    ImVec2 get_window_size() const;
    ImVec2 get_content_scale() const;
    bool is_window_focused() const;
    bool is_window_maximized() const;
    void center_window_on_screen();

    // Performance optimization
    void optimize_for_large_models();
    void manage_memory_usage();
    void adjust_rendering_quality();

    // Error handling and recovery
    void handle_d3d11_error(HRESULT hr, const std::string& context);
    void handle_component_error(const std::string& component, const std::string& error);
    void attempt_recovery();

    // Configuration persistence
    bool save_configuration(const std::string& filepath);
    bool load_configuration(const std::string& filepath);
    void save_user_preferences();
    void load_user_preferences();

    // Helper methods for component registration
    void register_layout_panels();
    void setup_panel_renderers();
    void connect_component_events();

    // State synchronization
    void sync_ui_with_slicer_state();
    void sync_slicer_with_ui_state();
    void update_all_component_states();
};

/**
 * @brief Professional main window factory
 */
class ProfessionalMainWindowFactory {
public:
    static std::unique_ptr<ProfessionalMainWindow> create_window(
        const ProfessionalWindowConfig& config = ProfessionalWindowConfig());
    static void configure_default_settings(ProfessionalMainWindow& window);
    static void setup_default_themes(ProfessionalMainWindow& window);
    static void initialize_default_callbacks(ProfessionalMainWindow& window);
};

/**
 * @brief Window event types
 */
struct WindowEvents {
    static constexpr const char* WINDOW_CREATED = "window_created";
    static constexpr const char* WINDOW_DESTROYED = "window_destroyed";
    static constexpr const char* WINDOW_RESIZED = "window_resized";
    static constexpr const char* WINDOW_MOVED = "window_moved";
    static constexpr const char* WINDOW_ACTIVATED = "window_activated";
    static constexpr const char* WINDOW_DEACTIVATED = "window_deactivated";
    static constexpr const char* WINDOW_MINIMIZED = "window_minimized";
    static constexpr const char* WINDOW_MAXIMIZED = "window_maximized";
    static constexpr const char* WINDOW_RESTORED = "window_restored";
    static constexpr const char* WINDOW_FULLSCREEN_TOGGLED = "window_fullscreen_toggled";
};

/**
 * @brief Window event data structures
 */
struct WindowResizeData {
    int old_width;
    int old_height;
    int new_width;
    int new_height;
};

struct WindowMoveData {
    int old_x;
    int old_y;
    int new_x;
    int new_y;
};

/**
 * @brief Global professional main window instance
 */
ProfessionalMainWindow* get_professional_main_window();

/**
 * @brief Register the professional main window component
 */
void register_professional_main_window_component();

} // namespace professional
} // namespace gui
} // namespace turbo_snail