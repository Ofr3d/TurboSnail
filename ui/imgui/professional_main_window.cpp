/**
 * @file professional_main_window.cpp
 * @brief Implementation of professional main window
 */

#include "professional_main_window.hpp"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <algorithm>
#include <chrono>
#include <thread>
#include <fstream>
#include <sstream>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shell32.lib")

// External ImGui Win32 backend function
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace turbo_snail {
namespace gui {
namespace professional {

// ═══════════════════════════════════════════════════════════════════════════
// ProfessionalMainWindow Implementation
// ═══════════════════════════════════════════════════════════════════════════

ProfessionalMainWindow::ProfessionalMainWindow(const ProfessionalWindowConfig& config)
    : config_(config), logger_(utils::Logger::instance()) {

    // Initialize state
    state_.initialized = false;
    state_.running = false;
    state_.should_exit = false;
    state_.hwnd = nullptr;
    state_.device = nullptr;
    state_.context = nullptr;
    state_.swap_chain = nullptr;
    state_.render_target_view = nullptr;

    // Initialize timing
    state_.fps = 0.0f;
    state_.frame_time = 0.0f;
    state_.frame_count = 0;
    state_.last_fps_update = std::chrono::steady_clock::now();
    state_.last_frame_time = std::chrono::steady_clock::now();

    // Initialize UI state
    state_.model_loaded = false;
    state_.slicing_in_progress = false;
    state_.slicing_complete = false;
    state_.current_layout_mode = config_.default_layout_mode;

    logger_.info("🏗️ ProfessionalMainWindow created");
}

ProfessionalMainWindow::~ProfessionalMainWindow() {
    shutdown();
    logger_.info("👋 ProfessionalMainWindow destroyed");
}

bool ProfessionalMainWindow::initialize() {
    try {
        logger_.info("🚀 Initializing ProfessionalMainWindow...");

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

        // Initialize SlicerApp
        slicer_app_ = std::make_unique<SlicerApp>();
        if (!slicer_app_->initialize()) {
            logger_.error("Failed to initialize SlicerApp");
            return false;
        }

        // Initialize component registry and layout manager
        register_core_components();
        initialize_ui_layout();

        // Initialize UI components
        settings_panel_ = std::make_unique<CompleteTabbedSettings>(state_.print_config);
        ribbon_system_ = std::make_unique<TopRibbonSystem>();
        right_metrics_panel_ = std::make_unique<metrics::RightMetricsPanel>();
        theme_manager_ = std::make_unique<ThemeManager>();
        ui_integration_ = std::make_unique<ProfessionalUIIntegration>();

        // Setup component integration
        setup_component_callbacks();
        setup_theme_integration();
        setup_ribbon_integration();
        setup_settings_integration();
        setup_metrics_panel_integration();
        setup_slicing_callbacks();

        // Register this window as a UI component
        get_component_registry().register_component<ProfessionalMainWindow>({
            .name = name_,
            .type = type_,
            .description = "Professional main window for TurboSnail",
            .priority = 0,
            .auto_initialize = true,
            .required = true
        });

        // Load user preferences
        load_user_preferences();

        // Initialize theme
        if (theme_manager_) {
            theme_manager_->set_theme(state_.current_theme);
        }

        // Emit window created event
        EMIT_EVENT(WindowEvents::WINDOW_CREATED, name_, config_.window_title);

        state_.initialized = true;
        logger_.info("✅ ProfessionalMainWindow initialized successfully");

        return true;

    } catch (const std::exception& e) {
        logger_.error("💥 Exception during ProfessionalMainWindow initialization: " + std::string(e.what()));
        return false;
    }
}

void ProfessionalMainWindow::shutdown() {
    if (!state_.initialized) {
        return;
    }

    logger_.info("🔄 Shutting down ProfessionalMainWindow...");

    try {
        // Save user preferences
        save_user_preferences();

        // Emit window destroyed event
        EMIT_EVENT(WindowEvents::WINDOW_DESTROYED, name_, std::string());

        // Shutdown components in reverse order
        if (ui_integration_) {
            ui_integration_->shutdown();
        }

        if (theme_manager_) {
            theme_manager_.shutdown();
        }

        if (right_metrics_panel_) {
            right_metrics_panel_.reset();
        }

        if (ribbon_system_) {
            ribbon_system_->shutdown();
        }

        if (settings_panel_) {
            settings_panel_->shutdown();
        }

        if (slicer_app_) {
            slicer_app_->shutdown();
        }

        // Shutdown ImGui
        shutdown_imgui();

        // Shutdown D3D11
        shutdown_d3d11();

        // Destroy window
        if (state_.hwnd) {
            DestroyWindow(state_.hwnd);
            state_.hwnd = nullptr;
        }

        state_.initialized = false;
        logger_.info("✅ ProfessionalMainWindow shutdown complete");

    } catch (const std::exception& e) {
        logger_.error("💥 Exception during ProfessionalMainWindow shutdown: " + std::string(e.what()));
    }
}

void ProfessionalMainWindow::render() {
    if (!state_.initialized || !state_.running) {
        return;
    }

    try {
        // Start frame
        render_frame();

    } catch (const std::exception& e) {
        logger_.error("💥 Exception during render: " + std::string(e.what()));
        handle_component_error("render", e.what());
    }
}

void ProfessionalMainWindow::update(float delta_time) {
    if (!state_.initialized || !state_.running) {
        return;
    }

    try {
        // Update component registry
        component_registry_.update_all(delta_time);

        // Update layout manager
        layout_manager_.update_responsive_layout();

        // Update ribbon system
        if (ribbon_system_) {
            ribbon_system_->update_system_info();
            ribbon_system_->update_performance_metrics(state_.fps, state_.frame_time);
        }

        // Update theme manager
        if (theme_manager_) {
            theme_manager_->update();
        }

        // Update UI integration
        if (ui_integration_) {
            ui_integration_->update_performance_metrics(state_.fps, state_.frame_time);
        }

        // Update slicer app
        if (slicer_app_) {
            slicer_app_->update();
        }

        // Sync UI state with slicer state
        sync_ui_with_slicer_state();

    } catch (const std::exception& e) {
        logger_.error("💥 Exception during update: " + std::string(e.what()));
        handle_component_error("update", e.what());
    }
}

void ProfessionalMainWindow::handle_event(const std::string& event_type, const void* event_data) {
    try {
        if (event_type == WindowEvents::WINDOW_RESIZED) {
            if (const auto* resize_data = static_cast<const WindowResizeData*>(event_data)) {
                handle_window_resize(resize_data->new_width, resize_data->new_height);
            }
        } else if (event_type == "model_loaded") {
            if (const auto* model_path = static_cast<const std::string*>(event_data)) {
                state_.model_loaded = true;
                state_.current_model_file = *model_path;
                set_status_message("Model loaded: " + *model_path);

                if (on_model_loaded_) {
                    on_model_loaded_(*model_path);
                }
            }
        } else if (event_type == "slicing_started") {
            state_.slicing_in_progress = true;
            state_.slicing_complete = false;
            set_status_message("Slicing started...");

            if (on_slicing_started_) {
                on_slicing_started_();
            }
        } else if (event_type == "slicing_complete") {
            state_.slicing_in_progress = false;
            state_.slicing_complete = true;
            set_status_message("Slicing completed successfully");

            if (on_slicing_complete_) {
                on_slicing_complete_();
            }
        } else if (event_type == "slicing_progress") {
            if (const auto* progress = static_cast<const float*>(event_data)) {
                state_.status_progress = *progress;
                set_status_message("Slicing in progress...", *progress);

                if (on_slicing_progress_) {
                    on_slicing_progress_(*progress);
                }
            }
        } else if (event_type == "theme_changed") {
            if (const auto* theme_index = static_cast<const int*>(event_data)) {
                state_.current_theme = *theme_index;
                if (theme_manager_) {
                    theme_manager_->set_theme(*theme_index);
                }
            }
        } else if (event_type == "layout_mode_changed") {
            if (const auto* mode = static_cast<const LayoutConfig::Mode*>(event_data)) {
                state_.current_layout_mode = *mode;
                layout_manager_.set_layout_mode(*mode);
            }
        }

    } catch (const std::exception& e) {
        logger_.error("💥 Exception handling event '" + event_type + "': " + std::string(e.what()));
    }
}

bool ProfessionalMainWindow::create_window() {
    // Register window class
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"TurboSnailProfessional";

    if (!RegisterClassEx(&wc)) {
        DWORD error = GetLastError();
        if (error != ERROR_CLASS_ALREADY_EXISTS) {
            logger_.error("Failed to register window class: " + std::to_string(error));
            return false;
        }
    }

    // Calculate window size including decorations
    DWORD style = WS_OVERLAPPEDWINDOW;
    DWORD ex_style = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;

    RECT window_rect = {0, 0, static_cast<LONG>(config_.window_size.x), static_cast<LONG>(config_.window_size.y)};
    AdjustWindowRectEx(&window_rect, style, FALSE, ex_style);

    int window_width = window_rect.right - window_rect.left;
    int window_height = window_rect.bottom - window_rect.top;

    // Create window
    state_.hwnd = CreateWindowEx(
        ex_style,
        L"TurboSnailProfessional",
        std::wstring(config_.window_title.begin(), config_.window_title.end()).c_str(),
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        window_width, window_height,
        NULL, NULL,
        GetModuleHandle(NULL),
        this  // Pass this pointer as user data
    );

    if (!state_.hwnd) {
        DWORD error = GetLastError();
        logger_.error("Failed to create window: " + std::to_string(error));
        return false;
    }

    // Center window on screen
    center_window_on_screen();

    // Show window
    if (config_.start_maximized) {
        ShowWindow(state_.hwnd, SW_SHOWMAXIMIZED);
    } else {
        ShowWindow(state_.hwnd, SW_SHOW);
    }

    UpdateWindow(state_.hwnd);

    // Enable drag and drop
    DragAcceptFiles(state_.hwnd, TRUE);

    logger_.info("Window created successfully");
    return true;
}

int ProfessionalMainWindow::run_message_loop() {
    if (!state_.initialized) {
        logger_.error("Cannot run message loop: window not initialized");
        return -1;
    }

    state_.running = true;
    logger_.info("🏃 Starting message loop");

    MSG msg = {0};
    while (!state_.should_exit && GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    state_.running = false;
    logger_.info("🛑 Message loop ended");

    if (on_window_closed_) {
        on_window_closed_();
    }

    return static_cast<int>(msg.wParam);
}

void ProfessionalMainWindow::close_window() {
    if (state_.hwnd) {
        state_.should_exit = true;
        PostMessage(state_.hwnd, WM_CLOSE, 0, 0);
    }
}

LRESULT CALLBACK ProfessionalMainWindow::window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Get window instance from user data
    ProfessionalMainWindow* window = nullptr;
    if (msg == WM_CREATE) {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        window = reinterpret_cast<ProfessionalMainWindow*>(cs->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    } else {
        window = reinterpret_cast<ProfessionalMainWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (window) {
        return window->handle_window_message(msg, wParam, lParam);
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT ProfessionalMainWindow::handle_window_message(UINT msg, WPARAM wParam, LPARAM lParam) {
    // Forward to ImGui first
    if (ImGui_ImplWin32_WndProcHandler(state_.hwnd, msg, wParam, lParam)) {
        return 0;
    }

    switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        case WM_CLOSE:
            state_.should_exit = true;
            return 0;

        case WM_SIZE: {
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);

            WindowResizeData resize_data{
                .old_width = static_cast<int>(config_.window_size.x),
                .old_height = static_cast<int>(config_.window_size.y),
                .new_width = width,
                .new_height = height
            };

            config_.window_size = ImVec2(static_cast<float>(width), static_cast<float>(height));

            EMIT_EVENT(WindowEvents::WINDOW_RESIZED, name_, resize_data);

            // Handle D3D11 resize
            if (state_.device && state_.swap_chain) {
                cleanup_render_target();
                HRESULT hr = state_.swap_chain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
                if (SUCCEEDED(hr)) {
                    create_render_target();
                }
            }

            return 0;
        }

        case WM_MOVE: {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);

            WindowMoveData move_data{
                .old_x = static_cast<int>(state_.hwnd ? GetWindowRect(state_.hwnd, &(RECT{})) : 0),
                .old_y = 0,
                .new_x = x,
                .new_y = y
            };

            EMIT_EVENT(WindowEvents::WINDOW_MOVED, name_, move_data);
            return 0;
        }

        case WM_ACTIVATE:
            if (wParam == WA_ACTIVE || wParam == WA_CLICKACTIVE) {
                EMIT_EVENT(WindowEvents::WINDOW_ACTIVATED, name_, std::string());
            } else {
                EMIT_EVENT(WindowEvents::WINDOW_DEACTIVATED, name_, std::string());
            }
            return 0;

        case WM_DROPFILES: {
            HDROP hDrop = reinterpret_cast<HDROP>(wParam);
            UINT file_count = DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0);

            if (file_count > 0) {
                TCHAR file_path[MAX_PATH] = {0};
                DragQueryFile(hDrop, 0, file_path, MAX_PATH);
                handle_file_drop(std::string(file_path, file_path + lstrlen(file_path)));
            }

            DragFinish(hDrop);
            return 0;
        }

        case WM_KEYDOWN:
            handle_keyboard_input();
            return 0;

        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        case WM_MOUSEWHEEL:
            handle_mouse_input();
            return 0;

        case WM_SYSCOMMAND:
            if ((wParam & 0xFFF0) == SC_KEYMENU) {  // Disable ALT application menu
                return 0;
            }
            break;

        case WM_DPICHANGED: {
            int new_dpi = HIWORD(wParam);
            RECT* new_rect = reinterpret_cast<RECT*>(lParam);
            SetWindowPos(state_.hwnd, NULL, new_rect->left, new_rect->top,
                        new_rect->right - new_rect->left, new_rect->bottom - new_rect->top,
                        SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
    }

    return DefWindowProc(state_.hwnd, msg, wParam, lParam);
}

bool ProfessionalMainWindow::initialize_d3d11() {
    DXGI_SWAP_CHAIN_DESC sd = {0};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = static_cast<UINT>(config_.window_size.x);
    sd.BufferDesc.Height = static_cast<UINT>(config_.window_size.y);
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = state_.hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL feature_levels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };

    UINT create_flags = 0;
    if (config_.enable_d3d11_debug) {
        create_flags |= D3D11_CREATE_DEVICE_DEBUG;
    }

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        NULL,
        D3D_DRIVER_TYPE_HARDWARE,
        NULL,
        create_flags,
        feature_levels,
        ARRAYSIZE(feature_levels),
        D3D11_SDK_VERSION,
        &sd,
        &state_.swap_chain,
        &state_.device,
        NULL,
        &state_.context
    );

    if (FAILED(hr)) {
        handle_d3d11_error(hr, "D3D11CreateDeviceAndSwapChain");
        return false;
    }

    create_render_target();
    logger_.info("D3D11 initialized successfully");
    return true;
}

void ProfessionalMainWindow::shutdown_d3d11() {
    cleanup_render_target();

    if (state_.context) {
        state_.context->Release();
        state_.context = nullptr;
    }

    if (state_.swap_chain) {
        state_.swap_chain->Release();
        state_.swap_chain = nullptr;
    }

    if (state_.device) {
        state_.device->Release();
        state_.device = nullptr;
    }

    logger_.info("D3D11 shutdown complete");
}

void ProfessionalMainWindow::create_render_target() {
    ID3D11Texture2D* back_buffer = nullptr;
    HRESULT hr = state_.swap_chain->GetBuffer(0, IID_PPV_ARGS(&back_buffer));

    if (SUCCEEDED(hr)) {
        hr = state_.device->CreateRenderTargetView(back_buffer, NULL, &state_.render_target_view);
        back_buffer->Release();

        if (FAILED(hr)) {
            handle_d3d11_error(hr, "CreateRenderTargetView");
        }
    } else {
        handle_d3d11_error(hr, "GetBuffer");
    }
}

void ProfessionalMainWindow::cleanup_render_target() {
    if (state_.render_target_view) {
        state_.render_target_view->Release();
        state_.render_target_view = nullptr;
    }
}

bool ProfessionalMainWindow::initialize_imgui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    // Setup ImGui style
    ImGui::StyleColorsDark();
    ImGui::GetStyle().WindowRounding = 4.0f;
    ImGui::GetStyle().FrameRounding = 2.0f;
    ImGui::GetStyle().GrabRounding = 2.0f;

    // Setup platform/renderer backends
    if (!ImGui_ImplWin32_Init(state_.hwnd)) {
        logger_.error("Failed to initialize ImGui Win32 backend");
        return false;
    }

    if (!ImGui_ImplDX11_Init(state_.device, state_.context)) {
        logger_.error("Failed to initialize ImGui DX11 backend");
        return false;
    }

    // Setup font
    ImFontConfig font_cfg;
    font_cfg.SizePixels = 13.0f;
    ImGui::GetIO().Fonts->AddFontDefault(&font_cfg);

    logger_.info("ImGui initialized successfully");
    return true;
}

void ProfessionalMainWindow::shutdown_imgui() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    logger_.info("ImGui shutdown complete");
}

void ProfessionalMainWindow::render_frame() {
    // Start frame timing
    auto frame_start = std::chrono::steady_clock::now();
    float delta_time = calculate_delta_time();
    update_frame_timing();

    // Update components
    update(delta_time);

    // Clear the back buffer
    ImVec4 clear_color = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
    state_.context->ClearRenderTargetView(state_.render_target_view, (float*)&clear_color);

    // Start ImGui frame
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    // Render main UI
    render_main_ui();

    // Render ImGui
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    // Present
    if (config_.enable_vsync) {
        state_.swap_chain->Present(1, 0);
    } else {
        state_.swap_chain->Present(0, 0);
    }

    // Update frame timing
    auto frame_end = std::chrono::steady_clock::now();
    std::chrono::duration<float> frame_duration = frame_end - frame_start;
    state_.frame_time = frame_duration.count() * 1000.0f;  // Convert to milliseconds
}

void ProfessionalMainWindow::render_main_ui() {
    // Render layout panels
    layout_manager_.begin_frame();
    layout_manager_.render_panels();
    layout_manager_.end_frame();

    // Render integrated UI components
    render_status_bar();

    // Render debug overlay if enabled
    if (state_.show_demo) {
        ImGui::ShowDemoWindow(&state_.show_demo);
    }

    // Render debug info
    if (layout_manager_.is_panel_visible("layout_debug")) {
        layout_manager_.render_debug_overlay();
    }
}

void ProfessionalMainWindow::render_status_bar() {
    if (!layout_manager_.is_panel_visible("bottom_status")) {
        return;
    }

    auto* status_panel = layout_manager_.get_panel("bottom_status");
    if (!status_panel) return;

    // Render status panel content
    if (ImGui::Begin("Status", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        ImGui::Text("%s", state_.status_message.c_str());

        if (state_.status_progress >= 0.0f) {
            ImGui::SameLine();
            ImGui::ProgressBar(state_.status_progress, ImVec2(200.0f, 0.0f));
        }

        ImGui::SameLine();
        ImGui::Text("FPS: %.1f | Triangles: %d", state_.fps, state_.triangle_count);
    }
    ImGui::End();
}

void ProfessionalMainWindow::update_frame_timing() {
    state_.frame_count++;
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - state_.last_fps_update);

    if (elapsed.count() >= 1000) {  // Update FPS every second
        state_.fps = static_cast<float>(state_.frame_count * 1000.0 / elapsed.count());
        state_.frame_count = 0;
        state_.last_fps_update = now;
    }

    state_.last_frame_time = now;
}

float ProfessionalMainWindow::calculate_delta_time() {
    auto now = std::chrono::steady_clock::now();
    std::chrono::duration<float> delta = now - state_.last_frame_time;
    return delta.count();
}

bool ProfessionalMainWindow::load_model(const std::string& filepath) {
    try {
        if (!slicer_app_) {
            logger_.error("SlicerApp not initialized");
            return false;
        }

        set_status_message("Loading model...");

        if (slicer_app_->load_model(filepath)) {
            state_.model_loaded = true;
            state_.current_model_file = filepath;

            // Get model information
            if (slicer_app_->get_mesh()) {
                state_.current_mesh = *slicer_app_->get_mesh();
                state_.triangle_count = state_.current_mesh.triangles.size();
                state_.vertex_count = state_.current_mesh.vertices.size();
            }

            set_status_message("Model loaded: " + filepath);

            // Emit model loaded event
            EMIT_EVENT("model_loaded", name_, filepath);

            // Update UI components
            if (ribbon_system_) {
                ribbon_system_->set_model_status(true, state_.triangle_count, state_.vertex_count);
            }

            // Update metrics panel with new model
            if (right_metrics_panel_) {
                right_metrics_panel_->calculate_metrics(state_.current_mesh, state_.print_config);
            }

            optimize_for_large_models();

            return true;
        } else {
            set_status_message("Failed to load model: " + filepath);
            return false;
        }

    } catch (const std::exception& e) {
        logger_.error("Exception loading model: " + std::string(e.what()));
        set_status_message("Error loading model");
        return false;
    }
}

bool ProfessionalMainWindow::unload_model() {
    try {
        if (!slicer_app_) {
            return false;
        }

        slicer_app_->unload_model();

        state_.model_loaded = false;
        state_.current_model_file.clear();
        state_.current_mesh = geometry::Mesh();
        state_.triangle_count = 0;
        state_.vertex_count = 0;

        set_status_message("Model unloaded");

        // Update UI components
        if (ribbon_system_) {
            ribbon_system_->set_model_status(false, 0, 0);
        }

        // Clear metrics panel
        if (right_metrics_panel_) {
            // Metrics panel will automatically clear when empty mesh is passed
            right_metrics_panel_->calculate_metrics(geometry::Mesh(), state_.print_config);
        }

        return true;

    } catch (const std::exception& e) {
        logger_.error("Exception unloading model: " + std::string(e.what()));
        return false;
    }
}

bool ProfessionalMainWindow::start_slicing() {
    if (!state_.model_loaded || !slicer_app_) {
        set_status_message("No model loaded for slicing");
        return false;
    }

    try {
        set_status_message("Starting slice...");

        // Configure slicing with current print settings
        slicer_app_->configure_slicing(state_.print_config);

        if (slicer_app_->start_slicing()) {
            state_.slicing_in_progress = true;
            state_.slicing_complete = false;

            set_status_message("Slicing in progress...");

            // Emit slicing started event
            EMIT_EVENT("slicing_started", name_, std::string());

            return true;
        } else {
            set_status_message("Failed to start slicing");
            return false;
        }

    } catch (const std::exception& e) {
        logger_.error("Exception starting slicing: " + std::string(e.what()));
        set_status_message("Error starting slicing");
        return false;
    }
}

bool ProfessionalMainWindow::stop_slicing() {
    if (!slicer_app_) {
        return false;
    }

    try {
        slicer_app_->stop_slicing();

        state_.slicing_in_progress = false;
        state_.slicing_complete = false;

        set_status_message("Slicing stopped");

        return true;

    } catch (const std::exception& e) {
        logger_.error("Exception stopping slicing: " + std::string(e.what()));
        return false;
    }
}

bool ProfessionalMainWindow::export_gcode(const std::string& filepath) {
    if (!state_.slicing_complete || !slicer_app_) {
        set_status_message("No sliced model to export");
        return false;
    }

    try {
        set_status_message("Exporting G-code...");

        if (slicer_app_->export_gcode(filepath)) {
            state_.current_gcode_file = filepath;
            set_status_message("G-code exported: " + filepath);
            return true;
        } else {
            set_status_message("Failed to export G-code");
            return false;
        }

    } catch (const std::exception& e) {
        logger_.error("Exception exporting G-code: " + std::string(e.what()));
        set_status_message("Error exporting G-code");
        return false;
    }
}

void ProfessionalMainWindow::set_status_message(const std::string& message, float progress) {
    state_.status_message = message;
    state_.status_progress = progress;

    // Update ribbon system status
    if (ribbon_system_) {
        ribbon_system_->add_notification(message, ribbon::SystemNotification::Type::INFO);
    }
}

void ProfessionalMainWindow::set_theme(int theme_index) {
    state_.current_theme = theme_index;

    if (theme_manager_) {
        theme_manager_->set_theme(theme_index);
    }

    // Emit theme changed event
    EMIT_EVENT("theme_changed", name_, theme_index);
}

void ProfessionalMainWindow::set_layout_mode(LayoutConfig::Mode mode) {
    state_.current_layout_mode = mode;
    layout_manager_.set_layout_mode(mode);

    // Emit layout mode changed event
    EMIT_EVENT("layout_mode_changed", name_, mode);
}

void ProfessionalMainWindow::show_panel(const std::string& panel_id) {
    layout_manager_.show_panel(panel_id);
}

void ProfessionalMainWindow::hide_panel(const std::string& panel_id) {
    layout_manager_.hide_panel(panel_id);
}

void ProfessionalMainWindow::toggle_panel(const std::string& panel_id) {
    layout_manager_.toggle_panel(panel_id);
}

void ProfessionalMainWindow::register_core_components() {
    // Initialize component registry with core components
    component_registry_.set_auto_initialize(true);
    component_registry_.set_strict_dependencies(false);

    // Register layout panels
    register_layout_panels();
    setup_panel_renderers();
    connect_component_events();

    logger_.info("Core components registered");
}

void ProfessionalMainWindow::initialize_ui_layout() {
    // Configure layout manager
    layout_manager_.set_window_size(config_.window_size);
    layout_manager_.set_layout_mode(config_.default_layout_mode);
    layout_manager_.set_responsive_breakpoints(800.0f, 1200.0f);

    // Calculate initial layout
    layout_manager_.calculate_layout();

    logger_.info("UI layout initialized");
}

void ProfessionalMainWindow::register_layout_panels() {
    using namespace std::placeholders;

    // Register main viewport panel
    LayoutPanel main_viewport;
    main_viewport.id = "main_viewport";
    main_viewport.title = "3D Viewport";
    main_viewport.type = PanelType::MAIN_VIEWPORT;
    main_viewport.visible = true;
    main_viewport.render_callback = [this](LayoutPanel& panel) {
        render_3d_viewport();
    };

    layout_manager_.add_panel(main_viewport);

    // Register metrics panel (right panel)
    LayoutPanel metrics_panel;
    metrics_panel.id = "metrics_panel";
    metrics_panel.title = "Metrics";
    metrics_panel.type = PanelType::RIGHT_PANEL;
    metrics_panel.visible = true;
    metrics_panel.render_callback = [this](LayoutPanel& panel) {
        if (right_metrics_panel_) {
            right_metrics_panel_->render(state_.current_mesh, state_.print_config,
                                       state_.slicing_complete, state_.slicing_in_progress);
        }
    };

    layout_manager_.add_panel(metrics_panel);

    // Register settings panel (hidden by default when metrics panel is active)
    LayoutPanel settings_panel;
    settings_panel.id = "settings_panel";
    settings_panel.title = "Settings";
    settings_panel.type = PanelType::RIGHT_PANEL;
    settings_panel.visible = false;
    settings_panel.render_callback = [this](LayoutPanel& panel) {
        if (settings_panel_) {
            settings_panel_->render();
        }
    };

    layout_manager_.add_panel(settings_panel);

    // Register ribbon panel
    LayoutPanel ribbon_panel;
    ribbon_panel.id = "ribbon_panel";
    ribbon_panel.title = "Ribbon";
    ribbon_panel.type = PanelType::TOP_RIBBON;
    ribbon_panel.visible = true;
    ribbon_panel.render_callback = [this](LayoutPanel& panel) {
        if (ribbon_system_) {
            ribbon_system_->render(state_.hwnd, config_.window_size.x);
        }
    };

    layout_manager_.add_panel(ribbon_panel);

    logger_.info("Layout panels registered");
}

void ProfessionalMainWindow::setup_panel_renderers() {
    // Panel renderers are set up in register_layout_panels()
    // Additional panel configuration can be done here
}

void ProfessionalMainWindow::connect_component_events() {
    // Subscribe to component events
    SUBSCRIBE_TO_EVENT("theme_changed", [this](const Event& event) {
        if (const auto* theme_index = static_cast<const int*>(event.data)) {
            set_theme(*theme_index);
        }
    });

    SUBSCRIBE_TO_EVENT("layout_mode_changed", [this](const Event& event) {
        if (const auto* mode = static_cast<const LayoutConfig::Mode*>(event.data)) {
            set_layout_mode(*mode);
        }
    });

    logger_.info("Component events connected");
}

void ProfessionalMainWindow::setup_component_callbacks() {
    // Setup ribbon callbacks
    if (ribbon_system_) {
        ribbon_system_->set_file_callbacks(
            [this]() { load_model(show_file_open_dialog()); },
            [this]() { load_model(show_file_open_dialog()); },
            [this]() { export_gcode(show_file_save_dialog()); },
            [this]() { export_gcode(show_file_save_dialog()); },
            [this]() { export_gcode(show_file_save_dialog()); }
        );

        ribbon_system_->set_view_callbacks(
            [this]() { /* Reset view */ },
            [this]() { /* Zoom fit */ },
            [this]() { /* Zoom in */ },
            [this]() { /* Zoom out */ },
            [this]() { /* Toggle wireframe */ },
            [this]() { /* Toggle axes */ }
        );
    }

    // Setup settings callbacks
    if (settings_panel_) {
        settings_panel_->set_on_settings_changed([this]() {
            sync_slicer_with_ui_state();
        });
    }

    logger_.info("Component callbacks setup");
}

void ProfessionalMainWindow::setup_theme_integration() {
    if (!theme_manager_) {
        return;
    }

    // Initialize theme manager
    theme_manager_->initialize(state_.hwnd);

    // Set current theme
    theme_manager_->set_theme(state_.current_theme);

    logger_.info("Theme integration setup");
}

void ProfessionalMainWindow::setup_ribbon_integration() {
    if (!ribbon_system_) {
        return;
    }

    // Initialize ribbon system
    ribbon_system_->update_system_info();
    ribbon_system_->set_model_status(state_.model_loaded, state_.triangle_count, state_.vertex_count);
    ribbon_system_->set_slicing_status(state_.slicing_in_progress, state_.slicing_complete);

    logger_.info("Ribbon integration setup");
}

void ProfessionalMainWindow::setup_settings_integration() {
    if (!settings_panel_) {
        return;
    }

    // Initialize settings panel
    settings_panel_->sync_from_config();

    logger_.info("Settings integration setup");
}

void ProfessionalMainWindow::setup_metrics_panel_integration() {
    if (!right_metrics_panel_) {
        return;
    }

    // Setup callbacks for metrics panel
    right_metrics_panel_->set_on_settings_requested([this]() {
        // Show settings panel, hide metrics panel
        layout_manager_.set_panel_visible("metrics_panel", false);
        layout_manager_.set_panel_visible("settings_panel", true);
    });

    right_metrics_panel_->set_on_export_requested([this]() {
        export_gcode(show_file_save_dialog());
    });

    logger_.info("Metrics panel integration setup");
}

void ProfessionalMainWindow::setup_slicing_callbacks() {
    if (!slicer_app_) {
        return;
    }

    // Setup slicer app callbacks
    slicer_app_->set_progress_callback([this](float progress) {
        on_slicing_state_changed(true, false, progress);
    });

    slicer_app_->set_completion_callback([this]() {
        on_slicing_state_changed(false, true, 1.0f);
    });

    slicer_app_->set_error_callback([this](const std::string& error) {
        set_status_message("Slicing error: " + error);
        show_error_message("Slicing Error", error);
    });

    logger_.info("Slicing callbacks setup");
}

void ProfessionalMainWindow::on_slicing_state_changed(bool in_progress, bool complete, float progress) {
    state_.slicing_in_progress = in_progress;
    state_.slicing_complete = complete;

    if (in_progress) {
        EMIT_EVENT("slicing_started", name_, std::string());
    } else if (complete) {
        EMIT_EVENT("slicing_complete", name_, std::string());
    }

    if (progress >= 0.0f) {
        EMIT_EVENT("slicing_progress", name_, progress);
    }

    // Update ribbon system
    if (ribbon_system_) {
        ribbon_system_->set_slicing_status(in_progress, complete);
    }

    // Update metrics panel when slicing completes
    if (right_metrics_panel_ && (in_progress || complete)) {
        right_metrics_panel_->calculate_metrics(state_.current_mesh, state_.print_config);
    }

    update_slicing_statistics();
}

void ProfessionalMainWindow::update_slicing_statistics() {
    if (!slicer_app_) {
        return;
    }

    // Get slicing statistics from slicer app
    // This would be implemented based on SlicerApp's capabilities
}

void ProfessionalMainWindow::sync_ui_with_slicer_state() {
    // Synchronize UI components with current slicer state
    if (slicer_app_) {
        // Update model status
        state_.model_loaded = slicer_app_->is_model_loaded();

        // Update slicing status
        state_.slicing_in_progress = slicer_app_->is_slicing();
        state_.slicing_complete = slicer_app_->is_slicing_complete();

        // Update mesh data if available
        if (const auto* mesh = slicer_app_->get_mesh()) {
            state_.current_mesh = *mesh;
            state_.triangle_count = mesh->triangles.size();
            state_.vertex_count = mesh->vertices.size();
        }
    }
}

void ProfessionalMainWindow::sync_slicer_with_ui_state() {
    // Synchronize slicer with current UI state
    if (slicer_app_ && settings_panel_) {
        // Apply settings from UI to slicer
        settings_panel_->sync_to_config();
        slicer_app_->configure_slicing(state_.print_config);
    }
}

void ProfessionalMainWindow::update_all_component_states() {
    // Update all component states based on current application state
    if (ribbon_system_) {
        ribbon_system_->set_model_status(state_.model_loaded, state_.triangle_count, state_.vertex_count);
        ribbon_system_->set_slicing_status(state_.slicing_in_progress, state_.slicing_complete);
    }

    if (settings_panel_ && state_.model_loaded) {
        settings_panel_->sync_from_config();
    }
}

void ProfessionalMainWindow::render_3d_viewport() {
    // This is where the 3D model rendering would happen
    // For now, we'll show a placeholder

    ImGui::Text("3D Viewport");
    ImGui::Text("Model: %s", state_.current_model_file.c_str());
    ImGui::Text("Triangles: %d", state_.triangle_count);
    ImGui::Text("Vertices: %d", state_.vertex_count);

    if (state_.model_loaded) {
        ImGui::Text("Model loaded successfully");
    } else {
        ImGui::Text("No model loaded");
        if (ImGui::Button("Load Model")) {
            load_model(show_file_open_dialog());
        }
    }
}

std::string ProfessionalMainWindow::show_file_open_dialog() {
    OPENFILENAME ofn = {0};
    TCHAR szFile[MAX_PATH] = {0};

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = state_.hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"3D Model Files\0*.stl;*.obj;*.3mf;*.ply;*.step\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileName(&ofn) == TRUE) {
        return std::string(szFile, szFile + lstrlen(szFile));
    }

    return "";
}

std::string ProfessionalMainWindow::show_file_save_dialog(const std::string& default_name) {
    OPENFILENAME ofn = {0};
    TCHAR szFile[MAX_PATH] = {0};

    // Copy default name if provided
    if (!default_name.empty()) {
        std::wstring wdefault(default_name.begin(), default_name.end());
        wcscpy_s(szFile, wdefault.c_str());
    }

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = state_.hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"G-code Files\0*.gcode\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (GetSaveFileName(&ofn) == TRUE) {
        return std::string(szFile, szFile + lstrlen(szFile));
    }

    return "";
}

void ProfessionalMainWindow::handle_file_drop(const std::string& filepath) {
    std::string ext = std::filesystem::path(filepath).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    // Supported 3D model formats
    if (ext == ".stl" || ext == ".obj" || ext == ".3mf" || ext == ".ply" || ext == ".step") {
        load_model(filepath);
    } else {
        show_error_message("Unsupported File", "Unsupported file format: " + ext);
    }
}

void ProfessionalMainWindow::handle_window_resize(int width, int height) {
    layout_manager_.handle_window_resize(ImVec2(static_cast<float>(width), static_cast<float>(height)));
    update_layout_for_window_size();
}

void ProfessionalMainWindow::handle_keyboard_input() {
    // Handle keyboard shortcuts
    handle_shortcuts();
}

void ProfessionalMainWindow::handle_mouse_input() {
    // Mouse input handling would be implemented here
}

void ProfessionalMainWindow::handle_shortcuts() {
    auto& io = ImGui::GetIO();

    if (io.KeyCtrl) {
        switch (io.KeysDown[static_cast<int>('O')]) {
            case true:  // Ctrl+O - Open file
                load_model(show_file_open_dialog());
                break;
            case 'S':  // Ctrl+S - Save
                if (state_.slicing_complete) {
                    export_gcode(show_file_save_dialog());
                }
                break;
        }
    }

    // Toggle debug mode with F1
    if (ImGui::IsKeyPressed(ImGuiKey_F1)) {
        state_.show_demo = !state_.show_demo;
    }
}

void ProfessionalMainWindow::update_layout_for_window_size() {
    layout_manager_.calculate_layout();
}

void ProfessionalMainWindow::optimize_for_large_models() {
    // Adjust rendering quality based on triangle count
    if (state_.triangle_count > 100000) {
        // Enable optimizations for large models
        adjust_rendering_quality();
    }
}

void ProfessionalMainWindow::adjust_rendering_quality() {
    // Adjust rendering quality based on performance
    if (state_.fps < 30.0f) {
        // Reduce rendering quality
    } else if (state_.fps > 60.0f) {
        // Increase rendering quality
    }
}

void ProfessionalMainWindow::center_window_on_screen() {
    if (!state_.hwnd) return;

    RECT work_area;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &work_area, 0);

    int work_width = work_area.right - work_area.left;
    int work_height = work_area.bottom - work_area.top;

    RECT window_rect;
    GetWindowRect(state_.hwnd, &window_rect);

    int window_width = window_rect.right - window_rect.left;
    int window_height = window_rect.bottom - window_rect.top;

    int x = work_area.left + (work_width - window_width) / 2;
    int y = work_area.top + (work_height - window_height) / 2;

    SetWindowPos(state_.hwnd, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

ImVec2 ProfessionalMainWindow::get_window_size() const {
    return config_.window_size;
}

ImVec2 ProfessionalMainWindow::get_content_scale() const {
    return ImVec2(1.0f, 1.0f);  // Default scale
}

bool ProfessionalMainWindow::is_window_focused() const {
    return state_.hwnd == GetForegroundWindow();
}

bool ProfessionalMainWindow::is_window_maximized() const {
    WINDOWPLACEMENT wp = {sizeof(wp)};
    return GetWindowPlacement(state_.hwnd, &wp) && (wp.showCmd == SW_SHOWMAXIMIZED);
}

void ProfessionalMainWindow::maximize_window() {
    ShowWindow(state_.hwnd, SW_SHOWMAXIMIZED);
}

void ProfessionalMainWindow::minimize_window() {
    ShowWindow(state_.hwnd, SW_SHOWMINIMIZED);
}

void ProfessionalMainWindow::restore_window() {
    ShowWindow(state_.hwnd, SW_RESTORE);
}

void ProfessionalMainWindow::toggle_fullscreen() {
    static bool is_fullscreen = false;
    static WINDOWPLACEMENT prev_placement = {sizeof(prev_placement)};

    if (!is_fullscreen) {
        // Save current window placement
        GetWindowPlacement(state_.hwnd, &prev_placement);

        // Switch to fullscreen
        SetWindowLong(state_.hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowLong(state_.hwnd, GWL_EXSTYLE, WS_EX_TOPMOST);

        // Set fullscreen size
        RECT screen_rect;
        GetWindowRect(GetDesktopWindow(), &screen_rect);
        SetWindowPos(state_.hwnd, NULL, 0, 0, screen_rect.right - screen_rect.left,
                     screen_rect.bottom - screen_rect.top, SWP_FRAMECHANGED);

        is_fullscreen = true;
    } else {
        // Restore windowed mode
        SetWindowLong(state_.hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW);
        SetWindowLong(state_.hwnd, GWL_EXSTYLE, WS_EX_APPWINDOW | WS_EX_WINDOWEDGE);

        // Restore previous placement
        SetWindowPlacement(state_.hwnd, &prev_placement);

        is_fullscreen = false;
    }

    EMIT_EVENT(WindowEvents::WINDOW_FULLSCREEN_TOGGLED, name_, is_fullscreen);
}

void ProfessionalMainWindow::set_window_title(const std::string& title) {
    config_.window_title = title;
    if (state_.hwnd) {
        SetWindowText(state_.hwnd, std::wstring(title.begin(), title.end()).c_str());
    }
}

void ProfessionalMainWindow::resize_window(int width, int height) {
    if (state_.hwnd) {
        SetWindowPos(state_.hwnd, NULL, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER);
    }
}

void ProfessionalMainWindow::show_error_message(const std::string& title, const std::string& message) {
    MessageBox(state_.hwnd, std::wstring(message.begin(), message.end()).c_str(),
              std::wstring(title.begin(), title.end()).c_str(), MB_ICONERROR | MB_OK);
}

void ProfessionalMainWindow::show_info_message(const std::string& title, const std::string& message) {
    MessageBox(state_.hwnd, std::wstring(message.begin(), message.end()).c_str(),
              std::wstring(title.begin(), title.end()).c_str(), MB_ICONINFORMATION | MB_OK);
}

void ProfessionalMainWindow::add_notification(const std::string& message, ribbon::SystemNotification::Type type) {
    if (ribbon_system_) {
        ribbon_system_->add_notification(message, type);
    }
}

void ProfessionalMainWindow::handle_d3d11_error(HRESULT hr, const std::string& context) {
    logger_.error("D3D11 error in " + context + ": 0x" + std::to_string(hr));
}

void ProfessionalMainWindow::handle_component_error(const std::string& component, const std::string& error) {
    logger_.error("Component error in " + component + ": " + error);
    set_status_message("Error in " + component + ": " + error);
}

void ProfessionalMainWindow::attempt_recovery() {
    logger_.info("Attempting error recovery...");

    // Try to recover from common errors
    if (!state_.initialized) {
        // Try to reinitialize
        shutdown();
        initialize();
    }
}

void ProfessionalMainWindow::save_user_preferences() {
    try {
        // Save window state
        WINDOWPLACEMENT wp = {sizeof(wp)};
        GetWindowPlacement(state_.hwnd, &wp);

        // Save preferences to file or registry
        // This would be implemented based on specific requirements

    } catch (const std::exception& e) {
        logger_.error("Exception saving user preferences: " + std::string(e.what()));
    }
}

void ProfessionalMainWindow::load_user_preferences() {
    try {
        // Load preferences from file or registry
        // This would be implemented based on specific requirements

    } catch (const std::exception& e) {
        logger_.error("Exception loading user preferences: " + std::string(e.what()));
    }
}

bool ProfessionalMainWindow::is_key_pressed(int vkey) const {
    return (GetKeyState(vkey) & 0x8000) != 0;
}

// ═══════════════════════════════════════════════════════════════════════════
// ProfessionalMainWindowFactory Implementation
// ═══════════════════════════════════════════════════════════════════════════

std::unique_ptr<ProfessionalMainWindow> ProfessionalMainWindowFactory::create_window(
    const ProfessionalWindowConfig& config) {
    auto window = std::make_unique<ProfessionalMainWindow>(config);

    if (!window->initialize()) {
        return nullptr;
    }

    configure_default_settings(*window);
    setup_default_themes(*window);
    initialize_default_callbacks(*window);

    return window;
}

void ProfessionalMainWindowFactory::configure_default_settings(ProfessionalMainWindow& window) {
    // Configure default window settings
    // This would include setting up default layouts, themes, etc.
}

void ProfessionalMainWindowFactory::setup_default_themes(ProfessionalMainWindow& window) {
    // Setup default themes
    if (auto* theme_manager = window.get_theme_manager()) {
        // Initialize default themes
        theme_manager->initialize(window.get_state().hwnd);
    }
}

void ProfessionalMainWindowFactory::initialize_default_callbacks(ProfessionalMainWindow& window) {
    // Initialize default event callbacks
    window.set_on_model_loaded([](const std::string& filepath) {
        std::cout << "Model loaded: " << filepath << std::endl;
    });

    window.set_on_slicing_started([]() {
        std::cout << "Slicing started" << std::endl;
    });

    window.set_on_slicing_complete([]() {
        std::cout << "Slicing completed" << std::endl;
    });
}

// ═══════════════════════════════════════════════════════════════════════════
// Global Functions
// ═══════════════════════════════════════════════════════════════════════════

ProfessionalMainWindow* get_professional_main_window() {
    static ProfessionalMainWindow* instance = nullptr;
    return instance;
}

void register_professional_main_window_component() {
    auto& registry = get_component_registry();

    registry.register_component<ProfessionalMainWindow>({
        .name = "ProfessionalMainWindow",
        .type = "MainWindow",
        .description = "Professional main window for TurboSnail",
        .priority = 0,
        .auto_initialize = true,
        .required = true
    });
}

} // namespace professional
} // namespace gui
} // namespace turbo_snail