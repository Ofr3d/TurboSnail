/**
 * @file application_manager.cpp
 * @brief Implementation of ApplicationManager class
 */

#include "application_manager.hpp"
#include "../utils/logging.hpp"

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>

#include <iostream>
#include <stdexcept>

namespace turbo_snail {
namespace gui {

ApplicationManager::ApplicationManager()
    : state_(ApplicationState::UNINITIALIZED)
    , h_instance_(nullptr)
    , hwnd_(nullptr) {

    ZeroMemory(&window_class_, sizeof(WNDCLASSEX));
}

ApplicationManager::~ApplicationManager() {
    shutdown();
}

bool ApplicationManager::initialize(HINSTANCE hInstance, int nCmdShow) {
    try {
        state_ = ApplicationState::INITIALIZING;
        h_instance_ = hInstance;

        utils::Logger& logger = utils::Logger::instance();
        logger.info("🚀 TurboSnail GUI Application initializing...");

        // Initialize components in order
        if (!initialize_components(hInstance)) {
            logger.error("❌ Failed to initialize components");
            return false;
        }

        if (!setup_window_class(hInstance)) {
            logger.error("❌ Failed to setup window class");
            return false;
        }

        if (!create_application_window(hInstance, nCmdShow)) {
            logger.error("❌ Failed to create application window");
            return false;
        }

        if (!setup_direct3d()) {
            logger.error("❌ Failed to setup Direct3D");
            return false;
        }

        if (!setup_imgui()) {
            logger.error("❌ Failed to setup ImGui");
            return false;
        }

        initialize_component_dependencies();
        setup_event_handlers();

        state_ = ApplicationState::RUNNING;
        logger.info("✅ TurboSnail GUI Application initialized successfully");
        return true;

    } catch (const std::exception& e) {
        report_error("Initialization failed: " + std::string(e.what()));
        return false;
    }
}

bool ApplicationManager::initialize_components(HINSTANCE hInstance) {
    try {
        // Create all components in dependency order
        main_window_ = std::make_unique<MainWindow>();
        gui_renderer_ = std::make_unique<GUIRenderer>();
        model_manager_ = std::make_unique<Model3DManager>();
        settings_controller_ = std::make_unique<SettingsController>();
        file_operations_ = std::make_unique<FileOperations>();
        slicing_orchestrator_ = std::make_unique<SlicingOrchestrator>();

        utils::Logger::instance().info("✅ All components created successfully");
        return true;

    } catch (const std::exception& e) {
        report_error("Component initialization failed: " + std::string(e.what()));
        return false;
    }
}

bool ApplicationManager::setup_window_class(HINSTANCE hInstance) {
    window_class_.cbSize = sizeof(WNDCLASSEX);
    window_class_.style = CS_CLASSDC;
    window_class_.lpfnWndProc = window_procedure;
    window_class_.hInstance = hInstance;
    window_class_.lpszClassName = L"TurboSnail";

    if (!RegisterClassEx(&window_class_)) {
        report_error("Failed to register window class");
        return false;
    }

    return true;
}

bool ApplicationManager::create_application_window(HINSTANCE hInstance, int nCmdShow) {
    hwnd_ = CreateWindow(
        window_class_.lpszClassName,
        L"TurboSnail - Industrial 3D Slicer v1.0",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1400, 900,
        nullptr, nullptr,
        hInstance,
        this
    );

    if (!hwnd_) {
        report_error("Failed to create application window");
        return false;
    }

    // Initialize main window with our HWND
    main_window_->initialize(hwnd_);

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);

    return true;
}

bool ApplicationManager::setup_direct3d() {
    return main_window_->setup_d3d11();
}

bool ApplicationManager::setup_imgui() {
    return gui_renderer_->initialize(hwnd_, main_window_->get_d3d_device(), main_window_->get_d3d_device_context());
}

void ApplicationManager::initialize_component_dependencies() {
    // Set up component dependencies
    model_manager_->set_d3d_device(main_window_->get_d3d_device(), main_window_->get_d3d_device_context());
    file_operations_->set_model_manager(model_manager_.get());
    file_operations_->set_settings_controller(settings_controller_.get());
    slicing_orchestrator_->set_model_manager(model_manager_.get());
    slicing_orchestrator_->set_settings_controller(settings_controller_.get());
}

void ApplicationManager::setup_event_handlers() {
    // Set up event handlers between components
    gui_renderer_->set_file_operations_callback([this]() {
        file_operations_->show_open_file_dialog();
    });

    gui_renderer_->set_slice_model_callback([this]() {
        slicing_orchestrator_->slice_current_model();
    });

    gui_renderer_->set_export_gcode_callback([this]() {
        slicing_orchestrator_->export_gcode();
    });

    // Error handling chain
    auto error_handler = [this](const std::string& error) {
        report_error(error);
    };

    model_manager_->set_error_callback(error_handler);
    file_operations_->set_error_callback(error_handler);
    slicing_orchestrator_->set_error_callback(error_handler);
}

int ApplicationManager::run_message_loop() {
    if (state_ != ApplicationState::RUNNING) {
        return -1;
    }

    MSG msg;
    ZeroMemory(&msg, sizeof(msg));

    while (msg.message != WM_QUIT && state_ == ApplicationState::RUNNING) {
        if (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            // Render frame
            render_frame();
        }
    }

    return static_cast<int>(msg.wParam);
}

void ApplicationManager::render_frame() {
    try {
        // Start ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Render GUI components
        gui_renderer_->render(*model_manager_, *settings_controller_, *slicing_orchestrator_);

        // Render 3D model if available
        if (model_manager_->is_model_loaded()) {
            model_manager_->render_model(main_window_->get_viewport_size());
        }

        // End ImGui frame
        ImGui::Render();

        // Render to screen
        main_window_->begin_frame();
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        main_window_->end_frame();

    } catch (const std::exception& e) {
        report_error("Rendering error: " + std::string(e.what()));
    }
}

LRESULT CALLBACK ApplicationManager::window_procedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Retrieve ApplicationManager instance from window user data
    ApplicationManager* app = nullptr;
    if (msg == WM_CREATE) {
        CREATESTRUCT* create = reinterpret_cast<CREATESTRUCT*>(lParam);
        app = reinterpret_cast<ApplicationManager*>(create->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    } else {
        app = reinterpret_cast<ApplicationManager*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (app) {
        return app->handle_window_message(hwnd, msg, wParam, lParam);
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT ApplicationManager::handle_window_message(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Forward to ImGui first
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
        return true;
    }

    switch (msg) {
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED) {
                main_window_->handle_resize(LOWORD(lParam), HIWORD(lParam));
            }
            return 0;

        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU) {
                return 0; // Disable ALT application menu
            }
            break;

        case WM_DESTROY:
            state_ = ApplicationState::SHUTTING_DOWN;
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void ApplicationManager::shutdown() {
    if (state_ == ApplicationState::TERMINATED) {
        return;
    }

    state_ = ApplicationState::SHUTTING_DOWN;

    utils::Logger& logger = utils::Logger::instance();
    logger.info("🛑 Shutting down TurboSnail GUI Application...");

    cleanup_components();

    if (hwnd_) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }

    if (window_class_.lpszClassName) {
        UnregisterClass(window_class_.lpszClassName, h_instance_);
    }

    state_ = ApplicationState::TERMINATED;
    logger.info("✅ TurboSnail GUI Application shutdown complete");
}

void ApplicationManager::cleanup_components() {
    // Cleanup in reverse order of initialization
    if (gui_renderer_) {
        gui_renderer_->shutdown();
        gui_renderer_.reset();
    }

    if (model_manager_) {
        model_manager_.reset();
    }

    if (settings_controller_) {
        settings_controller_.reset();
    }

    if (file_operations_) {
        file_operations_.reset();
    }

    if (slicing_orchestrator_) {
        slicing_orchestrator_.reset();
    }

    if (main_window_) {
        main_window_.reset();
    }
}

void ApplicationManager::set_on_error_callback(std::function<void(const std::string&)> callback) {
    error_callback_ = callback;
}

void ApplicationManager::report_error(const std::string& error) {
    utils::Logger::instance().error("❌ " + error);

    if (error_callback_) {
        error_callback_(error);
    }

    // Also show message box for critical errors
    if (hwnd_) {
        MessageBoxA(hwnd_, error.c_str(), "TurboSnail Error", MB_ICONERROR | MB_OK);
    }
}

} // namespace gui
} // namespace turbo_snail