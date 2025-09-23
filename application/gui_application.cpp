/**
 * @file gui_application.cpp
 * @brief Implementation of GUI application class
 */

#include "gui_application.hpp"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <commdlg.h>
#include <shlobj.h>
#include <iostream>
#include <chrono>
#include <thread>

// External ImGui Win32 backend function
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace turbo_snail {

GUIApplication::GUIApplication(const GUIConfig& config)
    : config_(config), logger_(utils::Logger::instance()),
      hwnd_(nullptr), device_(nullptr), context_(nullptr), swap_chain_(nullptr),
      render_target_view_(nullptr), initialized_(false), model_loaded_(false),
      slicing_complete_(false), slicing_in_progress_(false), show_demo_window_(false),
      show_metrics_(true), show_settings_(true), simple_mode_(config.mode == GUIMode::SIMPLE) {

    // Initialize frame statistics
    frame_stats_.fps = 0.0f;
    frame_stats_.frame_time = 0.0f;
    frame_stats_.frame_count = 0;
    frame_stats_.last_fps_update = std::chrono::steady_clock::now();
    frame_stats_.last_frame_time = std::chrono::steady_clock::now();

    // Initialize slicing statistics
    slicing_stats_.triangles = 0;
    slicing_stats_.layers = 0;
    slicing_stats_.contours = 0;
    slicing_stats_.print_time = 0.0;
    slicing_stats_.filament_used = 0.0;
    slicing_stats_.processing_time = 0.0;

    logger_.info("🖥️  GUI Application created with " +
                std::string(config_.mode == GUIMode::SIMPLE ? "Simple" : "Advanced") + " mode");
}

GUIApplication::~GUIApplication() {
    if (initialized_) {
        logger_.info("👋 GUI Application shutting down");

        // Cleanup ImGui
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        // Cleanup D3D11 resources
        cleanup_render_target();
        if (swap_chain_) swap_chain_->Release();
        if (context_) context_->Release();
        if (device_) device_->Release();

        // Destroy window
        if (hwnd_) {
            DestroyWindow(hwnd_);
            UnregisterClass(L"TurboSnailGUI", GetModuleHandle(NULL));
        }
    }
}

bool GUIApplication::initialize() {
    try {
        logger_.info("🚀 Initializing GUI Application...");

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

        initialized_ = true;
        logger_.info("✅ GUI Application initialized successfully");

        return true;

    } catch (const std::exception& e) {
        logger_.error("💥 GUI Application initialization failed: " + std::string(e.what()));
        return false;
    }
}

int GUIApplication::run() {
    if (!initialized_) {
        logger_.error("Application not initialized");
        return 1;
    }

    logger_.info("🔄 Starting GUI main loop");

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

    logger_.info("👋 GUI main loop ended");
    return static_cast<int>(msg.wParam);
}

bool GUIApplication::create_window() {
    // Register window class
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, window_proc, 0L, 0L,
                      GetModuleHandle(NULL), NULL, NULL, NULL, NULL,
                      L"TurboSnailGUI", NULL };

    if (!RegisterClassEx(&wc)) {
        logger_.error("Failed to register window class");
        return false;
    }

    // Create window
    hwnd_ = CreateWindowEx(
        WS_EX_ACCEPTFILES,  // Enable drag and drop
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

bool GUIApplication::initialize_d3d11() {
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
    UINT createDeviceFlags = 0;

    if (config_.enable_d3d11_debug) {
        createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
    }

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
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

bool GUIApplication::initialize_imgui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    // Setup ImGui style
    ImGui::StyleColorsDark();

    // Initialize backends
    ImGui_ImplWin32_Init(hwnd_);
    ImGui_ImplDX11_Init(device_, context_);

    logger_.info("ImGui initialized successfully");
    return true;
}

void GUIApplication::create_render_target() {
    ID3D11Texture2D* back_buffer;
    swap_chain_->GetBuffer(0, IID_PPV_ARGS(&back_buffer));
    device_->CreateRenderTargetView(back_buffer, nullptr, &render_target_view_);
    back_buffer->Release();
}

void GUIApplication::cleanup_render_target() {
    if (render_target_view_) {
        render_target_view_->Release();
        render_target_view_ = nullptr;
    }
}

void GUIApplication::render_frame() {
    auto frame_start = std::chrono::steady_clock::now();

    // Start ImGui frame
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    // Render main UI
    render_ui();

    // Rendering
    ImGui::Render();
    float clear_color[4] = { 0.1f, 0.1f, 0.1f, 1.0f };
    context_->ClearRenderTargetView(render_target_view_, clear_color);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    // Present
    if (config_.enable_vsync) {
        swap_chain_->Present(1, 0);
    } else {
        swap_chain_->Present(0, 0);
    }

    // Update frame statistics
    update_frame_stats();
}

void GUIApplication::update_frame_stats() {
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

void GUIApplication::render_ui() {
    // Main menu bar
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open Model...", "Ctrl+O")) {
                auto filename = show_file_open_dialog();
                if (!filename.empty()) {
                    load_model(filename);
                }
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Alt+F4")) {
                PostMessage(hwnd_, WM_CLOSE, 0, 0);
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Metrics", nullptr, &show_metrics_);
            ImGui::MenuItem("Settings", nullptr, &show_settings_);
            ImGui::Separator();
            ImGui::MenuItem("Demo Window", nullptr, &show_demo_window_);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("About")) {
                // Show about dialog
            }
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    // Main viewport
    ImGui::SetNextWindowPos(ImVec2(0, 20), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(config_.window_width, config_.window_height - 20), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Main Window", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        // Render viewport (placeholder for now)
        render_viewport();

        // Render settings panel if enabled
        if (show_settings_) {
            ImGui::SameLine();
            render_settings_panel();
        }

        // Render metrics panel if enabled
        if (show_metrics_) {
            ImGui::SameLine();
            render_metrics_panel();
        }
    }
    ImGui::End();

    // Demo window
    if (show_demo_window_) {
        ImGui::ShowDemoWindow(&show_demo_window_);
    }
}

void GUIApplication::render_viewport() {
    ImGui::BeginChild("Viewport", ImVec2(600, 500), true);

    if (model_loaded_) {
        ImGui::Text("📁 Model: %s", current_model_file_.c_str());
        ImGui::Text("🔺 Triangles: %zu", slicing_stats_.triangles);
        ImGui::Text("📐 Dimensions: %.1f x %.1f x %.1f mm",
                   100.0f, 100.0f, 100.0f); // Placeholder

        ImGui::Separator();

        if (!slicing_complete_) {
            if (ImGui::Button("🔄 Slice Model")) {
                slice_model();
            }
        } else {
            ImGui::Text("✅ Slicing Complete");
            ImGui::Text("📚 Layers: %zu", slicing_stats_.layers);
            ImGui::Text("⏱️  Print Time: %.1f min", slicing_stats_.print_time);
            ImGui::Text("🧵 Filament: %.1f mm", slicing_stats_.filament_used);

            if (ImGui::Button("💾 Export G-Code")) {
                auto filename = show_file_save_dialog();
                if (!filename.empty()) {
                    export_gcode(filename);
                }
            }
        }
    } else {
        ImGui::Text("📭 No model loaded");
        ImGui::Text("Drop a .stl, .obj, or .3mf file here");
        ImGui::Text("or use File -> Open Model...");

        if (ImGui::Button("📁 Open Model")) {
            auto filename = show_file_open_dialog();
            if (!filename.empty()) {
                load_model(filename);
            }
        }
    }

    ImGui::EndChild();
}

void GUIApplication::render_settings_panel() {
    ImGui::BeginChild("Settings", ImVec2(300, 500), true);

    ImGui::Text("⚙️  Print Settings");

    // Basic settings controls
    static float layer_height = 0.2f;
    static float infill = 20.0f;
    static float speed = 60.0f;

    ImGui::SliderFloat("Layer Height (mm)", &layer_height, 0.05f, 0.4f);
    ImGui::SliderFloat("Infill (%)", &infill, 5.0f, 100.0f);
    ImGui::SliderFloat("Print Speed (mm/s)", &speed, 20.0f, 150.0f);

    ImGui::Separator();

    // Quality presets
    const char* presets[] = { "PLA Standard - Standard", "PLA Standard - Fine", "PLA Standard - Draft" };
    static int current_preset = 0;
    ImGui::Combo("Quality Preset", &current_preset, presets, IM_ARRAYSIZE(presets));

    ImGui::EndChild();
}

void GUIApplication::render_metrics_panel() {
    ImGui::BeginChild("Metrics", ImVec2(250, 500), true);

    ImGui::Text("📊 Performance Metrics");
    ImGui::Text("FPS: %.1f", frame_stats_.fps);
    ImGui::Text("Frame Time: %.2f ms", frame_stats_.frame_time);

    ImGui::Separator();

    if (model_loaded_) {
        ImGui::Text("📈 Model Metrics");
        ImGui::Text("Triangles: %zu", slicing_stats_.triangles);
        ImGui::Text("Layers: %zu", slicing_stats_.layers);
        ImGui::Text("Contours: %zu", slicing_stats_.contours);
    }

    ImGui::EndChild();
}

LRESULT CALLBACK GUIApplication::window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Get application instance
    GUIApplication* app = reinterpret_cast<GUIApplication*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    if (app && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
        return true;
    }

    switch (msg) {
        case WM_SIZE:
            if (app && app->device_ != nullptr && wParam != SIZE_MINIMIZED) {
                app->cleanup_render_target();
                app->swap_chain_->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
                app->create_render_target();
            }
            return 0;

        case WM_DROPFILES:
            if (app) {
                HDROP hDrop = (HDROP)wParam;
                char szFileName[MAX_PATH] = {0};

                if (DragQueryFileA(hDrop, 0, szFileName, MAX_PATH) > 0) {
                    app->handle_file_drop(szFileName);
                }

                DragFinish(hDrop);
                return 0;
            }
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

std::string GUIApplication::show_file_open_dialog() {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd_;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "3D Model Files\0*.stl;*.obj;*.3mf;*.ply;*.step\0STL Files\0*.stl\0OBJ Files\0*.obj\03MF Files\0*.3mf\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameA(&ofn) == TRUE) {
        return std::string(szFile);
    }
    return "";
}

std::string GUIApplication::show_file_save_dialog(const std::string& default_name) {
    OPENFILENAMEA ofn;
    char szFile[260] = {0};

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd_;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);

    if (!default_name.empty()) {
        strcpy_s(szFile, default_name.c_str());
    }

    ofn.lpstrFilter = "G-code Files\0*.gcode\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (GetSaveFileNameA(&ofn) == TRUE) {
        return std::string(szFile);
    }
    return "";
}

void GUIApplication::handle_file_drop(const std::string& filename) {
    logger_.info("File dropped: " + filename);
    load_model(filename);
}

bool GUIApplication::load_model(const std::string& filename) {
    try {
        logger_.info("📥 Loading model: " + filename);

        // For now, simulate loading
        current_model_file_ = filename;
        model_loaded_ = true;
        slicing_complete_ = false;

        // Simulate model statistics
        slicing_stats_.triangles = 1000; // Placeholder
        slicing_stats_.layers = 100;      // Placeholder

        logger_.info("✅ Model loaded successfully");
        return true;

    } catch (const std::exception& e) {
        logger_.error("❌ Failed to load model: " + std::string(e.what()));
        return false;
    }
}

bool GUIApplication::slice_model() {
    if (!model_loaded_) {
        logger_.error("Cannot slice: No model loaded");
        return false;
    }

    try {
        logger_.info("🔪 Starting slicing...");

        slicing_in_progress_ = true;

        // Simulate slicing process
        for (int i = 0; i <= 100; i += 10) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            // Update progress here if needed
        }

        // Simulate results
        slicing_stats_.layers = 100;
        slicing_stats_.contours = 500;
        slicing_stats_.print_time = 120.5;
        slicing_stats_.filament_used = 2500.0;
        slicing_stats_.processing_time = 5.2;

        slicing_in_progress_ = false;
        slicing_complete_ = true;

        logger_.info("✅ Slicing completed successfully");
        return true;

    } catch (const std::exception& e) {
        logger_.error("❌ Slicing failed: " + std::string(e.what()));
        slicing_in_progress_ = false;
        return false;
    }
}

bool GUIApplication::export_gcode(const std::string& filename) {
    if (!slicing_complete_) {
        logger_.error("Cannot export: Slicing not complete");
        return false;
    }

    try {
        logger_.info("💾 Exporting G-code to: " + filename);

        // Simulate G-code generation
        std::ofstream file(filename);
        if (file.is_open()) {
            file << "; TurboSnail Generated G-code\n";
            file << "; Model: " << current_model_file_ << "\n";
            file << "; Layers: " << slicing_stats_.layers << "\n";
            file << "; Print Time: " << slicing_stats_.print_time << " min\n";
            file << "; Filament: " << slicing_stats_.filament_used << " mm\n";
            file.close();

            current_gcode_file_ = filename;
            logger_.info("✅ G-code exported successfully");
            return true;
        } else {
            logger_.error("Failed to create output file");
            return false;
        }

    } catch (const std::exception& e) {
        logger_.error("❌ Export failed: " + std::string(e.what()));
        return false;
    }
}

} // namespace turbo_snail