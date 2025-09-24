/**
 * @file gui_application.hpp
 * @brief GUI application class for TurboSnail
 *
 * This class provides a unified interface for GUI operations
 * using the SlicerApp core functionality.
 */

#pragma once

#include <windows.h>
#include <d3d11.h>
#include <memory>
#include <string>
#include <chrono>

#include "slicer_app.hpp"
#include "../utils/logging.hpp"
#include "../imgui/d3d11_model_viewer.hpp"
#include "../imgui/advanced_metrics_panel.hpp"
#include "../imgui/complete_tabbed_settings.hpp"
#include "../imgui/top_ribbon_system.hpp"
#include "../imgui/theme_manager.hpp"
#include "../simulation/layer_renderer.hpp"
#include "../core/config.hpp"

namespace turbo_snail {

/**
 * @enum GUIMode
 * @brief Different GUI modes supported
 */
enum class GUIMode {
    SIMPLE,     ///< Simple GUI with basic functionality
    ADVANCED    ///< Advanced GUI with professional features
};

/**
 * @struct GUIConfig
 * @brief Configuration for GUI application
 */
struct GUIConfig {
    GUIMode mode = GUIMode::ADVANCED;
    int window_width = 1400;
    int window_height = 900;
    std::string theme = "default";
    std::string window_title = "TurboSnail - Professional 3D Slicer";
    bool enable_d3d11_debug = false;
    bool enable_vsync = true;
};

/**
 * @class GUIApplication
 * @brief Graphical user interface application class
 *
 * This class manages the GUI lifecycle, D3D11 initialization,
 * ImGui setup, and integration with the SlicerApp core.
 */
class GUIApplication {
public:
    GUIApplication(const GUIConfig& config);
    ~GUIApplication();

    /**
     * @brief Initialize the GUI application
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Run the main GUI loop
     * @return Exit code
     */
    int run();

    /**
     * @brief Load a 3D model file
     * @param filename Path to the model file
     * @return true if loading successful
     */
    bool load_model(const std::string& filename);

    /**
     * @brief Slice the currently loaded model
     * @return true if slicing successful
     */
    bool slice_model();

    /**
     * @brief Export G-code to file
     * @param filename Output G-code file path
     * @return true if export successful
     */
    bool export_gcode(const std::string& filename);

    /**
     * @brief Get the underlying SlicerApp instance
     * @return Reference to SlicerApp
     */
    SlicerApp& get_slicer_app() { return *slicer_app_; }

    /**
     * @brief Check if a model is currently loaded
     * @return true if model loaded
     */
    bool is_model_loaded() const { return model_loaded_; }

    /**
     * @brief Check if slicing is complete
     * @return true if slicing complete
     */
    bool is_slicing_complete() const { return slicing_complete_; }

private:
    /**
     * @brief Initialize D3D11 and DirectX
     * @return true if initialization successful
     */
    bool initialize_d3d11();

    /**
     * @brief Initialize ImGui and backends
     * @return true if initialization successful
     */
    bool initialize_imgui();

    /**
     * @brief Create main application window
     * @return true if window creation successful
     */
    bool create_window();

    /**
     * @brief Render a single frame
     */
    void render_frame();

    /**
     * @brief Handle window messages
     * @param hwnd Window handle
     * @param msg Message
     * @param wParam WPARAM
     * @param lParam LPARAM
     * @return Message result
     */
    static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    /**
     * @brief Create render target view
     */
    void create_render_target();

    /**
     * @brief Cleanup render target view
     */
    void cleanup_render_target();

    /**
     * @brief Render main application UI
     */
    void render_ui();

    /**
     * @brief Render 3D model viewport
     */
    void render_viewport();

    /**
     * @brief Render settings panel
     */
    void render_settings_panel();

    /**
     * @brief Render metrics panel
     */
    void render_metrics_panel();

    /**
     * @brief Render layer preview panel
     */
    void render_layer_preview();

    /**
     * @brief Handle file drop operation
     * @param filename Dropped file path
     */
    void handle_file_drop(const std::string& filename);

    /**
     * @brief Show file open dialog
     * @return Selected file path or empty string
     */
    std::string show_file_open_dialog();

    /**
     * @brief Show file save dialog
     * @param default_name Default filename
     * @return Selected file path or empty string
     */
    std::string show_file_save_dialog(const std::string& default_name = "");

    /**
     * @brief Update GUI state based on slicer status
     */
    void update_gui_state();

    /**
     * @brief Handle window resize
     * @param width New width
     * @param height New height
     */
    void handle_resize(int width, int height);

    /**
     * @brief Setup ribbon system callbacks
     */
    void setup_ribbon_callbacks();

    /**
     * @brief Setup metrics panel callbacks
     */
    void setup_metrics_callbacks();

    /**
     * @brief Setup settings panel callbacks
     */
    void setup_settings_callbacks();

    // Member variables
    GUIConfig config_;
    std::unique_ptr<SlicerApp> slicer_app_;
    utils::Logger& logger_;

    // Integrated GUI components
    std::unique_ptr<gui::d3d11_viewer::D3D11ModelViewer> model_viewer_;
    std::unique_ptr<gui::metrics::AdvancedMetricsPanel> metrics_panel_;
    std::unique_ptr<gui::settings::CompleteTabbedSettings> settings_panel_;
    std::unique_ptr<gui::ribbon::TopRibbonSystem> ribbon_system_;
    std::unique_ptr<gui::theme::ThemeManager> theme_manager_;
    std::unique_ptr<ui::simulation::LayerRenderer> layer_renderer_;

    // Window and D3D11 resources
    HWND hwnd_;
    ID3D11Device* device_;
    ID3D11DeviceContext* context_;
    IDXGISwapChain* swap_chain_;
    ID3D11RenderTargetView* render_target_view_;

    // Application state
    bool initialized_;
    bool model_loaded_;
    bool slicing_complete_;
    bool slicing_in_progress_;
    std::string current_model_file_;
    std::string current_gcode_file_;

    // GUI state
    bool show_demo_window_;
    bool show_metrics_;
    bool show_settings_;
    bool show_layer_preview_;
    bool simple_mode_;

    // Performance tracking
    struct FrameStats {
        float fps;
        float frame_time;
        int frame_count;
        std::chrono::steady_clock::time_point last_fps_update;
        std::chrono::steady_clock::time_point last_frame_time;
    };
    FrameStats frame_stats_;

    // Slicing results
    struct {
        size_t triangles;
        size_t layers;
        size_t contours;
        double print_time;
        double filament_used;
        double processing_time;
    } slicing_stats_;
};

} // namespace turbo_snail