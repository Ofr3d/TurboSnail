#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>

// Forward declarations for ImGui
struct ImVec2;
struct ImVec4;

namespace turbo_snail {
namespace gui {

// GUI Application state
enum class ApplicationState {
    IDLE,
    LOADING_MODEL,
    SLICING,
    GENERATING_GCODE,
    COMPLETED,
    ERROR
};

// Model information for display
struct ModelInfo {
    std::string filename;
    std::string file_path;
    size_t triangle_count = 0;
    float size_x = 0.0f;
    float size_y = 0.0f; 
    float size_z = 0.0f;
    bool is_loaded = false;
    std::vector<std::string> load_errors;
};

// Slicing parameters for GUI
struct SlicingParams {
    float layer_height = 0.2f;
    float nozzle_diameter = 0.4f;
    float print_speed = 60.0f;
    float infill_density = 20.0f;
    int perimeters = 2;
    
    bool enable_supports = false;
    bool enable_gpu_acceleration = false;
    bool enable_advanced_features = true;
    
    float print_temperature = 210.0f;
    float bed_temperature = 60.0f;
    
    std::string output_filename = "output.gcode";
};

// Slicing progress information
struct SlicingProgress {
    std::atomic<bool> is_running{false};
    std::atomic<int> current_layer{0};
    std::atomic<int> total_layers{0};
    std::atomic<float> progress_percentage{0.0f};
    std::string current_operation;
    std::string status_message;
    
    // Performance metrics
    double elapsed_time_seconds = 0.0;
    double estimated_remaining_seconds = 0.0;
    bool gpu_acceleration_active = false;
};

// 3D Viewport for model preview
class ModelViewer {
public:
    ModelViewer();
    ~ModelViewer();
    
    bool initialize();
    void cleanup();
    
    void load_model(const std::string& file_path);
    void clear_model();
    
    void render_viewport(const ImVec2& size);
    void update_camera();
    
    // Camera controls
    void reset_camera();
    void fit_model_to_view();
    
    // Model display options
    void set_wireframe_mode(bool enabled);
    void set_show_supports(bool enabled);
    void set_show_infill_preview(bool enabled);
    
private:
    struct ViewerData;
    std::unique_ptr<ViewerData> data_;
    
    void render_model();
    void render_build_plate();
    void handle_mouse_input();
};

// Main GUI Application class
class TurboSnailGUI {
public:
    TurboSnailGUI();
    ~TurboSnailGUI();
    
    // Application lifecycle
    bool initialize();
    void shutdown();
    
    // Main application loop
    bool run_frame();
    bool should_close() const;
    
    // Event handling
    void handle_file_drop(const std::vector<std::string>& files);
    void handle_window_resize(int width, int height);
    
private:
    // GUI state
    ApplicationState current_state_ = ApplicationState::IDLE;
    ModelInfo model_info_;
    SlicingParams slicing_params_;
    SlicingProgress slicing_progress_;
    
    // GUI components
    std::unique_ptr<ModelViewer> model_viewer_;
    
    // Threading for slicing operations
    std::unique_ptr<std::thread> slicing_thread_;
    std::mutex state_mutex_;
    
    // Window and rendering state
    struct WindowData;
    std::unique_ptr<WindowData> window_data_;
    
    // GUI rendering methods
    void render_main_menu_bar();
    void render_file_panel();
    void render_model_info_panel();
    void render_slicing_parameters_panel();
    void render_3d_viewport();
    void render_progress_panel();
    void render_gcode_preview_panel();
    void render_status_bar();
    
    // File operations
    void open_file_dialog();
    void load_model_file(const std::string& file_path);
    void save_gcode_dialog();
    
    // Slicing operations
    void start_slicing();
    void stop_slicing();
    void slicing_worker_thread();
    
    // UI helpers
    void show_error_popup(const std::string& message);
    void show_about_dialog();
    
    // Settings
    void load_application_settings();
    void save_application_settings();
    
    // Styling
    void setup_gui_style();
    void apply_dark_theme();
};

// Utility functions for GUI
namespace gui_utils {
    // Color scheme
    constexpr ImVec4 TURBO_SNAIL_BLUE = {0.2f, 0.4f, 0.8f, 1.0f};
    constexpr ImVec4 SUCCESS_GREEN = {0.2f, 0.8f, 0.2f, 1.0f}; 
    constexpr ImVec4 WARNING_ORANGE = {1.0f, 0.6f, 0.0f, 1.0f};
    constexpr ImVec4 ERROR_RED = {0.8f, 0.2f, 0.2f, 1.0f};
    
    // Helper functions
    std::string format_file_size(size_t bytes);
    std::string format_time_duration(double seconds);
    std::string format_print_stats(const SlicingProgress& progress);
    
    // File dialog helpers  
    std::string open_file_dialog(const std::vector<std::string>& extensions);
    std::string save_file_dialog(const std::string& default_name);
    
    // Threading helpers
    void run_on_main_thread(std::function<void()> callback);
}

// Application entry point
class TurboSnailApplication {
public:
    static int run(int argc, char* argv[]);
    
private:
    static bool initialize_graphics();
    static void cleanup_graphics();
    static void setup_imgui_style();
};

} // namespace gui
} // namespace turbo_snail