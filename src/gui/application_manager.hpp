/**
 * @file application_manager.hpp
 * @brief Core application management class for TurboSnail GUI
 *
 * Handles application lifecycle, main loop, and coordinates between modules.
 */

#pragma once

#include <windows.h>
#include <memory>
#include <string>
#include <functional>

#include "main_window.hpp"
#include "gui_renderer.hpp"
#include "model_3d_manager.hpp"
#include "settings_controller.hpp"
#include "file_operations.hpp"
#include "slicing_orchestrator.hpp"

namespace turbo_snail {
namespace gui {

/**
 * @brief Application states for lifecycle management
 */
enum class ApplicationState {
    UNINITIALIZED,
    INITIALIZING,
    RUNNING,
    SHUTTING_DOWN,
    TERMINATED
};

/**
 * @brief Main application manager class
 *
 * Coordinates all GUI components and manages application lifecycle.
 * Implements MVC pattern with clear separation of concerns.
 */
class ApplicationManager {
public:
    ApplicationManager();
    ~ApplicationManager();

    // Prevent copying
    ApplicationManager(const ApplicationManager&) = delete;
    ApplicationManager& operator=(const ApplicationManager&) = delete;

    // Application lifecycle
    bool initialize(HINSTANCE hInstance, int nCmdShow);
    int run_message_loop();
    void shutdown();

    // Accessors for components
    MainWindow& get_main_window() { return *main_window_; }
    GUIRenderer& get_gui_renderer() { return *gui_renderer_; }
    Model3DManager& get_model_manager() { return *model_manager_; }
    SettingsController& get_settings_controller() { return *settings_controller_; }
    FileOperations& get_file_operations() { return *file_operations_; }
    SlicingOrchestrator& get_slicing_orchestrator() { return *slicing_orchestrator_; }

    // Application state
    ApplicationState get_state() const { return state_; }
    bool is_running() const { return state_ == ApplicationState::RUNNING; }

    // Event handling
    void set_on_error_callback(std::function<void(const std::string&)> callback);
    void report_error(const std::string& error);

private:
    // Initialization helpers
    bool initialize_components(HINSTANCE hInstance);
    bool setup_window_class(HINSTANCE hInstance);
    bool create_application_window(HINSTANCE hInstance, int nCmdShow);
    bool setup_direct3d();
    bool setup_imgui();

    // Message loop and window procedure
    void process_messages();
    static LRESULT CALLBACK window_procedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handle_window_message(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    // Component management
    void initialize_component_dependencies();
    void setup_event_handlers();

    // Cleanup
    void cleanup_components();

    // Member variables
    ApplicationState state_;

    // Core components
    std::unique_ptr<MainWindow> main_window_;
    std::unique_ptr<GUIRenderer> gui_renderer_;
    std::unique_ptr<Model3DManager> model_manager_;
    std::unique_ptr<SettingsController> settings_controller_;
    std::unique_ptr<FileOperations> file_operations_;
    std::unique_ptr<SlicingOrchestrator> slicing_orchestrator_;

    // Windows resources
    HINSTANCE h_instance_;
    HWND hwnd_;
    WNDCLASSEX window_class_;

    // Error handling
    std::function<void(const std::string&)> error_callback_;
};

} // namespace gui
} // namespace turbo_snail