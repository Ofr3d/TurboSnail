/**
 * @file gui_renderer.hpp
 * @brief ImGui interface management and rendering
 *
 * Handles all ImGui UI components, menus, panels, and user interactions.
 * Implements the View part of MVC pattern.
 */

#pragma once

#include <imgui.h>
#include <functional>
#include <string>

// Forward declarations
namespace turbo_snail {
namespace gui {
    class Model3DManager;
    class SettingsController;
    class SlicingOrchestrator;
}
}

namespace turbo_snail {
namespace gui {

/**
 * @brief GUI renderer class managing all ImGui interface components
 */
class GUIRenderer {
public:
    GUIRenderer();
    ~GUIRenderer();

    // Prevent copying
    GUIRenderer(const GUIRenderer&) = delete;
    GUIRenderer& operator=(const GUIRenderer&) = delete;

    // Initialization and shutdown
    bool initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* device_context);
    void shutdown();

    // Main rendering
    void render(Model3DManager& model_manager, SettingsController& settings, SlicingOrchestrator& orchestrator);

    // Callback setters for user actions
    void set_file_operations_callback(std::function<void()> callback) {
        file_operations_callback_ = callback;
    }

    void set_slice_model_callback(std::function<void()> callback) {
        slice_model_callback_ = callback;
    }

    void set_export_gcode_callback(std::function<void()> callback) {
        export_gcode_callback_ = callback;
    }

    void set_settings_changed_callback(std::function<void()> callback) {
        settings_changed_callback_ = callback;
    }

    // UI state management
    void set_show_controls(bool show) { show_turbo_snail_controls_ = show; }
    bool get_show_controls() const { return show_turbo_snail_controls_; }

    void set_show_mesh_analysis(bool show) { show_mesh_analysis_ = show; }
    bool get_show_mesh_analysis() const { return show_mesh_analysis_; }

private:
    // Main UI sections
    void render_main_menu_bar();
    void render_toolbar();
    void render_controls_panel(const Model3DManager& model_manager, const SettingsController& settings);
    void render_settings_panel(SettingsController& settings);
    void render_viewport(const Model3DManager& model_manager);
    void render_metrics_panel(const Model3DManager& model_manager, const SlicingOrchestrator& orchestrator);
    void render_mesh_analysis_panel(const Model3DManager& model_manager);
    void render_status_bar(const Model3DManager& model_manager, const SettingsController& settings);

    // Settings panels
    void render_quality_tab(SettingsController& settings);
    void render_speed_tab(SettingsController& settings);
    void render_temperature_tab(SettingsController& settings);
    void render_advanced_tab(const Model3DManager& model_manager, SettingsController& settings);

    // Helper functions
    void render_quality_presets(SettingsController& settings);
    void render_model_transform_controls(SettingsController& settings);
    void render_tool_actions();
    void render_print_time_estimation(const Model3DManager& model_manager, const SettingsController& settings);
    void render_material_usage(const Model3DManager& model_manager, const SettingsController& settings);
    void render_quality_analysis(const Model3DManager& model_manager, const SettingsController& settings);

    // ImGui context
    ImGuiContext* imgui_context_;

    // D3D11 backend state
    ID3D11Device* d3d_device_;
    ID3D11DeviceContext* d3d_device_context_;

    // UI state
    bool show_turbo_snail_controls_;
    bool show_mesh_analysis_;
    bool dockspace_initialized_;

    // Callback functions
    std::function<void()> file_operations_callback_;
    std::function<void()> slice_model_callback_;
    std::function<void()> export_gcode_callback_;
    std::function<void()> settings_changed_callback_;

    // Window positions and sizes (for state preservation)
    ImVec2 controls_panel_size_;
    ImVec2 settings_panel_size_;
    ImVec2 viewport_size_;
    ImVec2 metrics_panel_size_;
};

} // namespace gui
} // namespace turbo_snail