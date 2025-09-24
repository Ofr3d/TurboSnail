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
#include <fstream>
#include "../../config/gcode/print_config.hpp"
#include "../../engine/geometry/geometry_types.hpp"

// External ImGui Win32 backend function
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace turbo_snail {

GUIApplication::GUIApplication(const GUIConfig& config)
    : config_(config), logger_(utils::Logger::instance()),
      hwnd_(nullptr), device_(nullptr), context_(nullptr), swap_chain_(nullptr),
      render_target_view_(nullptr), initialized_(false), model_loaded_(false),
      slicing_complete_(false), slicing_in_progress_(false), show_demo_window_(false),
      show_metrics_(true), show_settings_(true), show_layer_preview_(false), simple_mode_(config.mode == GUIMode::SIMPLE) {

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

        // Initialize integrated GUI components after slicer_app is created
        model_viewer_ = std::make_unique<gui::d3d11_viewer::D3D11ModelViewer>();
        metrics_panel_ = std::make_unique<gui::metrics::AdvancedMetricsPanel>();
        settings_panel_ = std::make_unique<gui::settings::CompleteTabbedSettings>(slicer_app_->get_config());
        ribbon_system_ = std::make_unique<gui::ribbon::TopRibbonSystem>();
        theme_manager_ = std::make_unique<gui::theme::ThemeManager>();
        layer_renderer_ = std::make_unique<ui::simulation::LayerRenderer>();

        // Initialize D3D11 viewer with device and context
        if (model_viewer_ && device_ && context_) {
            if (!model_viewer_->InitializeD3D11(device_, context_)) {
                logger_.error("❌ Failed to initialize D3D11 model viewer");
                return false;
            }
        }

        // Initialize layer renderer with device and context
        if (layer_renderer_ && device_ && context_) {
            if (!layer_renderer_->Initialize(device_, context_)) {
                logger_.error("❌ Failed to initialize layer renderer");
                return false;
            }
        }

        // Setup callbacks and integrations
        setup_ribbon_callbacks();
        setup_metrics_callbacks();
        setup_settings_callbacks();

        // Initialize theme
        theme_manager_->apply_theme(config_.theme);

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
    // Update ribbon system with current performance metrics
    if (ribbon_system_) {
        ribbon_system_->update_performance_metrics(frame_stats_.fps, frame_stats_.frame_time);
        ribbon_system_->set_model_status(model_loaded_, static_cast<int>(slicing_stats_.triangles), 0);
        ribbon_system_->set_slicing_status(slicing_in_progress_, slicing_complete_);
    }

    // Render top ribbon system
    if (ribbon_system_) {
        ribbon_system_->render(hwnd_, static_cast<float>(config_.window_width));
    }

    // Main menu bar (simplified when ribbon is present)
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
            if (slicing_complete_) {
                ImGui::MenuItem("Layer Preview", nullptr, &show_layer_preview_);
            }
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

    // Main viewport (account for ribbon height)
    float ribbon_height = ribbon_system_ ? 120.0f : 20.0f;
    ImGui::SetNextWindowPos(ImVec2(0, ribbon_height), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(config_.window_width, config_.window_height - ribbon_height), ImGuiCond_FirstUseEver);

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

        // Render layer preview if enabled
        if (show_layer_preview_ && slicing_complete_) {
            ImGui::SameLine();
            render_layer_preview();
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

    if (model_loaded_ && slicer_app_ && slicer_app_->has_mesh()) {
        // Get mesh data from slicer app
        const auto& mesh = slicer_app_->get_mesh();
        const auto& bounds = mesh.get_bounding_box();
        auto size = bounds.size();

        ImGui::Text("📁 Model: %s", current_model_file_.c_str());
        ImGui::Text("🔺 Triangles: %zu", mesh.triangles.size());
        ImGui::Text("📐 Dimensions: %.1f x %.1f x %.1f mm",
                   size.x, size.y, size.z);

        ImGui::Separator();

        // Get viewport size for 3D rendering
        ImVec2 viewport_size = ImGui::GetContentRegionAvail();
        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();

        // Reserve space for 3D viewer (reduce height for controls)
        viewport_size.y -= 80.0f;

        // Render 3D model using D3D11 viewer
        if (model_viewer_ && device_ && context_) {
            // Filament color based on material type
            ImVec4 filament_color = ImVec4(0.8f, 0.3f, 0.1f, 1.0f); // Default PLA orange

            // Set printer profile for build plate
            config::PrinterProfile profile;
            if (slicer_app_) {
                profile = slicer_app_->get_config().get_current_printer_profile();
            }
            model_viewer_->SetPrinterProfile(profile);

            // Render the 3D model
            model_viewer_->Render(
                device_, context_, mesh, bounds,
                static_cast<int>(mesh.triangles.size()),
                filament_color, viewport_size, canvas_pos
            );

            // Handle input for 3D viewer
            model_viewer_->HandleInput(viewport_size, canvas_pos);

            ImGui::Dummy(viewport_size);
        }

        // Slicing controls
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
    ImGui::BeginChild("Settings", ImVec2(300, 500), false);

    if (settings_panel_ && slicer_app_) {
        // Render the complete tabbed settings interface
        settings_panel_->render();

        // Sync settings back to slicer app if changed
        if (settings_panel_->has_unsaved_changes()) {
            settings_panel_->sync_to_config();
        }
    } else {
        ImGui::Text("⚙️  Print Settings");
        ImGui::Text("Settings panel not available");
    }

    ImGui::EndChild();
}

void GUIApplication::render_metrics_panel() {
    ImGui::BeginChild("Metrics", ImVec2(250, 500), false);

    if (metrics_panel_ && slicer_app_ && slicer_app_->has_mesh()) {
        // Get current mesh and config for metrics calculation
        const auto& mesh = slicer_app_->get_mesh();
        const auto& config = slicer_app_->get_config();

        // Render the advanced metrics panel
        metrics_panel_->render(mesh, config, slicing_complete_, slicing_in_progress);

        // Update metrics when slicing is complete
        if (slicing_complete_) {
            metrics_panel_->calculate_metrics(mesh, config);
            metrics_panel_->analyze_layers(mesh, config);
            metrics_panel_->analyze_optimizations(mesh, config);
        }
    } else {
        // Fallback to basic metrics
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

        if (!slicer_app_) {
            logger_.error("SlicerApp not initialized");
            return false;
        }

        // Load model using real SlicerApp
        if (slicer_app_->load_model(filename)) {
            current_model_file_ = filename;
            model_loaded_ = true;
            slicing_complete_ = false;

            // Get actual model statistics
            const auto& mesh = slicer_app_->get_mesh();
            slicing_stats_.triangles = mesh.triangles.size();
            slicing_stats_.layers = 100; // Will be calculated after slicing

            logger_.info("✅ Model loaded successfully: %zu triangles", mesh.triangles.size());
            return true;
        } else {
            logger_.error("❌ Failed to load model through SlicerApp");
            return false;
        }

    } catch (const std::exception& e) {
        logger_.error("❌ Failed to load model: " + std::string(e.what()));
        return false;
    }
}

bool GUIApplication::slice_model() {
    if (!model_loaded_ || !slicer_app_) {
        logger_.error("Cannot slice: No model loaded or slicer not initialized");
        return false;
    }

    try {
        logger_.info("🔪 Starting slicing...");

        slicing_in_progress_ = true;

        // Perform real slicing using SlicerApp
        if (slicer_app_->slice_model()) {
            // Get actual slicing results
            const auto& results = slicer_app_->get_slicing_results();

            slicing_stats_.layers = results.total_layers;
            slicing_stats_.contours = results.total_contours;
            slicing_stats_.print_time = results.estimated_print_time;
            slicing_stats_.filament_used = results.total_filament_used;
            slicing_stats_.processing_time = results.processing_time;

            slicing_in_progress_ = false;
            slicing_complete_ = true;

            logger_.info("✅ Slicing completed successfully: %zu layers, %.1f min print time",
                        slicing_stats_.layers, slicing_stats_.print_time);
            return true;
        } else {
            logger_.error("❌ Slicing failed through SlicerApp");
            slicing_in_progress_ = false;
            return false;
        }

    } catch (const std::exception& e) {
        logger_.error("❌ Slicing failed: " + std::string(e.what()));
        slicing_in_progress_ = false;
        return false;
    }
}

bool GUIApplication::export_gcode(const std::string& filename) {
    if (!slicing_complete_ || !slicer_app_) {
        logger_.error("Cannot export: Slicing not complete or slicer not initialized");
        return false;
    }

    try {
        logger_.info("💾 Exporting G-code to: " + filename);

        // Export G-code using real SlicerApp
        if (slicer_app_->export_gcode(filename)) {
            current_gcode_file_ = filename;
            logger_.info("✅ G-code exported successfully to: " + filename);
            return true;
        } else {
            logger_.error("❌ Failed to export G-code through SlicerApp");
            return false;
        }

    } catch (const std::exception& e) {
        logger_.error("❌ Export failed: " + std::string(e.what()));
        return false;
    }
}

void GUIApplication::setup_ribbon_callbacks() {
    if (!ribbon_system_) return;

    // File operation callbacks
    ribbon_system_->set_file_callbacks(
        [this]() { /* New */ },  // on_new
        [this]() {  // on_open
            auto filename = show_file_open_dialog();
            if (!filename.empty()) {
                load_model(filename);
            }
        },
        [this]() { /* Save */ },  // on_save
        [this]() { /* Save As */ },  // on_save_as
        [this]() {  // on_export
            if (slicing_complete_) {
                auto filename = show_file_save_dialog();
                if (!filename.empty()) {
                    export_gcode(filename);
                }
            }
        }
    );

    // View control callbacks
    ribbon_system_->set_view_callbacks(
        [this]() { /* Reset view */ },  // on_reset_view
        [this]() { /* Zoom fit */ },  // on_zoom_fit
        [this]() { /* Zoom in */ },  // on_zoom_in
        [this]() { /* Zoom out */ },  // on_zoom_out
        [this]() { /* Toggle wireframe */ },  // on_toggle_wireframe
        [this]() { /* Toggle axes */ }  // on_toggle_axes
    );

    // Settings callback
    ribbon_system_->set_settings_callback([this]() {
        show_settings_ = !show_settings_;
    });

    // Quick action callbacks
    ribbon_system_->enable_quick_action("slice", model_loaded_ && !slicing_in_progress_);
    ribbon_system_->enable_quick_action("export", slicing_complete_);

    // Update quick action click handlers
    auto& slice_action = ribbon_system_->get_quick_action("slice");
    if (slice_action) {
        slice_action->on_click = [this]() { slice_model(); };
    }

    auto& export_action = ribbon_system_->get_quick_action("export");
    if (export_action) {
        export_action->on_click = [this]() {
            auto filename = show_file_save_dialog();
            if (!filename.empty()) {
                export_gcode(filename);
            }
        };
    }
}

void GUIApplication::setup_metrics_callbacks() {
    if (!metrics_panel_) return;

    // Set up export callbacks for metrics
    metrics_panel_->set_export_callback([this]() {
        auto filename = show_file_save_dialog("metrics_report.json");
        if (!filename.empty()) {
            // Export metrics functionality
            logger_.info("📊 Exporting metrics to: " + filename);
        }
    });

    // Set up recommendation callback
    metrics_panel_->set_recommendation_callback([this](const gui::metrics::OptimizationRecommendation& rec) {
        // Apply optimization recommendations
        if (settings_panel_ && slicer_app_) {
            for (const auto& change : rec.suggested_changes) {
                // Apply settings changes
                logger_.info("🔧 Applying recommendation: " + change.setting_name);
            }
        }
    });
}

void GUIApplication::setup_settings_callbacks() {
    if (!settings_panel_) return;

    // Set up validation callback
    settings_panel_->set_validation_callback([this](const gui::settings::ValidationResult& result) {
        if (!result.is_valid) {
            ribbon_system_->add_notification("Settings validation failed",
                                          gui::ribbon::SystemNotification::Type::WARNING);
        }
    });

    // Set up field change callback
    settings_panel_->set_field_change_callback([this](const std::string& key, const gui::settings::SettingValue& value) {
        // Sync settings back to slicer app
        if (slicer_app_) {
            // Update slicer app configuration
            logger_.info("⚙️ Setting changed: " + key);
        }
    });
}

void GUIApplication::render_layer_preview() {
    ImGui::BeginChild("LayerPreview", ImVec2(300, 500), false);

    if (slicing_complete_ && layer_renderer_ && slicer_app_) {
        ImGui::Text("🎬 Layer Preview");
        ImGui::Separator();

        // Get slicing results
        const auto& results = slicer_app_->get_slicing_results();

        // Layer navigation controls
        static int current_layer = 0;
        static bool is_playing = false;
        static float play_speed = 1.0f;

        ImGui::Text("Layer %d / %zu", current_layer, results.total_layers);

        // Layer slider
        if (ImGui::SliderInt("##LayerSlider", &current_layer, 0, static_cast<int>(results.total_layers) - 1)) {
            is_playing = false;
        }

        // Playback controls
        ImGui::SameLine();
        if (ImGui::Button(is_playing ? "⏸️" : "▶️")) {
            is_playing = !is_playing;
        }

        ImGui::SameLine();
        if (ImGui::Button("⏹️")) {
            is_playing = false;
            current_layer = 0;
        }

        // Speed control
        ImGui::SliderFloat("Speed", &play_speed, 0.1f, 3.0f);

        ImGui::Separator();

        // Render layer preview
        ImVec2 preview_size = ImGui::GetContentRegionAvail();
        preview_size.y -= 50.0f; // Space for controls

        if (layer_renderer_ && device_ && context_) {
            // Set up render settings for layer preview
            ui::simulation::RenderSettings settings;
            settings.mode = ui::simulation::RenderMode::SOLID;
            settings.show_print_head = true;
            settings.show_extrusion_path = true;
            settings.animate_extrusion = true;
            settings.animation_speed = play_speed;

            // Update current layer
            layer_renderer_->SetCurrentLayer(current_layer);

            // Render the layer preview
            layer_renderer_->RenderLayerPreview(
                device_, context_, preview_size, settings
            );
        }

        // Layer information
        ImGui::Separator();
        ImGui::Text("Layer Information:");
        if (current_layer >= 0 && current_layer < static_cast<int>(results.total_layers)) {
            ImGui::Text("Height: %.2f mm", current_layer * slicer_app_->get_config().layer_height);
            ImGui::Text("Est. Time: %.1f s", results.estimated_print_time / results.total_layers);
            ImGui::Text("Filament: %.2f mm", results.total_filament_used / results.total_layers);
        }

    } else {
        ImGui::Text("🎬 Layer Preview");
        ImGui::Separator();
        ImGui::Text("No sliced model available");
        ImGui::Text("Slice a model first to enable layer preview");
    }

    ImGui::EndChild();
}

} // namespace turbo_snail