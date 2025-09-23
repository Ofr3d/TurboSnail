/**
 * @file viewer_application.hpp
 * @brief 3D model viewer application class for TurboSnail
 *
 * This class provides a lightweight 3D model viewer for inspecting
 * models before slicing.
 */

#pragma once

#include <windows.h>
#include <d3d11.h>
#include <memory>
#include <string>

#include "slicer_app.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {

/**
 * @struct ViewerConfig
 * @brief Configuration for the 3D viewer application
 */
struct ViewerConfig {
    int window_width = 1200;
    int window_height = 800;
    std::string window_title = "TurboSnail 3D Model Viewer";
    std::string model_file;
    bool enable_wireframe = false;
    bool show_axes = true;
    bool show_grid = true;
    float background_color[3] = {0.1f, 0.1f, 0.2f}; // Dark blue background
};

/**
 * @class ViewerApplication
 * @brief 3D model viewer application class
 *
 * This class provides a dedicated 3D model viewing experience
 * with rotation, zoom, and basic measurement tools.
 */
class ViewerApplication {
public:
    ViewerApplication(const ViewerConfig& config);
    ~ViewerApplication();

    /**
     * @brief Initialize the viewer application
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Run the main viewer loop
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
     * @brief Get model information
     * @return Model description string
     */
    std::string get_model_info() const;

private:
    /**
     * @brief Create viewer window
     * @return true if window creation successful
     */
    bool create_window();

    /**
     * @brief Initialize D3D11 for rendering
     * @return true if initialization successful
     */
    bool initialize_d3d11();

    /**
     * @brief Initialize ImGui for UI
     * @return true if initialization successful
     */
    bool initialize_imgui();

    /**
     * @brief Create GPU resources for model rendering
     * @return true if resource creation successful
     */
    bool create_gpu_resources();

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
     * @brief Render 3D model
     */
    void render_model();

    /**
     * @brief Render UI overlay
     */
    void render_ui();

    /**
     * @brief Render model information panel
     */
    void render_info_panel();

    /**
     * @brief Render view controls
     */
    void render_controls();

    /**
     * @brief Handle mouse input for camera control
     */
    void handle_mouse_input();

    /**
     * @brief Update camera matrices
     */
    void update_camera();

    /**
     * @brief Reset camera to default view
     */
    void reset_camera();

    /**
     * @brief Handle window resize
     * @param width New width
     * @param height New height
     */
    void handle_resize(int width, int height);

    /**
     * @brief Calculate model bounding box
     */
    void calculate_bounds();

    /**
     * @brief Fit camera to model bounds
     */
    void fit_to_bounds();

    // Member variables
    ViewerConfig config_;
    std::unique_ptr<SlicerApp> slicer_app_;
    utils::Logger& logger_;

    // Window and D3D11 resources
    HWND hwnd_;
    ID3D11Device* device_;
    ID3D11DeviceContext* context_;
    IDXGISwapChain* swap_chain_;
    ID3D11RenderTargetView* render_target_view_;

    // GPU resources
    ID3D11Buffer* vertex_buffer_;
    ID3D11Buffer* index_buffer_;
    ID3D11VertexShader* vertex_shader_;
    ID3D11PixelShader* pixel_shader_;
    ID3D11InputLayout* input_layout_;
    ID3D11Buffer* constant_buffer_;
    ID3D11RasterizerState* rasterizer_state_;
    ID3D11DepthStencilState* depth_stencil_state_;
    ID3D11Texture2D* depth_stencil_buffer_;
    ID3D11DepthStencilView* depth_stencil_view_;

    // Application state
    bool initialized_;
    bool model_loaded_;
    bool wireframe_mode_;

    // Camera state
    struct Camera {
        float distance;
        float rotation_x, rotation_y;
        float target_x, target_y, target_z;
        float fov;
        float aspect_ratio;
        float near_z, far_z;
    } camera_;

    // Model data (simplified)
    struct {
        size_t vertex_count;
        size_t triangle_count;
        float bounds_min[3];
        float bounds_max[3];
        float center[3];
        float size[3];
    } model_info_;

    // Mouse state
    struct {
        bool left_down;
        bool right_down;
        float last_x, last_y;
    } mouse_;

    // Performance tracking
    struct {
        float fps;
        float frame_time;
        int frame_count;
        std::chrono::steady_clock::time_point last_fps_update;
        std::chrono::steady_clock::time_point last_frame_time;
    } frame_stats_;
};

} // namespace turbo_snail