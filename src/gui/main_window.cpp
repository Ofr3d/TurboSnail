/**
 * @file main_window.cpp
 * @brief Implementation of MainWindow class
 */

#include "main_window.hpp"
#include "../utils/logging.hpp"

#include <imgui.h>
#include <imgui_impl_dx11.h>

#include <stdexcept>

namespace turbo_snail {
namespace gui {

MainWindow::MainWindow()
    : hwnd_(nullptr)
    , d3d_device_(nullptr)
    , d3d_device_context_(nullptr)
    , swap_chain_(nullptr)
    , render_target_view_(nullptr)
    , depth_stencil_buffer_(nullptr)
    , depth_stencil_view_(nullptr)
    , window_width_(1400)
    , window_height_(900)
    , d3d11_viewer_(nullptr) {

    // Initialize clear color (dark background for better model visibility)
    clear_color_[0] = 0.05f;  // R
    clear_color_[1] = 0.05f;  // G
    clear_color_[2] = 0.1f;   // B
    clear_color_[3] = 1.0f;   // A

    ZeroMemory(&viewport_, sizeof(D3D11_VIEWPORT));
}

MainWindow::~MainWindow() {
    cleanup_d3d_resources();
}

bool MainWindow::initialize(HWND hwnd) {
    if (!hwnd) {
        utils::Logger::instance().error("❌ Invalid window handle provided to MainWindow");
        return false;
    }

    hwnd_ = hwnd;
    return true;
}

bool MainWindow::setup_d3d11() {
    try {
        utils::Logger& logger = utils::Logger::instance();
        logger.info("🔧 Setting up Direct3D 11...");

        // Get window dimensions
        RECT rect;
        GetClientRect(hwnd_, &rect);
        window_width_ = rect.right - rect.left;
        window_height_ = rect.bottom - rect.top;

        // Create swap chain description
        DXGI_SWAP_CHAIN_DESC sd = {};
        sd.BufferCount = 2;
        sd.BufferDesc.Width = window_width_;
        sd.BufferDesc.Height = window_height_;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 60;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hwnd_;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        // Create device and swap chain
        D3D_FEATURE_LEVEL featureLevel;
        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr,                              // Default adapter
            D3D_DRIVER_TYPE_HARDWARE,             // Hardware device
            nullptr,                              // No software rasterizer
            0,                                    // No flags
            nullptr,                              // Default feature levels
            0,                                    // Feature level count
            D3D11_SDK_VERSION,                   // SDK version
            &sd,                                  // Swap chain description
            &swap_chain_,                         // Swap chain output
            &d3d_device_,                         // Device output
            &featureLevel,                        // Feature level output
            &d3d_device_context_                 // Device context output
        );

        if (FAILED(hr)) {
            logger.error("❌ Failed to create D3D11 device and swap chain");
            return false;
        }

        logger.info("✅ D3D11 device created successfully");
        logger.info("📊 Feature Level: {}", static_cast<int>(featureLevel));

        // Create render target view
        if (!create_render_target()) {
            logger.error("❌ Failed to create render target view");
            return false;
        }

        // Create depth stencil buffer
        if (!create_depth_stencil_buffer()) {
            logger.error("❌ Failed to create depth stencil buffer");
            return false;
        }

        // Setup viewport
        if (!setup_viewport()) {
            logger.error("❌ Failed to setup viewport");
            return false;
        }

        // Initialize professional 3D viewer
        d3d11_viewer_ = std::make_unique<turbo_snail::gui::d3d11_viewer::D3D11ModelViewer>();
        logger.info("✅ Professional D3D11 viewer initialized");

        logger.info("✅ Direct3D 11 setup completed successfully");
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("❌ D3D11 setup failed: {}", e.what());
        return false;
    }
}

bool MainWindow::create_render_target() {
    ID3D11Texture2D* back_buffer = nullptr;
    HRESULT hr = swap_chain_->GetBuffer(0, IID_PPV_ARGS(&back_buffer));

    if (FAILED(hr)) {
        utils::Logger::instance().error("❌ Failed to get back buffer");
        return false;
    }

    hr = d3d_device_->CreateRenderTargetView(back_buffer, nullptr, &render_target_view_);
    back_buffer->Release();

    if (FAILED(hr)) {
        utils::Logger::instance().error("❌ Failed to create render target view");
        return false;
    }

    return true;
}

bool MainWindow::create_depth_stencil_buffer() {
    // Create depth stencil texture
    D3D11_TEXTURE2D_DESC descDepth = {};
    descDepth.Width = window_width_;
    descDepth.Height = window_height_;
    descDepth.MipLevels = 1;
    descDepth.ArraySize = 1;
    descDepth.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    descDepth.SampleDesc.Count = 1;
    descDepth.SampleDesc.Quality = 0;
    descDepth.Usage = D3D11_USAGE_DEFAULT;
    descDepth.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    HRESULT hr = d3d_device_->CreateTexture2D(&descDepth, nullptr, &depth_stencil_buffer_);
    if (FAILED(hr)) {
        utils::Logger::instance().error("❌ Failed to create depth stencil texture");
        return false;
    }

    // Create depth stencil view
    D3D11_DEPTH_STENCIL_VIEW_DESC descDSV = {};
    descDSV.Format = descDepth.Format;
    descDSV.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    descDSV.Texture2D.MipSlice = 0;

    hr = d3d_device_->CreateDepthStencilView(depth_stencil_buffer_, &descDSV, &depth_stencil_view_);
    if (FAILED(hr)) {
        utils::Logger::instance().error("❌ Failed to create depth stencil view");
        return false;
    }

    return true;
}

bool MainWindow::setup_viewport() {
    viewport_.Width = static_cast<float>(window_width_);
    viewport_.Height = static_cast<float>(window_height_);
    viewport_.MinDepth = 0.0f;
    viewport_.MaxDepth = 1.0f;
    viewport_.TopLeftX = 0.0f;
    viewport_.TopLeftY = 0.0f;

    d3d_device_context_->RSSetViewports(1, &viewport_);
    return true;
}

void MainWindow::handle_resize(int width, int height) {
    if (!d3d_device_ || !d3d_device_context_ || !swap_chain_) {
        return;
    }

    window_width_ = width;
    window_height_ = height;

    utils::Logger::instance().info("📏 Window resized to {}x{}", width, height);

    // Cleanup existing resources
    cleanup_render_target();

    // Resize swap chain
    HRESULT hr = swap_chain_->ResizeBuffers(
        0,                                          // Buffer count (0 = preserve)
        width, height,                              // New dimensions
        DXGI_FORMAT_UNKNOWN,                        // Format preservation
        0                                           // Flags
    );

    if (FAILED(hr)) {
        utils::Logger::instance().error("❌ Failed to resize swap chain buffers");
        return;
    }

    // Recreate resources
    if (!create_render_target() || !create_depth_stencil_buffer() || !setup_viewport()) {
        utils::Logger::instance().error("❌ Failed to recreate resources after resize");
        return;
    }

    utils::Logger::instance().info("✅ Window resize completed successfully");
}

void MainWindow::begin_frame() {
    if (!d3d_device_context_ || !render_target_view_ || !depth_stencil_view_) {
        return;
    }

    // Set render targets
    d3d_device_context_->OMSetRenderTargets(1, &render_target_view_, depth_stencil_view_);

    // Clear render target and depth stencil
    d3d_device_context_->ClearRenderTargetView(render_target_view_, clear_color_);
    d3d_device_context_->ClearDepthStencilView(depth_stencil_view_, D3D11_CLEAR_DEPTH, 1.0f, 0);
}

void MainWindow::end_frame() {
    if (!swap_chain_) {
        return;
    }

    // Present the frame
    HRESULT hr = swap_chain_->Present(1, 0); // Sync interval 1, flags 0

    if (FAILED(hr)) {
        utils::Logger::instance().error("❌ Failed to present frame");
    }
}

MainWindow::ViewportSize MainWindow::get_viewport_size() const {
    return {window_width_, window_height_};
}

void MainWindow::set_clear_color(float r, float g, float b, float a) {
    clear_color_[0] = r;
    clear_color_[1] = g;
    clear_color_[2] = b;
    clear_color_[3] = a;
}

void MainWindow::cleanup_d3d_resources() {
    utils::Logger& logger = utils::Logger::instance();
    logger.info("🧹 Cleaning up D3D resources...");

    // Cleanup 3D viewer
    if (d3d11_viewer_) {
        d3d11_viewer_.reset();
    }

    // Cleanup D3D resources in reverse order of creation
    cleanup_render_target();

    if (depth_stencil_view_) {
        depth_stencil_view_->Release();
        depth_stencil_view_ = nullptr;
    }

    if (depth_stencil_buffer_) {
        depth_stencil_buffer_->Release();
        depth_stencil_buffer_ = nullptr;
    }

    if (swap_chain_) {
        swap_chain_->Release();
        swap_chain_ = nullptr;
    }

    if (d3d_device_context_) {
        d3d_device_context_->Release();
        d3d_device_context_ = nullptr;
    }

    if (d3d_device_) {
        d3d_device_->Release();
        d3d_device_ = nullptr;
    }

    logger.info("✅ D3D resources cleaned up successfully");
}

void MainWindow::cleanup_render_target() {
    if (render_target_view_) {
        render_target_view_->Release();
        render_target_view_ = nullptr;
    }
}

} // namespace gui
} // namespace turbo_snail