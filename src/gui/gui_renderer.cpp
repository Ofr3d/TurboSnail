/**
 * @file gui_renderer.cpp
 * @brief Implementation of GUIRenderer class
 */

#include "gui_renderer.hpp"
#include "model_3d_manager.hpp"
#include "settings_controller.hpp"
#include "slicing_orchestrator.hpp"
#include "../utils/logging.hpp"

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>

#include <iomanip>
#include <sstream>

namespace turbo_snail {
namespace gui {

GUIRenderer::GUIRenderer()
    : imgui_context_(nullptr)
    , d3d_device_(nullptr)
    , d3d_device_context_(nullptr)
    , show_turbo_snail_controls_(true)
    , show_mesh_analysis_(true)
    , dockspace_initialized_(false) {

    // Initialize panel sizes
    controls_panel_size_ = ImVec2(300, 400);
    settings_panel_size_ = ImVec2(350, 500);
    viewport_size_ = ImVec2(800, 600);
    metrics_panel_size_ = ImVec2(300, 300);
}

GUIRenderer::~GUIRenderer() {
    shutdown();
}

bool GUIRenderer::initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* device_context) {
    try {
        d3d_device_ = device;
        d3d_device_context_ = device_context;

        utils::Logger::instance().info("🎨 Initializing ImGui...");

        // Create ImGui context
        IMGUI_CHECKVERSION();
        imgui_context_ = ImGui::CreateContext();
        ImGui::SetCurrentContext(imgui_context_);

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        // Setup style
        ImGui::StyleColorsDark();

        // Setup backends
        if (!ImGui_ImplWin32_Init(hwnd)) {
            utils::Logger::instance().error("❌ Failed to initialize ImGui Win32 backend");
            return false;
        }

        if (!ImGui_ImplDX11_Init(device, device_context)) {
            utils::Logger::instance().error("❌ Failed to initialize ImGui DX11 backend");
            return false;
        }

        utils::Logger::instance().info("✅ ImGui initialized successfully");
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("❌ ImGui initialization failed: {}", e.what());
        return false;
    }
}

void GUIRenderer::shutdown() {
    if (imgui_context_) {
        utils::Logger::instance().info("🧹 Shutting down ImGui...");

        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext(imgui_context_);
        imgui_context_ = nullptr;

        utils::Logger::instance().info("✅ ImGui shutdown complete");
    }
}

void GUIRenderer::render(Model3DManager& model_manager, SettingsController& settings, SlicingOrchestrator& orchestrator) {
    if (!imgui_context_) {
        return;
    }

    ImGui::SetCurrentContext(imgui_context_);

    // Create dock space
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());

    // Render main components
    render_main_menu_bar();
    render_toolbar();

    if (show_turbo_snail_controls_) {
        render_controls_panel(model_manager, settings);
    }

    render_settings_panel(settings);
    render_viewport(model_manager);

    if (model_manager.is_model_loaded()) {
        render_metrics_panel(model_manager, orchestrator);

        if (show_mesh_analysis_) {
            render_mesh_analysis_panel(model_manager);
        }
    }

    render_status_bar(model_manager, settings);
}

void GUIRenderer::render_main_menu_bar() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open Model...", "Ctrl+O")) {
                if (file_operations_callback_) {
                    file_operations_callback_();
                }
            }
            if (ImGui::MenuItem("Save Project", "Ctrl+S")) {}
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Alt+F4")) {
                PostQuitMessage(0);
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Show TurboSnail Controls", nullptr, &show_turbo_snail_controls_);
            ImGui::MenuItem("Show Mesh Analysis", nullptr, &show_mesh_analysis_);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("About")) {}
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void GUIRenderer::render_toolbar() {
    ImGui::Begin("Toolbar");

    // File operations
    if (ImGui::Button("📁 Open")) {
        if (file_operations_callback_) {
            file_operations_callback_();
        }
    }
    ImGui::SameLine();

    ImGui::BeginDisabled(!model_manager.is_model_loaded());
    if (ImGui::Button("💾 Save")) {}
    ImGui::SameLine();
    if (ImGui::Button("🖨️  Slice")) {
        if (slice_model_callback_) {
            slice_model_callback_();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("📤 Export G-Code")) {
        if (export_gcode_callback_) {
            export_gcode_callback_();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("🚀 Export Advanced G-Code")) {
        if (export_gcode_callback_) {
            export_gcode_callback_();
        }
    }
    ImGui::EndDisabled();

    ImGui::Separator();
    ImGui::SameLine();

    // View controls
    if (ImGui::Button("🏠 Home")) {
        settings.reset_transform();
    }
    ImGui::SameLine();
    if (ImGui::Button("🔄 Auto-orient")) {}

    ImGui::SameLine();
    ImGui::Spacing();
    ImGui::SameLine();

    // Print status
    if (model_manager.is_model_loaded()) {
        ImGui::TextColored(ImVec4(0.3f, 0.8f, 0.3f, 1.0f), "● Ready");
    } else {
        ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.3f, 1.0f), "● No Model");
    }

    ImGui::End();
}

void GUIRenderer::render_controls_panel(const Model3DManager& model_manager, const SettingsController& settings) {
    ImGui::Begin("🐙 TurboSnail Controls", &show_turbo_snail_controls_);

    // Model status
    ImGui::Text("Model: %s", model_manager.get_model_name().c_str());
    ImGui::Text("Status: %s", model_manager.is_model_loaded() ? "Loaded" : "No Model");

    auto slicing_status = orchestrator.get_slicing_status();
    if (slicing_status.in_progress) {
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "Slicing in progress...");
    } else if (slicing_status.completed) {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Slicing complete!");
        ImGui::Text("Layers: %d", slicing_status.layers_generated);
        ImGui::Text("Print time: %.1f min", slicing_status.estimated_time / 60.0f);
        ImGui::Text("Filament: %.2f cm³", slicing_status.filament_used);
    }
    ImGui::Separator();

    // Bed settings
    if (ImGui::CollapsingHeader("Bed Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        auto bed_size = settings.get_bed_size();
        ImGui::Text("Bed Size: %.0f x %.0f mm", bed_size.x, bed_size.y);
        float bed_size_array[2] = {bed_size.x, bed_size.y};
        if (ImGui::SliderFloat2("Bed Size", bed_size_array, 100.0f, 400.0f)) {
            settings.set_bed_size(bed_size_array[0], bed_size_array[1]);
        }
    }

    // Model transform
    if (ImGui::CollapsingHeader("Model Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        render_model_transform_controls(settings);
    }

    // Tool actions
    if (ImGui::CollapsingHeader("Tool Actions", ImGuiTreeNodeFlags_DefaultOpen)) {
        render_tool_actions();
    }

    ImGui::End();
}

void GUIRenderer::render_model_transform_controls(SettingsController& settings) {
    auto position = settings.get_model_position();
    auto rotation = settings.get_model_rotation();
    auto scale = settings.get_model_scale();
    auto bed_size = settings.get_bed_size();

    float pos_array[3] = {position.x, position.y, position.z};
    float rot_array[3] = {rotation.x, rotation.y, rotation.z};
    float scale_array[3] = {scale.x, scale.y, scale.z};

    if (ImGui::SliderFloat3("Position", pos_array, 0.0f, bed_size.x)) {
        settings.set_model_position(pos_array[0], pos_array[1], pos_array[2]);
    }

    if (ImGui::SliderFloat3("Rotation", rot_array, -180.0f, 180.0f)) {
        settings.set_model_rotation(rot_array[0], rot_array[1], rot_array[2]);
    }

    if (ImGui::SliderFloat3("Scale", scale_array, 0.1f, 5.0f)) {
        settings.set_model_scale(scale_array[0], scale_array[1], scale_array[2]);
    }
}

void GUIRenderer::render_tool_actions() {
    if (ImGui::Button("Move")) {}
    ImGui::SameLine();
    if (ImGui::Button("Rotate")) {}
    ImGui::SameLine();
    if (ImGui::Button("Scale")) {}

    ImGui::Separator();

    if (ImGui::Button("Cut")) {}
    ImGui::SameLine();
    if (ImGui::Button("Mirror")) {}
    ImGui::SameLine();
    if (ImGui::Button("Duplicate")) {}
}

void GUIRenderer::render_settings_panel(SettingsController& settings) {
    ImGui::Begin("⚙️ Print Settings");

    render_quality_presets(settings);
    ImGui::Separator();

    // Tabbed interface
    if (ImGui::BeginTabBar("SettingsTabs")) {
        if (ImGui::BeginTabItem("Quality")) {
            render_quality_tab(settings);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Speed")) {
            render_speed_tab(settings);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Temperature")) {
            render_temperature_tab(settings);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Advanced")) {
            render_advanced_tab(model_manager, settings);
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}

void GUIRenderer::render_quality_presets(SettingsController& settings) {
    const char* presets[] = { "🚀 Draft", "⚡ Standard", "🎯 Fine" };
    int current_preset = static_cast<int>(settings.get_quality_preset());

    if (ImGui::Combo("Quality Preset", &current_preset, presets, 3)) {
        settings.set_quality_preset(static_cast<SettingsController::QualityPreset>(current_preset));
    }
}

void GUIRenderer::render_quality_tab(SettingsController& settings) {
    ImGui::Text("📐 Layer Settings");

    float layer_height = settings.get_layer_height();
    if (ImGui::SliderFloat("Layer Height", &layer_height, 0.05f, 0.4f, "%.2f mm")) {
        settings.set_layer_height(layer_height);
    }

    int shell_thickness = settings.get_shell_thickness();
    if (ImGui::SliderInt("Shell Thickness", &shell_thickness, 1, 5, "%d layers")) {
        settings.set_shell_thickness(shell_thickness);
    }

    ImGui::Text("🧱 Infill Settings");

    float infill_density = settings.get_infill_density();
    if (ImGui::SliderFloat("Infill Density", &infill_density, 0.0f, 100.0f, "%.0f%%")) {
        settings.set_infill_density(infill_density);
    }

    const char* infill_patterns[] = { "Grid", "Lines", "Honeycomb", "Gyroid" };
    int infill_pattern = static_cast<int>(settings.get_infill_pattern());
    if (ImGui::Combo("Infill Pattern", &infill_pattern, infill_patterns, 4)) {
        settings.set_infill_pattern(static_cast<SettingsController::InfillPattern>(infill_pattern));
    }

    ImGui::Text("🛠️  Support Settings");

    bool support_enabled = settings.is_support_enabled();
    if (ImGui::Checkbox("Generate Support", &support_enabled)) {
        settings.set_support_enabled(support_enabled);
    }
}

void GUIRenderer::render_speed_tab(SettingsController& settings) {
    ImGui::Text("🚀 Print Speeds");

    float print_speed = settings.get_print_speed();
    if (ImGui::SliderFloat("Print Speed", &print_speed, 10.0f, 150.0f, "%.0f mm/s")) {
        settings.set_print_speed(print_speed);
    }

    ImGui::Text("🔄 Retraction");

    float retraction_distance = settings.get_retraction_distance();
    if (ImGui::SliderFloat("Retraction Distance", &retraction_distance, 0.0f, 5.0f, "%.1f mm")) {
        settings.set_retraction_distance(retraction_distance);
    }

    float retraction_speed = settings.get_retraction_speed();
    if (ImGui::SliderFloat("Retraction Speed", &retraction_speed, 10.0f, 80.0f, "%.0f mm/s")) {
        settings.set_retraction_speed(retraction_speed);
    }

    float prime_amount = settings.get_prime_amount();
    if (ImGui::SliderFloat("Prime Amount", &prime_amount, 0.0f, 2.0f, "%.1f mm")) {
        settings.set_prime_amount(prime_amount);
    }
}

void GUIRenderer::render_temperature_tab(SettingsController& settings) {
    ImGui::Text("🌡️  Nozzle Settings");

    float nozzle_temp = settings.get_nozzle_temperature();
    if (ImGui::SliderFloat("Nozzle Temperature", &nozzle_temp, 180.0f, 280.0f, "%.0f°C")) {
        settings.set_nozzle_temperature(nozzle_temp);
    }

    ImGui::Text("🛏️  Bed Settings");

    float bed_temp = settings.get_bed_temperature();
    if (ImGui::SliderFloat("Bed Temperature", &bed_temp, 40.0f, 110.0f, "%.0f°C")) {
        settings.set_bed_temperature(bed_temp);
    }

    ImGui::Text("💨 Cooling");

    float fan_speed = settings.get_fan_speed();
    if (ImGui::SliderFloat("Fan Speed", &fan_speed, 0.0f, 100.0f, "%.0f%%")) {
        settings.set_fan_speed(fan_speed);
    }
}

void GUIRenderer::render_advanced_tab(const Model3DManager& model_manager, SettingsController& settings) {
    ImGui::Text("📊 Material Estimation");

    if (model_manager.is_model_loaded()) {
        render_material_usage(model_manager, settings);
        render_print_time_estimation(model_manager, settings);
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), "Load a model for estimates");
    }

    ImGui::Separator();
    ImGui::Text("⚙️  Machine Limits");
    ImGui::Text("Max Print Volume: 220 x 220 x 250 mm");
    ImGui::Text("Max Nozzle Temp: 280°C");
    ImGui::Text("Max Bed Temp: 110°C");
}

void GUIRenderer::render_material_usage(const Model3DManager& model_manager, const SettingsController& settings) {
    auto model_info = model_manager.get_model_info();
    auto scale = settings.get_model_scale();

    float model_volume = model_info.volume * scale.x * scale.y * scale.z;
    float material_usage = model_volume * settings.get_infill_density() / 100.0f;

    ImGui::Text("Estimated Material: %.2f cm³", material_usage);
    ImGui::Text("Estimated Weight: %.1f g", material_usage * 1.24f);
    ImGui::Text("Estimated Cost: $%.2f", material_usage * 0.025f);
}

void GUIRenderer::render_print_time_estimation(const Model3DManager& model_manager, const SettingsController& settings) {
    auto model_info = model_manager.get_model_info();
    auto scale = settings.get_model_scale();

    float model_height = (model_info.bounds_max.z - model_info.bounds_min.z) * scale.z;
    float total_layers = model_height / settings.get_layer_height();
    float print_time = total_layers * 0.5f / 60.0f; // Estimate: 0.5 min per layer

    ImGui::Text("Estimated Time: %.0f minutes", print_time);
    ImGui::Text("Total Layers: %d", static_cast<int>(total_layers));
}

void GUIRenderer::render_viewport(const Model3DManager& model_manager) {
    ImGui::Begin("🎯 3D Viewport");

    ImVec2 viewport_size = ImGui::GetContentRegionAvail();

    // Draw viewport background
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 cursor_pos = ImGui::GetCursorScreenPos();
    ImVec2 viewport_end = ImVec2(cursor_pos.x + viewport_size.x, cursor_pos.y + viewport_size.y);
    draw_list->AddRectFilled(cursor_pos, viewport_end, IM_COL32(40, 40, 50, 255));

    if (model_manager.is_model_loaded()) {
        // Model info overlay
        ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + 10, ImGui::GetCursorPosY() + 10));
        ImGui::BeginChild("ModelInfo", ImVec2(250, 120), true);
        ImGui::Text("📊 Model Information");
        ImGui::Separator();

        auto model_info = model_manager.get_model_info();
        ImGui::Text("File: %s", model_manager.get_model_name().c_str());
        ImGui::Text("Triangles: %d", model_info.triangle_count);
        ImGui::Text("Volume: %.2f cm³", model_info.volume);
        ImGui::Text("Bounds: %.1f x %.1f x %.1f mm",
                   model_info.bounds_max.x - model_info.bounds_min.x,
                   model_info.bounds_max.y - model_info.bounds_min.y,
                   model_info.bounds_max.z - model_info.bounds_min.z);
        ImGui::EndChild();

    } else {
        // No model loaded - show instructions
        ImVec2 text_size = ImGui::CalcTextSize("No model loaded");
        ImVec2 text_pos = ImVec2(cursor_pos.x + viewport_size.x * 0.5f - text_size.x / 2.0f,
                                 cursor_pos.y + viewport_size.y * 0.5f - text_size.y / 2.0f);
        draw_list->AddText(text_pos, IM_COL32(255, 100, 100, 255), "No model loaded");

        text_size = ImGui::CalcTextSize("Use File → Open Model to load a 3D model");
        text_pos = ImVec2(cursor_pos.x + viewport_size.x * 0.5f - text_size.x / 2.0f,
                        cursor_pos.y + viewport_size.y * 0.5f - text_size.y / 2.0f + 25.0f);
        draw_list->AddText(text_pos, IM_COL32(200, 200, 200, 255), "Use File → Open Model to load a 3D model");
    }

    ImGui::End();
}

void GUIRenderer::render_metrics_panel(const Model3DManager& model_manager, const SlicingOrchestrator& orchestrator) {
    ImGui::Begin("📈 Print Metrics");

    if (ImGui::CollapsingHeader("Print Time Estimation", ImGuiTreeNodeFlags_DefaultOpen)) {
        render_print_time_estimation(model_manager, orchestrator.get_settings());
    }

    if (ImGui::CollapsingHeader("Material Usage", ImGuiTreeNodeFlags_DefaultOpen)) {
        render_material_usage(model_manager, orchestrator.get_settings());
    }

    if (ImGui::CollapsingHeader("Quality Analysis", ImGuiTreeNodeFlags_DefaultOpen)) {
        render_quality_analysis(model_manager, orchestrator.get_settings());
    }

    ImGui::End();
}

void GUIRenderer::render_quality_analysis(const Model3DManager& model_manager, const SettingsController& settings) {
    ImGui::Text("🎯 Quality Metrics:");

    float layer_height = settings.get_layer_height();
    ImGui::Text("   Resolution: %.2f mm/layer", layer_height);

    const char* surface_quality = layer_height <= 0.1f ? "High" : layer_height <= 0.2f ? "Medium" : "Low";
    ImGui::Text("   Surface Quality: %s", surface_quality);

    float infill_density = settings.get_infill_density();
    const char* strength = infill_density >= 40.0f ? "High" : infill_density >= 20.0f ? "Medium" : "Low";
    ImGui::Text("   Strength: %s", strength);

    float print_speed = settings.get_print_speed();
    const char* speed_setting = print_speed <= 50.0f ? "Quality" : print_speed <= 80.0f ? "Standard" : "Fast";
    ImGui::Text("   Speed Setting: %s", speed_setting);
}

void GUIRenderer::render_mesh_analysis_panel(const Model3DManager& model_manager) {
    auto mesh_quality = model_manager.get_mesh_quality();

    ImGui::Begin("🔧 Mesh Repair & Analysis", &show_mesh_analysis_);

    if (ImGui::CollapsingHeader("Validation Results", ImGuiTreeNodeFlags_DefaultOpen)) {
        // Quality score with color coding
        ImU32 quality_color;
        float quality = mesh_quality.quality_score;
        if (quality >= 0.9f) quality_color = IM_COL32(0, 255, 0, 255);      // Green
        else if (quality >= 0.7f) quality_color = IM_COL32(255, 255, 0, 255);  // Yellow
        else if (quality >= 0.5f) quality_color = IM_COL32(255, 165, 0, 255);  // Orange
        else quality_color = IM_COL32(255, 0, 0, 255);                         // Red

        ImGui::Text("Mesh Quality: ");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(
            (float)((quality_color >> IM_COL32_R_SHIFT) & 0xFF) / 255.0f,
            (float)((quality_color >> IM_COL32_G_SHIFT) & 0xFF) / 255.0f,
            (float)((quality_color >> IM_COL32_B_SHIFT) & 0xFF) / 255.0f,
            1.0f),
            "%.1f%%", quality * 100.0f);

        // Status indicators
        if (mesh_quality.is_valid) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "✓ Mesh is valid for 3D printing");
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "⚠ Mesh needs repair");
        }

        if (mesh_quality.is_watertight) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "✓ Watertight mesh");
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "⚠ Non-watertight");
        }
    }

    ImGui::End();
}

void GUIRenderer::render_status_bar(const Model3DManager& model_manager, const SettingsController& settings) {
    ImGui::Begin("StatusBar");

    // Left side status
    if (model_manager.is_model_loaded()) {
        auto model_info = model_manager.get_model_info();
        auto mesh_quality = model_manager.get_mesh_quality();

        const char* mesh_status = "✓ Valid";
        if (!mesh_quality.is_valid) {
            mesh_status = "⚠ Needs Repair";
        }
        if (!mesh_quality.is_printable) {
            mesh_status = "❌ Issues";
        }

        ImGui::Text("🐙 TurboSnail v1.0 | %s | %d triangles | %.2f cm³ | %s",
                   model_manager.get_model_name().c_str(),
                   model_info.triangle_count,
                   model_info.volume,
                   mesh_status);
    } else {
        ImGui::Text("🐙 TurboSnail v1.0 | No model loaded");
    }

    // Right side info
    ImGui::SameLine(ImGui::GetWindowWidth() - 200);
    if (model_manager.is_model_loaded()) {
        auto mesh_quality = model_manager.get_mesh_quality();

        const char* mesh_quality_text = "Good";
        float quality = mesh_quality.quality_score;
        if (quality < 0.5f) mesh_quality_text = "Poor";
        else if (quality < 0.7f) mesh_quality_text = "Fair";
        else if (quality < 0.9f) mesh_quality_text = "Good";
        else mesh_quality_text = "Excellent";

        ImGui::Text("📏 %.2fmm 🕒 %.1fh | Quality: %s | FPS: %.1f",
                   settings.get_layer_height(),
                   model_manager.get_model_info().bounds_max.z / settings.get_layer_height() * 0.5f / 3600.0f,
                   mesh_quality_text,
                   ImGui::GetIO().Framerate);
    } else {
        ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    }

    ImGui::End();
}

} // namespace gui
} // namespace turbo_snail