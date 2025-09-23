/**
 * @file main_window.hpp
 * @brief Main window management and Direct3D setup
 *
 * Handles window creation, D3D11 device management, and rendering setup.
 */

#pragma once

#include <windows.h>
#include <d3d11.h>
#include <DirectXMath.h>
#include <memory>

#include "../ui/imgui/d3d11_model_viewer.hpp"

namespace turbo_snail {
namespace gui {

/**
 * @brief Main window class managing D3D11 resources and window state
 */
class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    // Prevent copying
    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    // Initialization
    bool initialize(HWND hwnd);
    bool setup_d3d11();

    // Window management
    HWND get_hwnd() const { return hwnd_; }
    void handle_resize(int width, int height);

    // D3D11 accessors
    ID3D11Device* get_d3d_device() const { return d3d_device_; }
    ID3D11DeviceContext* get_d3d_device_context() const { return d3d_device_context_; }
    IDXGISwapChain* get_swap_chain() const { return swap_chain_; }

    // Rendering control
    void begin_frame();
    void end_frame();

    // Viewport management
    struct ViewportSize {
        int width;
        int height;
    };
    ViewportSize get_viewport_size() const;

    // Clear color management
    void set_clear_color(float r, float g, float b, float a = 1.0f);
    const float* get_clear_color() const { return clear_color_; }

private:
    // D3D11 setup helpers
    bool create_swap_chain();
    bool create_render_target();
    bool create_depth_stencil_buffer();
    bool setup_viewport();

    // Cleanup helpers
    void cleanup_d3d_resources();
    void cleanup_render_target();

    // Window handle
    HWND hwnd_;

    // D3D11 core resources
    ID3D11Device* d3d_device_;
    ID3D11DeviceContext* d3d_device_context_;
    IDXGISwapChain* swap_chain_;

    // Rendering resources
    ID3D11RenderTargetView* render_target_view_;
    ID3D11Texture2D* depth_stencil_buffer_;
    ID3D11DepthStencilView* depth_stencil_view_;

    // Viewport state
    D3D11_VIEWPORT viewport_;

    // Clear color
    float clear_color_[4];

    // Window dimensions
    int window_width_;
    int window_height_;

    // Professional 3D viewer
    std::unique_ptr<turbo_snail::gui::d3d11_viewer::D3D11ModelViewer> d3d11_viewer_;
};

} // namespace gui
} // namespace turbo_snail