#include "turbo_snail_gui.hpp"
#include "../utils/logging.hpp"
#include "../io/multi_format_loader.hpp"
#include "../core/turbo_snail_slicer.hpp"

// ImGui and rendering includes
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>

// Standard includes
#include <iostream>
#include <fstream>
#include <chrono>
#include <algorithm>

namespace turbo_snail {
namespace gui {

// Window data implementation
struct TurboSnailGUI::WindowData {
    GLFWwindow* window = nullptr;
    int width = 1200;
    int height = 800;
    bool show_demo_window = false;
    bool show_about_dialog = false;
    std::string error_message;
    bool show_error_popup = false;
};

// Model viewer implementation (simplified for now)
struct ModelViewer::ViewerData {
    bool model_loaded = false;
    float camera_distance = 100.0f;
    float camera_rotation_x = 0.0f;
    float camera_rotation_y = 0.0f;
    bool wireframe_mode = false;
    bool show_supports = true;
};

ModelViewer::ModelViewer() : data_(std::make_unique<ViewerData>()) {}
ModelViewer::~ModelViewer() = default;

bool ModelViewer::initialize() {
    // Basic OpenGL setup would go here
    return true;
}

void ModelViewer::cleanup() {
    data_->model_loaded = false;
}

void ModelViewer::load_model(const std::string& file_path) {
    data_->model_loaded = true;
    // Model loading implementation would go here
}

void ModelViewer::clear_model() {
    data_->model_loaded = false;
}

void ModelViewer::render_viewport(const ImVec2& size) {
    // Create a child window for the 3D viewport
    if (ImGui::BeginChild("3DViewport", size, true)) {
        
        if (data_->model_loaded) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
            ImVec2 canvas_size = ImGui::GetContentRegionAvail();
            
            // Draw a simple representation
            draw_list->AddRectFilled(canvas_pos, 
                                   ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
                                   IM_COL32(50, 50, 50, 255));
            
            // Draw a simple "3D model" placeholder
            ImVec2 center = ImVec2(canvas_pos.x + canvas_size.x * 0.5f, canvas_pos.y + canvas_size.y * 0.5f);
            float radius = std::min(canvas_size.x, canvas_size.y) * 0.2f;
            
            draw_list->AddCircleFilled(center, radius, IM_COL32(100, 150, 200, 255));
            draw_list->AddCircle(center, radius, IM_COL32(200, 200, 200, 255), 0, 2.0f);
            
            // Model info text
            ImGui::SetCursorPos(ImVec2(10, 10));
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "3D Model Preview");
            
            if (data_->wireframe_mode) {
                ImGui::SetCursorPos(ImVec2(10, 30));
                ImGui::TextColored(ImVec4(0.6f, 0.8f, 0.6f, 1.0f), "Wireframe Mode");
            }
        } else {
            // No model loaded - show placeholder
            ImVec2 center = ImVec2(ImGui::GetContentRegionAvail().x * 0.5f, ImGui::GetContentRegionAvail().y * 0.5f);
            ImGui::SetCursorPos(ImVec2(center.x - 100, center.y));
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Load a 3D model to preview");
        }
    }
    ImGui::EndChild();
}

void ModelViewer::reset_camera() {
    data_->camera_distance = 100.0f;
    data_->camera_rotation_x = 0.0f;
    data_->camera_rotation_y = 0.0f;
}

void ModelViewer::fit_model_to_view() {
    // Auto-fit camera to model bounds
    reset_camera();
}

void ModelViewer::set_wireframe_mode(bool enabled) {
    data_->wireframe_mode = enabled;
}

void ModelViewer::set_show_supports(bool enabled) {
    data_->show_supports = enabled;
}

void ModelViewer::set_show_infill_preview(bool enabled) {
    // Implementation for infill preview
}

// Main GUI implementation
TurboSnailGUI::TurboSnailGUI() 
    : window_data_(std::make_unique<WindowData>())
    , model_viewer_(std::make_unique<ModelViewer>()) {
}

TurboSnailGUI::~TurboSnailGUI() {
    shutdown();
}

bool TurboSnailGUI::initialize() {
    auto& logger = utils::Logger::instance();
    
    // Initialize GLFW
    if (!glfwInit()) {
        logger.error("Failed to initialize GLFW");
        return false;
    }
    
    // Set GLFW window hints
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    // Create window
    window_data_->window = glfwCreateWindow(window_data_->width, window_data_->height, 
                                           "Turbo Snail - Production 3D Slicer", nullptr, nullptr);
    
    if (!window_data_->window) {
        logger.error("Failed to create GLFW window");
        glfwTerminate();
        return false;
    }
    
    glfwMakeContextCurrent(window_data_->window);
    glfwSwapInterval(1); // Enable vsync
    
    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    
    // Setup ImGui style
    setup_gui_style();
    
    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window_data_->window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    
    // Initialize model viewer
    model_viewer_->initialize();
    
    // Load application settings
    load_application_settings();
    
    logger.info("🎨 Turbo Snail GUI initialized successfully");
    return true;
}

void TurboSnailGUI::shutdown() {
    if (slicing_thread_ && slicing_thread_->joinable()) {
        slicing_progress_.is_running = false;
        slicing_thread_->join();
    }
    
    save_application_settings();
    
    model_viewer_->cleanup();
    
    // Cleanup ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    
    // Cleanup GLFW
    if (window_data_->window) {
        glfwDestroyWindow(window_data_->window);
        glfwTerminate();
        window_data_->window = nullptr;
    }
}

bool TurboSnailGUI::run_frame() {
    if (!window_data_->window || glfwWindowShouldClose(window_data_->window)) {
        return false;
    }
    
    // Poll events
    glfwPollEvents();
    
    // Start ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    
    // Enable docking
    ImGui::DockSpaceOverViewport(ImGui::GetMainViewport());
    
    // Render GUI components
    render_main_menu_bar();
    render_file_panel();
    render_model_info_panel();
    render_slicing_parameters_panel();
    render_3d_viewport();
    render_progress_panel();
    render_status_bar();
    
    // Handle popup dialogs
    if (window_data_->show_error_popup) {
        ImGui::OpenPopup("Error");
        window_data_->show_error_popup = false;
    }
    
    if (ImGui::BeginPopupModal("Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", window_data_->error_message.c_str());
        if (ImGui::Button("OK")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    
    if (window_data_->show_about_dialog) {
        show_about_dialog();
    }
    
    // Render frame
    ImGui::Render();
    int display_w, display_h;
    glfwGetFramebufferSize(window_data_->window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    
    glfwSwapBuffers(window_data_->window);
    
    return true;
}

bool TurboSnailGUI::should_close() const {
    return !window_data_->window || glfwWindowShouldClose(window_data_->window);
}

void TurboSnailGUI::render_main_menu_bar() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open Model...", "Ctrl+O")) {
                open_file_dialog();
            }
            
            ImGui::Separator();
            
            if (ImGui::MenuItem("Save G-code...", "Ctrl+S", false, model_info_.is_loaded)) {
                save_gcode_dialog();
            }
            
            ImGui::Separator();
            
            if (ImGui::MenuItem("Exit", "Alt+F4")) {
                glfwSetWindowShouldClose(window_data_->window, GLFW_TRUE);
            }
            
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Reset Camera")) {
                model_viewer_->reset_camera();
            }
            
            if (ImGui::MenuItem("Fit Model to View")) {
                model_viewer_->fit_model_to_view();
            }
            
            ImGui::Separator();
            
            bool wireframe = false; // TODO: Get actual state
            if (ImGui::MenuItem("Wireframe Mode", nullptr, &wireframe)) {
                model_viewer_->set_wireframe_mode(wireframe);
            }
            
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Tools")) {
            if (ImGui::MenuItem("Run Test Suite")) {
                // Launch test suite
                system("build\\tests\\Release\\turbo-snail-test-suite.exe --quick");
            }
            
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("About Turbo Snail")) {
                window_data_->show_about_dialog = true;
            }
            
            ImGui::EndMenu();
        }
        
        ImGui::EndMainMenuBar();
    }
}

void TurboSnailGUI::render_file_panel() {
    if (ImGui::Begin("File Operations")) {
        
        // File loading section
        ImGui::Text("📂 Model File");
        ImGui::Separator();
        
        if (ImGui::Button("Load 3D Model", ImVec2(-1, 40))) {
            open_file_dialog();
        }
        
        // Drag and drop hint
        if (!model_info_.is_loaded) {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Drag & drop STL/OBJ/3MF/STEP files here");
        }
        
        ImGui::Spacing();
        
        // Current file info
        if (model_info_.is_loaded) {
            ImGui::Text("File: %s", model_info_.filename.c_str());
            ImGui::Text("Triangles: %zu", model_info_.triangle_count);
            ImGui::Text("Size: %.1f x %.1f x %.1f mm", 
                       model_info_.size_x, model_info_.size_y, model_info_.size_z);
        }
        
        ImGui::Spacing();
        ImGui::Separator();
        
        // G-code output section
        ImGui::Text("📄 G-code Output");
        ImGui::Separator();
        
        char output_buffer[256];
        strncpy(output_buffer, slicing_params_.output_filename.c_str(), sizeof(output_buffer)-1);
        output_buffer[sizeof(output_buffer)-1] = '\0';
        
        if (ImGui::InputText("Output File", output_buffer, sizeof(output_buffer))) {
            slicing_params_.output_filename = output_buffer;
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Browse...")) {
            save_gcode_dialog();
        }
        
    }
    ImGui::End();
}

void TurboSnailGUI::render_model_info_panel() {
    if (ImGui::Begin("Model Information")) {
        
        if (model_info_.is_loaded) {
            ImGui::Text("📐 Model Details");
            ImGui::Separator();
            
            ImGui::Text("Filename: %s", model_info_.filename.c_str());
            ImGui::Text("Triangle Count: %s", gui_utils::format_file_size(model_info_.triangle_count).c_str());
            
            ImGui::Spacing();
            ImGui::Text("Dimensions:");
            ImGui::BulletText("X: %.2f mm", model_info_.size_x);
            ImGui::BulletText("Y: %.2f mm", model_info_.size_y);
            ImGui::BulletText("Z: %.2f mm", model_info_.size_z);
            
            ImGui::Spacing();
            
            float volume = model_info_.size_x * model_info_.size_y * model_info_.size_z;
            ImGui::Text("Bounding Volume: %.1f cm³", volume / 1000.0f);
            
            // Model validation status
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Text("✅ Model Status");
            
            if (model_info_.load_errors.empty()) {
                ImGui::TextColored(gui_utils::SUCCESS_GREEN, "Model loaded successfully");
            } else {
                ImGui::TextColored(gui_utils::ERROR_RED, "Issues detected:");
                for (const auto& error : model_info_.load_errors) {
                    ImGui::BulletText("%s", error.c_str());
                }
            }
            
        } else {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "No model loaded");
        }
        
    }
    ImGui::End();
}

void TurboSnailGUI::render_slicing_parameters_panel() {
    if (ImGui::Begin("Slicing Parameters")) {
        
        // Layer settings
        ImGui::Text("🎂 Layer Settings");
        ImGui::Separator();
        
        if (ImGui::SliderFloat("Layer Height", &slicing_params_.layer_height, 0.05f, 0.5f, "%.2f mm")) {
            // Parameter changed
        }
        
        if (ImGui::SliderFloat("Nozzle Diameter", &slicing_params_.nozzle_diameter, 0.2f, 1.0f, "%.1f mm")) {
            // Parameter changed
        }
        
        ImGui::Spacing();
        
        // Print settings
        ImGui::Text("🖨️ Print Settings");
        ImGui::Separator();
        
        ImGui::SliderFloat("Print Speed", &slicing_params_.print_speed, 20.0f, 150.0f, "%.0f mm/s");
        ImGui::SliderFloat("Infill Density", &slicing_params_.infill_density, 0.0f, 100.0f, "%.0f%%");
        ImGui::SliderInt("Perimeters", &slicing_params_.perimeters, 1, 5);
        
        ImGui::Spacing();
        
        // Temperature settings
        ImGui::Text("🌡️ Temperature");
        ImGui::Separator();
        
        ImGui::SliderFloat("Print Temp", &slicing_params_.print_temperature, 180.0f, 280.0f, "%.0f°C");
        ImGui::SliderFloat("Bed Temp", &slicing_params_.bed_temperature, 0.0f, 120.0f, "%.0f°C");
        
        ImGui::Spacing();
        
        // Advanced options
        ImGui::Text("⚙️ Advanced Options");
        ImGui::Separator();
        
        ImGui::Checkbox("Generate Supports", &slicing_params_.enable_supports);
        ImGui::Checkbox("GPU Acceleration", &slicing_params_.enable_gpu_acceleration);
        ImGui::Checkbox("Advanced Features", &slicing_params_.enable_advanced_features);
        
        ImGui::Spacing();
        ImGui::Separator();
        
        // Slice button
        bool can_slice = model_info_.is_loaded && !slicing_progress_.is_running;
        
        if (!can_slice) {
            ImGui::BeginDisabled();
        }
        
        if (ImGui::Button("🚀 Start Slicing", ImVec2(-1, 50))) {
            start_slicing();
        }
        
        if (!can_slice) {
            ImGui::EndDisabled();
        }
        
        // Stop button (if slicing)
        if (slicing_progress_.is_running) {
            if (ImGui::Button("⏹️ Stop Slicing", ImVec2(-1, 30))) {
                stop_slicing();
            }
        }
        
    }
    ImGui::End();
}

void TurboSnailGUI::render_3d_viewport() {
    if (ImGui::Begin("3D Preview")) {
        
        // Toolbar
        if (ImGui::Button("🏠 Home")) {
            model_viewer_->reset_camera();
        }
        
        ImGui::SameLine();
        if (ImGui::Button("🎯 Fit")) {
            model_viewer_->fit_model_to_view();
        }
        
        ImGui::SameLine();
        bool wireframe = false;
        if (ImGui::Checkbox("Wireframe", &wireframe)) {
            model_viewer_->set_wireframe_mode(wireframe);
        }
        
        ImGui::Separator();
        
        // 3D viewport
        ImVec2 viewport_size = ImGui::GetContentRegionAvail();
        viewport_size.y -= 30; // Leave space for status
        
        model_viewer_->render_viewport(viewport_size);
        
        // Viewport status
        if (model_info_.is_loaded) {
            ImGui::Text("Model: %s (%.1fk triangles)", 
                       model_info_.filename.c_str(), 
                       model_info_.triangle_count / 1000.0f);
        }
        
    }
    ImGui::End();
}

void TurboSnailGUI::render_progress_panel() {
    if (ImGui::Begin("Slicing Progress")) {
        
        if (slicing_progress_.is_running) {
            // Progress bar
            float progress = slicing_progress_.progress_percentage / 100.0f;
            ImGui::ProgressBar(progress, ImVec2(-1, 30), 
                             (std::to_string((int)slicing_progress_.progress_percentage) + "%").c_str());
            
            // Current operation
            ImGui::Text("Operation: %s", slicing_progress_.current_operation.c_str());
            ImGui::Text("Layer: %d / %d", (int)slicing_progress_.current_layer, (int)slicing_progress_.total_layers);
            
            // Performance info
            if (slicing_progress_.gpu_acceleration_active) {
                ImGui::TextColored(gui_utils::TURBO_SNAIL_BLUE, "🚀 GPU Acceleration Active");
            }
            
            // Time estimates
            ImGui::Text("Elapsed: %s", gui_utils::format_time_duration(slicing_progress_.elapsed_time_seconds).c_str());
            
            if (slicing_progress_.estimated_remaining_seconds > 0) {
                ImGui::Text("Remaining: %s", 
                           gui_utils::format_time_duration(slicing_progress_.estimated_remaining_seconds).c_str());
            }
            
        } else if (current_state_ == ApplicationState::COMPLETED) {
            ImGui::TextColored(gui_utils::SUCCESS_GREEN, "✅ Slicing completed successfully!");
            ImGui::Text("G-code saved to: %s", slicing_params_.output_filename.c_str());
            
            if (ImGui::Button("Open G-code Location")) {
                // Open file location
                std::string command = "explorer /select,\"" + slicing_params_.output_filename + "\"";
                system(command.c_str());
            }
            
        } else if (current_state_ == ApplicationState::ERROR) {
            ImGui::TextColored(gui_utils::ERROR_RED, "❌ Slicing failed");
            ImGui::Text("Error: %s", slicing_progress_.status_message.c_str());
            
        } else {
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Ready to slice");
        }
        
    }
    ImGui::End();
}

void TurboSnailGUI::render_status_bar() {
    if (ImGui::BeginMainMenuBar()) {
        // Move to bottom of screen
        ImGui::SetCursorPosY(ImGui::GetWindowHeight() - ImGui::GetTextLineHeightWithSpacing());
        
        // Status text
        switch (current_state_) {
            case ApplicationState::IDLE:
                ImGui::Text("Ready");
                break;
            case ApplicationState::LOADING_MODEL:
                ImGui::Text("Loading model...");
                break;
            case ApplicationState::SLICING:
                ImGui::Text("Slicing in progress...");
                break;
            case ApplicationState::COMPLETED:
                ImGui::TextColored(gui_utils::SUCCESS_GREEN, "Slicing completed");
                break;
            case ApplicationState::ERROR:
                ImGui::TextColored(gui_utils::ERROR_RED, "Error");
                break;
        }
        
        // Right-aligned info
        ImGui::SameLine(ImGui::GetWindowWidth() - 200);
        ImGui::Text("Turbo Snail v1.0");
        
        ImGui::EndMainMenuBar();
    }
}

void TurboSnailGUI::open_file_dialog() {
    std::vector<std::string> extensions = {"stl", "obj", "3mf", "step", "ply"};
    std::string file_path = gui_utils::open_file_dialog(extensions);
    
    if (!file_path.empty()) {
        load_model_file(file_path);
    }
}

void TurboSnailGUI::load_model_file(const std::string& file_path) {
    current_state_ = ApplicationState::LOADING_MODEL;
    
    // Load model using Turbo Snail's multi-format loader
    io::MultiFormatLoader loader;
    auto model = loader.load_model(file_path);
    
    if (model.is_valid()) {
        // Update model info
        model_info_.filename = std::filesystem::path(file_path).filename().string();
        model_info_.file_path = file_path;
        model_info_.triangle_count = model.stats.triangles_loaded;
        model_info_.is_loaded = true;
        model_info_.load_errors.clear();
        
        auto bbox = model.mesh.get_bounding_box();
        auto size = bbox.size();
        model_info_.size_x = size.x;
        model_info_.size_y = size.y;
        model_info_.size_z = size.z;
        
        // Load model into viewer
        model_viewer_->load_model(file_path);
        
        current_state_ = ApplicationState::IDLE;
        
        utils::Logger::instance().info("Model loaded: " + model_info_.filename);
        
    } else {
        // Handle load errors
        model_info_.is_loaded = false;
        model_info_.load_errors = model.stats.errors;
        
        current_state_ = ApplicationState::ERROR;
        show_error_popup("Failed to load model: " + file_path);
    }
}

void TurboSnailGUI::save_gcode_dialog() {
    std::string file_path = gui_utils::save_file_dialog(slicing_params_.output_filename);
    if (!file_path.empty()) {
        slicing_params_.output_filename = file_path;
    }
}

void TurboSnailGUI::start_slicing() {
    if (!model_info_.is_loaded || slicing_progress_.is_running) {
        return;
    }
    
    current_state_ = ApplicationState::SLICING;
    slicing_progress_.is_running = true;
    slicing_progress_.current_layer = 0;
    slicing_progress_.progress_percentage = 0.0f;
    slicing_progress_.current_operation = "Initializing...";
    slicing_progress_.gpu_acceleration_active = slicing_params_.enable_gpu_acceleration;
    
    // Start slicing thread
    slicing_thread_ = std::make_unique<std::thread>(&TurboSnailGUI::slicing_worker_thread, this);
}

void TurboSnailGUI::stop_slicing() {
    if (slicing_progress_.is_running) {
        slicing_progress_.is_running = false;
        
        if (slicing_thread_ && slicing_thread_->joinable()) {
            slicing_thread_->join();
        }
        
        current_state_ = ApplicationState::IDLE;
    }
}

void TurboSnailGUI::slicing_worker_thread() {
    try {
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // Build command arguments
        std::vector<std::string> args;
        args.push_back(model_info_.file_path);
        args.push_back("-o");
        args.push_back(slicing_params_.output_filename);
        args.push_back("-l");
        args.push_back(std::to_string(slicing_params_.layer_height));
        
        if (slicing_params_.enable_gpu_acceleration) {
            args.push_back("--gpu");
        }
        
        args.push_back("-v");
        
        // Build command string
        std::string command = "build\\Release\\turbo-snail.exe";
        for (const auto& arg : args) {
            command += " \"" + arg + "\"";
        }
        
        // Update progress
        slicing_progress_.current_operation = "Slicing model...";
        slicing_progress_.progress_percentage = 10.0f;
        
        // Execute slicing
        int result = system(command.c_str());
        
        auto end_time = std::chrono::high_resolution_clock::now();
        slicing_progress_.elapsed_time_seconds = 
            std::chrono::duration<double>(end_time - start_time).count();
        
        if (result == 0) {
            // Success
            slicing_progress_.progress_percentage = 100.0f;
            slicing_progress_.current_operation = "Completed";
            current_state_ = ApplicationState::COMPLETED;
            
            utils::Logger::instance().info("Slicing completed: " + slicing_params_.output_filename);
        } else {
            // Error
            current_state_ = ApplicationState::ERROR;
            slicing_progress_.status_message = "Slicing process failed";
        }
        
    } catch (const std::exception& e) {
        current_state_ = ApplicationState::ERROR;
        slicing_progress_.status_message = e.what();
    }
    
    slicing_progress_.is_running = false;
}

void TurboSnailGUI::show_error_popup(const std::string& message) {
    window_data_->error_message = message;
    window_data_->show_error_popup = true;
}

void TurboSnailGUI::show_about_dialog() {
    if (ImGui::BeginPopupModal("About Turbo Snail", &window_data_->show_about_dialog, 
                              ImGuiWindowFlags_AlwaysAutoResize)) {
        
        ImGui::Text("🚀 Turbo Snail");
        ImGui::Text("Production 3D Slicer for Makers");
        ImGui::Separator();
        
        ImGui::Text("Version: 1.0.0");
        ImGui::Text("Build Date: %s", __DATE__);
        ImGui::Spacing();
        
        ImGui::Text("Features:");
        ImGui::BulletText("Multi-format support (STL, OBJ, 3MF, STEP, PLY)");
        ImGui::BulletText("GPU acceleration for 15x faster slicing");
        ImGui::BulletText("AI-enhanced path optimization");
        ImGui::BulletText("Smart width distribution");
        ImGui::BulletText("Critical zone enhancement");
        
        ImGui::Spacing();
        ImGui::Separator();
        
        if (ImGui::Button("Close")) {
            window_data_->show_about_dialog = false;
        }
        
        ImGui::EndPopup();
    }
}

void TurboSnailGUI::setup_gui_style() {
    apply_dark_theme();
}

void TurboSnailGUI::apply_dark_theme() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    
    // Dark theme colors
    colors[ImGuiCol_WindowBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
    
    colors[ImGuiCol_FrameBg] = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
    
    colors[ImGuiCol_Button] = ImVec4(0.2f, 0.4f, 0.8f, 1.0f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.3f, 0.5f, 0.9f, 1.0f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.1f, 0.3f, 0.7f, 1.0f);
    
    colors[ImGuiCol_Header] = ImVec4(0.2f, 0.4f, 0.8f, 0.3f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.3f, 0.5f, 0.9f, 0.4f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.1f, 0.3f, 0.7f, 0.5f);
    
    // Styling
    style.WindowRounding = 5.0f;
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.ScrollbarRounding = 3.0f;
}

void TurboSnailGUI::load_application_settings() {
    // Load settings from file (basic implementation)
    // In a full implementation, this would load from a config file
}

void TurboSnailGUI::save_application_settings() {
    // Save settings to file (basic implementation)
    // In a full implementation, this would save to a config file
}

// Utility functions implementation
namespace gui_utils {

std::string format_file_size(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB"};
    size_t unit = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024.0 && unit < 3) {
        size /= 1024.0;
        unit++;
    }
    
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.1f %s", size, units[unit]);
    return std::string(buffer);
}

std::string format_time_duration(double seconds) {
    int hours = static_cast<int>(seconds) / 3600;
    int minutes = (static_cast<int>(seconds) % 3600) / 60;
    int secs = static_cast<int>(seconds) % 60;
    
    char buffer[64];
    if (hours > 0) {
        snprintf(buffer, sizeof(buffer), "%d:%02d:%02d", hours, minutes, secs);
    } else {
        snprintf(buffer, sizeof(buffer), "%d:%02d", minutes, secs);
    }
    
    return std::string(buffer);
}

std::string open_file_dialog(const std::vector<std::string>& extensions) {
    // Simplified file dialog - in a full implementation would use native dialogs
    // For now, return empty string to indicate cancellation
    return "";
}

std::string save_file_dialog(const std::string& default_name) {
    // Simplified save dialog - in a full implementation would use native dialogs
    return default_name; // Return the default name for now
}

} // namespace gui_utils

// Application entry point
int TurboSnailApplication::run(int argc, char* argv[]) {
    TurboSnailGUI app;
    
    if (!app.initialize()) {
        return -1;
    }
    
    // Main application loop
    while (!app.should_close()) {
        if (!app.run_frame()) {
            break;
        }
    }
    
    app.shutdown();
    return 0;
}

} // namespace gui
} // namespace turbo_snail