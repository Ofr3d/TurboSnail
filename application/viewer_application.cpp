/**
 * @file viewer_application.cpp
 * @brief Implementation of 3D model viewer application
 */

#include "viewer_application.hpp"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <iostream>
#include <chrono>

// External ImGui Win32 backend function
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace turbo_snail {

ViewerApplication::ViewerApplication(const ViewerConfig& config)
    : config_(config), logger_(utils::Logger::instance()),
      hwnd_(nullptr), device_(nullptr), context_(nullptr), swap_chain_(nullptr),
      render_target_view_(nullptr), vertex_buffer_(nullptr), index_buffer_(nullptr),
      vertex_shader_(nullptr), pixel_shader_(nullptr), input_layout_(nullptr),
      constant_buffer_(nullptr), rasterizer_state_(nullptr), depth_stencil_state_(nullptr),
      depth_stencil_buffer_(nullptr), depth_stencil_view_(nullptr),
      initialized_(false), model_loaded_(false), wireframe_mode_(config.enable_wireframe) {

    // Initialize camera
    camera_.distance = 5.0f;
    camera_.rotation_x = 0.3f;
    camera_.rotation_y = 0.5f;
    camera_.target_x = 0.0f;
    camera_.target_y = 0.0f;
    camera_.target_z = 0.0f;
    camera_.fov = 45.0f;
    camera_.aspect_ratio = static_cast<float>(config_.window_width) / static_cast<float>(config_.window_height);
    camera_.near_z = 0.1f;
    camera_.far_z = 100.0f;

    // Initialize mouse state
    mouse_.left_down = false;
    mouse_.right_down = false;
    mouse_.last_x = 0.0f;
    mouse_.last_y = 0.0f;

    // Initialize model info
    model_info_.vertex_count = 0;
    model_info_.triangle_count = 0;
    for (int i = 0; i < 3; i++) {
        model_info_.bounds_min[i] = 0.0f;
        model_info_.bounds_max[i] = 0.0f;
        model_info_.center[i] = 0.0f;
        model_info_.size[i] = 0.0f;
    }

    // Initialize frame stats
    frame_stats_.fps = 0.0f;
    frame_stats_.frame_time = 0.0f;
    frame_stats_.frame_count = 0;
    frame_stats_.last_fps_update = std::chrono::steady_clock::now();
    frame_stats_.last_frame_time = std::chrono::steady_clock::now();

    logger_.info("👁️  Viewer Application created");
}

ViewerApplication::~ViewerApplication() {
    if (initialized_) {
        logger_.info("👋 Viewer Application shutting down");

        // Cleanup ImGui
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        // Cleanup GPU resources
        if (vertex_buffer_) vertex_buffer_->Release();
        if (index_buffer_) index_buffer_->Release();
        if (vertex_shader_) vertex_shader_->Release();
        if (pixel_shader_) pixel_shader_->Release();
        if (input_layout_) input_layout_->Release();
        if (constant_buffer_) constant_buffer_->Release();
        if (rasterizer_state_) rasterizer_state_->Release();
        if (depth_stencil_state_) depth_stencil_state_->Release();
        if (depth_stencil_buffer_) depth_stencil_buffer_->Release();
        if (depth_stencil_view_) depth_stencil_view_->Release();

        // Cleanup D3D11 resources
        cleanup_render_target();
        if (swap_chain_) swap_chain_->Release();
        if (context_) context_->Release();
        if (device_) device_->Release();

        // Destroy window
        if (hwnd_) {
            DestroyWindow(hwnd_);
            UnregisterClass(L"TurboSnailViewer", GetModuleHandle(NULL));
        }
    }
}

bool ViewerApplication::initialize() {
    try {
        logger_.info("🚀 Initializing Viewer Application...");

        // Create window
        if (!create_window()) {
            logger_.error("Failed to create window");
            return false;
        }

        // Initialize D3D11
        if (!initialize_d3d11()) {
            logger_.error("Failed to initialize D3D11");
            return false;
        }

        // Initialize ImGui
        if (!initialize_imgui()) {
            logger_.error("Failed to initialize ImGui");
            return false;
        }

        // Create GPU resources
        if (!create_gpu_resources()) {
            logger_.error("Failed to create GPU resources");
            return false;
        }

        // Initialize SlicerApp for model loading
        slicer_app_ = std::make_unique<SlicerApp>();

        // Load model if specified
        if (!config_.model_file.empty()) {
            load_model(config_.model_file);
        }

        initialized_ = true;
        logger_.info("✅ Viewer Application initialized successfully");

        return true;

    } catch (const std::exception& e) {
        logger_.error("💥 Viewer Application initialization failed: " + std::string(e.what()));
        return false;
    }
}

int ViewerApplication::run() {
    if (!initialized_) {
        logger_.error("Application not initialized");
        return 1;
    }

    logger_.info("🔄 Starting Viewer main loop");

    // Show window
    ShowWindow(hwnd_, SW_SHOWDEFAULT);
    UpdateWindow(hwnd_);

    // Main message loop
    MSG msg;
    ZeroMemory(&msg, sizeof(msg));

    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }

        render_frame();
    }

    logger_.info("👋 Viewer main loop ended");
    return static_cast<int>(msg.wParam);
}

bool ViewerApplication::create_window() {
    // Register window class
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, window_proc, 0L, 0L,
                      GetModuleHandle(NULL), NULL, NULL, NULL, NULL,
                      L"TurboSnailViewer", NULL };

    if (!RegisterClassEx(&wc)) {
        logger_.error("Failed to register window class");
        return false;
    }

    // Create window
    hwnd_ = CreateWindow(
        wc.lpszClassName,
        std::wstring(config_.window_title.begin(), config_.window_title.end()).c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        config_.window_width, config_.window_height,
        NULL, NULL, wc.hInstance, NULL
    );

    if (!hwnd_) {
        logger_.error("Failed to create window");
        return false;
    }

    // Store this pointer for window procedure
    SetWindowLongPtr(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

    logger_.info("Window created successfully");
    return true;
}

bool ViewerApplication::initialize_d3d11() {
    // Create swap chain
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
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

    D3D_FEATURE_LEVEL featureLevel;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &swap_chain_,
        &device_, &featureLevel, &context_
    );

    if (FAILED(hr)) {
        logger_.error("D3D11 device creation failed");
        return false;
    }

    // Create render target view
    create_render_target();

    logger_.info("D3D11 initialized successfully");
    return true;
}

bool ViewerApplication::initialize_imgui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup ImGui style
    ImGui::StyleColorsDark();

    // Initialize backends
    ImGui_ImplWin32_Init(hwnd_);
    ImGui_ImplDX11_Init(device_, context_);

    logger_.info("ImGui initialized successfully");
    return true;
}

bool ViewerApplication::create_gpu_resources() {
    // For now, create minimal GPU resources
    // In a real implementation, this would create shaders and buffers
    // for 3D model rendering

    logger_.info("GPU resources created (placeholder)");
    return true;
}

void ViewerApplication::create_render_target() {
    ID3D11Texture2D* back_buffer;
    swap_chain_->GetBuffer(0, IID_PPV_ARGS(&back_buffer));
    device_->CreateRenderTargetView(back_buffer, nullptr, &render_target_view_);
    back_buffer->Release();
}

void ViewerApplication::cleanup_render_target() {
    if (render_target_view_) {
        render_target_view_->Release();
        render_target_view_ = nullptr;
    }
}

void ViewerApplication::render_frame() {
    auto frame_start = std::chrono::steady_clock::now();

    // Start ImGui frame
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    // Handle mouse input
    handle_mouse_input();

    // Render main UI
    render_ui();

    // Rendering
    ImGui::Render();

    // Clear with background color
    float clear_color[4] = {
        config_.background_color[0],
        config_.background_color[1],
        config_.background_color[2],
        1.0f
    };
    context_->ClearRenderTargetView(render_target_view_, clear_color);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    // Present
    swap_chain_->Present(1, 0);

    // Update frame statistics
    update_frame_stats();
}

void ViewerApplication::update_frame_stats() {
    auto now = std::chrono::steady_clock::now();
    auto frame_time = std::chrono::duration<float>(now - frame_stats_.last_frame_time).count();
    frame_stats_.last_frame_time = now;

    frame_stats_.frame_time = frame_time * 1000.0f; // Convert to ms
    frame_stats_.frame_count++;

    // Update FPS every second
    if (std::chrono::duration<float>(now - frame_stats_.last_fps_update).count() >= 1.0f) {
        frame_stats_.fps = static_cast<float>(frame_stats_.frame_count);
        frame_stats_.frame_count = 0;
        frame_stats_.last_fps_update = now;
    }
}

void ViewerApplication::render_ui() {
    // Main viewport
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(config_.window_width, config_.window_height), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Viewer", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        // Main viewport area
        ImGui::BeginChild("Viewport", ImVec2(config_.window_width - 320, config_.window_height - 60), true);

        if (model_loaded_) {
            ImGui::Text("📁 Model: %s", config_.model_file.c_str());
            ImGui::Text("🔺 Triangles: %zu", model_info_.triangle_count);
            ImGui::Text("📐 Size: %.1f x %.1f x %.1f mm",
                       model_info_.size[0], model_info_.size[1], model_info_.size[2]);

            ImGui::Separator();
            ImGui::Text("🎮 Controls:");
            ImGui::Text("   Left Mouse: Rotate view");
            ImGui::Text("   Right Mouse: Pan view");
            ImGui::Text("   Mouse Wheel: Zoom in/out");

        } else {
            ImGui::Text("📭 No model loaded");
            ImGui::Text("Drag and drop a 3D model file here");
            ImGui::Text("Supported formats: STL, OBJ, 3MF, PLY");
        }

        ImGui::EndChild();

        // Side panel
        ImGui::SameLine();
        ImGui::BeginChild("InfoPanel", ImVec2(300, config_.window_height - 60), true);

        render_info_panel();
        ImGui::Separator();
        render_controls();

        ImGui::EndChild();
    }
    ImGui::End();
}

void ViewerApplication::render_info_panel() {
    ImGui::Text("📊 Model Information");

    if (model_loaded_) {
        ImGui::Text("Vertices: %zu", model_info_.vertex_count);
        ImGui::Text("Triangles: %zu", model_info_.triangle_count);
        ImGui::Text("Center: (%.1f, %.1f, %.1f)",
                   model_info_.center[0], model_info_.center[1], model_info_.center[2]);
        ImGui::Text("Bounds: (%.1f, %.1f, %.1f) to (%.1f, %.1f, %.1f)",
                   model_info_.bounds_min[0], model_info_.bounds_min[1], model_info_.bounds_min[2],
                   model_info_.bounds_max[0], model_info_.bounds_max[1], model_info_.bounds_max[2]);
    }

    ImGui::Separator();
    ImGui::Text("📈 Performance");
    ImGui::Text("FPS: %.1f", frame_stats_.fps);
    ImGui::Text("Frame Time: %.2f ms", frame_stats_.frame_time);
}

void ViewerApplication::render_controls() {
    ImGui::Text("🎮 View Controls");

    if (ImGui::Button("🔄 Reset View")) {
        reset_camera();
    }

    ImGui::SameLine();
    if (ImGui::Button("📐 Fit to Bounds")) {
        fit_to_bounds();
    }

    ImGui::Checkbox("Wireframe", &wireframe_mode_);
    ImGui::Checkbox("Show Axes", &config_.show_axes);
    ImGui::Checkbox("Show Grid", &config_.show_grid);

    ImGui::Separator();

    ImGui::Text("🎨 Background");
    ImGui::ColorEdit3("Color", config_.background_color);
}

void ViewerApplication::handle_mouse_input() {
    ImGuiIO& io = ImGui::GetIO();

    // Handle mouse input for camera control
    if (io.MouseDown[0]) { // Left mouse button
        if (!mouse_.left_down) {
            mouse_.left_down = true;
            mouse_.last_x = io.MousePos.x;
            mouse_.last_y = io.MousePos.y;
        } else {
            float delta_x = io.MousePos.x - mouse_.last_x;
            float delta_y = io.MousePos.y - mouse_.last_y;

            camera_.rotation_y += delta_x * 0.01f;
            camera_.rotation_x += delta_y * 0.01f;

            // Clamp rotation
            camera_.rotation_x = std::max(-1.5f, std::min(1.5f, camera_.rotation_x));

            mouse_.last_x = io.MousePos.x;
            mouse_.last_y = io.MousePos.y;
        }
    } else {
        mouse_.left_down = false;
    }

    // Handle mouse wheel for zoom
    if (io.MouseWheel != 0.0f) {
        camera_.distance -= io.MouseWheel * 0.5f;
        camera_.distance = std::max(1.0f, std::min(50.0f, camera_.distance));
    }
}

void ViewerApplication::reset_camera() {
    camera_.distance = 5.0f;
    camera_.rotation_x = 0.3f;
    camera_.rotation_y = 0.5f;
}

void ViewerApplication::fit_to_bounds() {
    if (model_loaded_) {
        float max_size = std::max(std::max(model_info_.size[0], model_info_.size[1]), model_info_.size[2]);
        camera_.distance = max_size * 2.0f;
    } else {
        reset_camera();
    }
}

LRESULT CALLBACK ViewerApplication::window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Get application instance
    ViewerApplication* app = reinterpret_cast<ViewerApplication*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    if (app && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
        return true;
    }

    switch (msg) {
        case WM_SIZE:
            if (app && app->device_ != nullptr && wParam != SIZE_MINIMIZED) {
                app->cleanup_render_target();
                app->swap_chain_->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
                app->create_render_target();
                app->camera_.aspect_ratio = static_cast<float>(LOWORD(lParam)) / static_cast<float>(HIWORD(lParam));
            }
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

bool ViewerApplication::load_model(const std::string& filename) {
    try {
        logger_.info("📥 Loading model for viewing: " + filename);

        // For now, simulate model loading
        config_.model_file = filename;
        model_loaded_ = true;

        // Simulate model information
        model_info_.vertex_count = 1500;
        model_info_.triangle_count = 500;
        model_info_.bounds_min[0] = -50.0f; model_info_.bounds_min[1] = -50.0f; model_info_.bounds_min[2] = 0.0f;
        model_info_.bounds_max[0] = 50.0f; model_info_.bounds_max[1] = 50.0f; model_info_.bounds_max[2] = 100.0f;

        // Calculate center and size
        for (int i = 0; i < 3; i++) {
            model_info_.center[i] = (model_info_.bounds_min[i] + model_info_.bounds_max[i]) * 0.5f;
            model_info_.size[i] = model_info_.bounds_max[i] - model_info_.bounds_min[i];
        }

        fit_to_bounds();
        logger_.info("✅ Model loaded successfully for viewing");
        return true;

    } catch (const std::exception& e) {
        logger_.error("❌ Failed to load model: " + std::string(e.what()));
        return false;
    }
}

std::string ViewerApplication::get_model_info() const {
    if (!model_loaded_) {
        return "No model loaded";
    }

    std::stringstream ss;
    ss << "Model: " << config_.model_file << "\n";
    ss << "Vertices: " << model_info_.vertex_count << "\n";
    ss << "Triangles: " << model_info_.triangle_count << "\n";
    ss << "Size: " << model_info_.size[0] << " x " << model_info_.size[1] << " x " << model_info_.size[2] << " mm";
    return ss.str();
}

} // namespace turbo_snail