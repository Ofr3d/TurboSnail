#include "multi_material_gui.hpp"
#include <imgui.h>
#include <algorithm>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace turbo_snail {
namespace gui {

// ═══════════════════════════════════════════════════════════════════════════
// Material Palette Panel Implementation
// ═══════════════════════════════════════════════════════════════════════════

MaterialPalettePanel::MaterialPalettePanel() {
    update_material_colors();
}

void MaterialPalettePanel::render(MaterialAssignmentUIState& state,
                                 const std::vector<config::MaterialProfile>& available_materials,
                                 std::function<void(int)> on_material_selected,
                                 std::function<void(int)> on_material_modified) {

    available_materials_ = available_materials;

    if (!ImGui::CollapsingHeader("Material Palette", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

    // Render material header with controls
    render_material_header();

    // Material list with drag-drop support
    render_material_list(state, on_material_selected);

    // Material properties editor
    if (state.selected_material_id >= 0 &&
        static_cast<size_t>(state.selected_material_id) < available_materials_.size()) {
        render_material_properties(state, on_material_modified);
    }

    // Usage statistics
    render_usage_statistics();

    // Material actions (Add, Remove, Duplicate)
    render_material_actions(state);

    ImGui::PopStyleVar();
}

void MaterialPalettePanel::set_available_materials(const std::vector<config::MaterialProfile>& materials) {
    available_materials_ = materials;
    update_material_colors();
}

void MaterialPalettePanel::update_material_usage(const std::map<int, double>& usage_mm,
                                                const std::map<int, double>& usage_grams) {
    material_usage_cache_ = usage_mm;
    // Store gram usage for display
}

void MaterialPalettePanel::update_material_colors() {
    material_colors_.clear();
    for (size_t i = 0; i < available_materials_.size(); i++) {
        material_colors_[static_cast<int>(i)] = get_material_color(available_materials_[i]);
    }
}

void MaterialPalettePanel::render_material_header() {
    ImGui::Text("Available Materials (%zu)", available_materials_.size());

    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);
    if (ImGui::Button("Add Material")) {
        // Handle add material
    }
    ImGui::SameLine();
    if (ImGui::Button("Import")) {
        // Handle import materials
    }

    ImGui::Separator();
}

void MaterialPalettePanel::render_material_list(MaterialAssignmentUIState& state,
                                              std::function<void(int)> on_material_selected) {

    ImGui::BeginChild("MaterialList", ImVec2(0, 150), true, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    for (size_t i = 0; i < available_materials_.size(); i++) {
        int material_id = static_cast<int>(i);
        const auto& material = available_materials_[i];
        bool is_selected = (state.selected_material_id == material_id);

        // Material color swatch
        ImVec4 color = material_colors_[material_id];
        ImGui::PushStyleColor(ImGuiCol_Button, color);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(color.x * 1.2f, color.y * 1.2f, color.z * 1.2f, color.w));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(color.x * 0.8f, color.y * 0.8f, color.z * 0.8f, color.w));

        std::string button_label = "##mat_" + std::to_string(material_id);
        if (ImGui::Button(button_label.c_str(), ImVec2(20, 20))) {
            state.selected_material_id = material_id;
            if (on_material_selected) {
                on_material_selected(material_id);
            }
        }

        ImGui::PopStyleColor(3);

        ImGui::SameLine();

        // Material name and info
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2);
        ImGui::Text("%s", material.display_name.c_str());
        ImGui::SameLine();

        // Temperature info
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
        ImGui::Text("%d°C", static_cast<int>(material.thermal.nozzle_temperature));
        ImGui::PopStyleColor();

        // Usage info
        auto usage_it = material_usage_cache_.find(material_id);
        if (usage_it != material_usage_cache_.end()) {
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 80);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.8f, 0.3f, 1.0f));
            ImGui::Text("%.1fm", usage_it->second / 1000.0);
            ImGui::PopStyleColor();
        }

        // Handle drag drop source
        if (ImGui::BeginDragDropSource()) {
            ImGui::SetDragDropPayload("MATERIAL_PAYLOAD", &material_id, sizeof(int));
            ImGui::Text("Assign %s", material.display_name.c_str());
            ImGui::EndDragDropSource();
        }

        if (is_selected) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            ImVec2 min = ImGui::GetItemRectMin();
            ImVec2 max = ImGui::GetItemRectMax();
            draw_list->AddRect(min, max, IM_COL32(100, 150, 255, 255), 0.0f, 0, 2.0f);
        }
    }

    ImGui::EndChild();
}

void MaterialPalettePanel::render_material_properties(MaterialAssignmentUIState& state,
                                                    std::function<void(int)> on_material_modified) {

    if (state.selected_material_id < 0 ||
        static_cast<size_t>(state.selected_material_id) >= available_materials_.size()) {
        return;
    }

    auto& material = available_materials_[state.selected_material_id];

    ImGui::Separator();
    ImGui::Text("Material Properties");

    ImGui::BeginChild("MaterialProps", ImVec2(0, 200), true);

    // Basic properties
    ImGui::Text("Name: %s", material.display_name.c_str());
    ImGui::Text("Type: %s", material.material_type.c_str());
    ImGui::Text("Manufacturer: %s", material.manufacturer.c_str());

    ImGui::Separator();

    // Temperature settings
    if (ImGui::TreeNode("Thermal Properties")) {
        ImGui::InputDouble("Nozzle Temp", &material.thermal.nozzle_temperature, 1.0f, 5.0f, "%.0f°C");
        ImGui::InputDouble("Bed Temp", &material.thermal.bed_temperature, 1.0f, 5.0f, "%.0f°C");
        ImGui::InputDouble("Chamber Temp", &material.thermal.chamber_temperature, 1.0f, 5.0f, "%.0f°C");
        ImGui::TreePop();
    }

    // Flow settings
    if (ImGui::TreeNode("Flow Properties")) {
        ImGui::InputDouble("Flow Multiplier", &material.flow.flow_multiplier, 0.01f, 0.1f, "%.2f");
        ImGui::InputDouble("Filament Diameter", &material.flow.filament_diameter, 0.01f, 0.1f, "%.2f mm");
        ImGui::TreePop();
    }

    // Cooling settings
    if (ImGui::TreeNode("Cooling Properties")) {
        ImGui::InputInt("Min Fan Speed", &material.cooling.min_fan_speed);
        ImGui::InputInt("Max Fan Speed", &material.cooling.max_fan_speed);
        ImGui::InputDouble("Min Cooling Layer Time", &material.cooling.min_cooling_layer_time_s, 1.0f, 5.0f, "%.1f s");
        ImGui::TreePop();
    }

    ImGui::EndChild();

    if (ImGui::Button("Apply Changes") && on_material_modified) {
        on_material_modified(state.selected_material_id);
    }
}

void MaterialPalettePanel::render_usage_statistics() {
    if (material_usage_cache_.empty()) {
        return;
    }

    ImGui::Separator();
    ImGui::Text("Material Usage");

    ImGui::BeginChild("UsageStats", ImVec2(0, 100), true);

    double total_usage = 0.0;
    for (const auto& [material_id, usage] : material_usage_cache_) {
        total_usage += usage;
    }

    for (const auto& [material_id, usage] : material_usage_cache_) {
        if (material_id >= 0 && static_cast<size_t>(material_id) < available_materials_.size()) {
            const auto& material = available_materials_[material_id];
            double percentage = (total_usage > 0) ? (usage / total_usage * 100.0) : 0.0;

            ImGui::Text("%s: %.1fm (%.1f%%)",
                       material.display_name.c_str(),
                       usage / 1000.0,
                       percentage);
        }
    }

    ImGui::Text("Total: %.1fm", total_usage / 1000.0);

    ImGui::EndChild();
}

void MaterialPalettePanel::render_material_actions(MaterialAssignmentUIState& state) {
    ImGui::Separator();

    if (ImGui::Button("Add New Material")) {
        // Handle add material
    }
    ImGui::SameLine();
    if (ImGui::Button("Duplicate Selected")) {
        // Handle duplicate material
    }
    ImGui::SameLine();
    if (ImGui::Button("Remove Selected")) {
        // Handle remove material
    }
}

ImVec4 MaterialPalettePanel::get_material_color(const config::MaterialProfile& material) const {
    // Generate color based on material type and properties
    float hue = 0.0f;

    if (material.material_type == "PLA") {
        hue = 200.0f; // Blue range
    } else if (material.material_type == "PETG") {
        hue = 120.0f; // Green range
    } else if (material.material_type == "ABS") {
        hue = 30.0f;  // Orange range
    } else if (material.material_type == "TPU") {
        hue = 280.0f; // Purple range
    } else {
        hue = 0.0f;   // Red range for unknown
    }

    // Convert HSV to RGB
    float h = hue / 360.0f;
    float s = 0.7f;
    float v = 0.9f;

    float c = v * s;
    float x = c * (1 - std::abs(std::fmod(h * 6.0f, 2.0f) - 1.0f));
    float m = v - c;

    float r, g, b;
    if (h < 1.0f / 6.0f) { r = c; g = x; b = 0; }
    else if (h < 2.0f / 6.0f) { r = x; g = c; b = 0; }
    else if (h < 3.0f / 6.0f) { r = 0; g = c; b = x; }
    else if (h < 4.0f / 6.0f) { r = 0; g = x; b = c; }
    else if (h < 5.0f / 6.0f) { r = x; g = 0; b = c; }
    else { r = c; g = 0; b = x; }

    return ImVec4(r + m, g + m, b + m, 1.0f);
}

void MaterialPalettePanel::handle_material_drag_drop(int material_id) {
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("TOOL_PAYLOAD")) {
            int tool_index = *static_cast<const int*>(payload->Data);
            // Handle tool to material assignment
        }
        ImGui::EndDragDropTarget();
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Tool Assignment Panel Implementation
// ═══════════════════════════════════════════════════════════════════════════

ToolAssignmentPanel::ToolAssignmentPanel() {
    // Initialize tool states
    for (int i = 0; i < 8; i++) {
        tool_status_cache_[i] = false;
        tool_temperature_cache_[i] = 20.0f;
    }
}

void ToolAssignmentPanel::render(MaterialAssignmentUIState& state,
                                const multimat::MultiMaterialMesh& mesh,
                                std::function<void(int, int)> on_tool_assigned,
                                std::function<void(int)> on_tool_enabled) {

    if (!ImGui::CollapsingHeader("Tool Assignment", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

    // Tool grid visualization
    render_tool_grid(state, on_tool_assigned);

    // Tool details (when a tool is selected)
    if (state.selected_tool >= 0) {
        render_tool_details(state, state.selected_tool);
    }

    // Tool settings
    render_tool_settings(state);

    // Status indicators
    render_tool_status_indicators();

    ImGui::PopStyleVar();
}

void ToolAssignmentPanel::update_tool_status(const std::map<int, bool>& tool_ready,
                                           const std::map<int, double>& tool_temperatures) {
    tool_status_cache_ = tool_ready;
    tool_temperature_cache_ = tool_temperatures;
}

void ToolAssignmentPanel::update_printer_status(const output::PrinterMMStatus& status) {
    // Update tool statuses from printer
    for (const auto& [tool_id, ready] : status.tool_ready) {
        tool_status_cache_[tool_id] = ready;
    }
    for (const auto& [tool_id, temp] : status.tool_temperature) {
        tool_temperature_cache_[tool_id] = temp;
    }
}

void ToolAssignmentPanel::render_tool_grid(MaterialAssignmentUIState& state,
                                          std::function<void(int, int)> on_tool_assigned) {

    ImGui::Text("Tool Assignment Grid");

    int max_tools = 8; // Maximum tools to display
    int columns = 4;
    float button_size = 60.0f;
    float spacing = 10.0f;

    ImGui::BeginChild("ToolGrid", ImVec2(0, columns * (button_size + spacing)), false);

    for (int i = 0; i < max_tools; i++) {
        if (i > 0 && i % columns == 0) {
            ImGui::NewLine();
        }

        ImGui::PushID(i);

        // Tool button
        bool is_enabled = state.tool_enabled[i];
        bool is_ready = tool_status_cache_[i];
        ImVec4 tool_color = multimat_visualization::generate_tool_color(i);

        if (!is_enabled) {
            tool_color = ImVec4(tool_color.x * 0.3f, tool_color.y * 0.3f, tool_color.z * 0.3f, tool_color.w);
        }

        ImGui::PushStyleColor(ImGuiCol_Button, tool_color);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(tool_color.x * 1.2f, tool_color.y * 1.2f, tool_color.z * 1.2f, tool_color.w));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(tool_color.x * 0.8f, tool_color.y * 0.8f, tool_color.z * 0.8f, tool_color.w));

        std::string tool_label = "T" + std::to_string(i);
        if (ImGui::Button(tool_label.c_str(), ImVec2(button_size, button_size))) {
            state.selected_tool = i;
        }

        ImGui::PopStyleColor(3);

        // Handle drag drop target
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MATERIAL_PAYLOAD")) {
                int material_id = *static_cast<const int*>(payload->Data);
                if (on_tool_assigned) {
                    on_tool_assigned(i, material_id);
                }
            }
            ImGui::EndDragDropTarget();
        }

        // Tool status indicator
        if (is_ready) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            ImVec2 min = ImGui::GetItemRectMin();
            ImVec2 max = ImGui::GetItemRectMax();
            draw_list->AddCircleFilled(ImVec2(max.x - 8, min.y + 8), 4, IM_COL32(0, 255, 0, 255));
        }

        ImGui::SameLine();

        // Material assignment info
        auto material_it = state.tool_to_material_map.find(i);
        if (material_it != state.tool_to_material_map.end()) {
            int material_id = material_it->second;
            if (material_id >= 0 && static_cast<size_t>(material_id) < state.material_names.size()) {
                ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 25);
                ImGui::Text("%s", state.material_names[material_id].substr(0, 8).c_str());
            }
        }

        ImGui::SameLine(spacing);

        ImGui::PopID();
    }

    ImGui::EndChild();
}

void ToolAssignmentPanel::render_tool_details(MaterialAssignmentUIState& state, int tool_index) {
    ImGui::Separator();
    ImGui::Text("Tool T%d Details", tool_index);

    ImGui::BeginChild("ToolDetails", ImVec2(0, 150), true);

    // Tool status
    bool is_ready = tool_status_cache_[tool_index];
    double temperature = tool_temperature_cache_[tool_index];

    ImGui::Text("Status: %s", is_ready ? "Ready" : "Not Ready");
    ImGui::Text("Temperature: %.1f°C", temperature);

    // Material assignment
    auto material_it = state.tool_to_material_map.find(tool_index);
    if (material_it != state.tool_to_material_map.end()) {
        int material_id = material_it->second;
        auto name_it = state.material_names.find(material_id);
        if (name_it != state.material_names.end()) {
            ImGui::Text("Assigned Material: %s", name_it->second.c_str());
        }
    } else {
        ImGui::Text("Assigned Material: None");
    }

    // Filament remaining
    auto filament_it = state.tool_filament_remaining.find(tool_index);
    if (filament_it != state.tool_filament_remaining.end()) {
        ImGui::Text("Filament Remaining: %.1fm", filament_it->second / 1000.0);
    }

    ImGui::EndChild();
}

void ToolAssignmentPanel::render_tool_settings(MaterialAssignmentUIState& state) {
    ImGui::Separator();
    ImGui::Text("Tool Settings");

    if (ImGui::Button("Enable All Tools")) {
        for (int i = 0; i < 8; i++) {
            state.tool_enabled[i] = true;
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Disable All Tools")) {
        for (int i = 0; i < 8; i++) {
            state.tool_enabled[i] = false;
        }
    }

    ImGui::Checkbox("Enable Smart Tool Assignment", &state.enable_smart_tool_change);
}

void ToolAssignmentPanel::render_tool_status_indicators() {
    ImGui::Separator();
    ImGui::Text("Tool Status Overview");

    ImGui::BeginChild("ToolStatus", ImVec2(0, 80), true);

    for (const auto& [tool_id, ready] : tool_status_cache_) {
        if (tool_id >= 8) continue; // Limit to first 8 tools

        ImVec4 status_color = ready ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, status_color);
        ImGui::BulletText("T%d: %s (%.1f°C)", tool_id, ready ? "Ready" : "Not Ready", tool_temperature_cache_[tool_id]);
        ImGui::PopStyleColor();
    }

    ImGui::EndChild();
}

void ToolAssignmentPanel::handle_tool_drag_drop(int tool_index) {
    // Handle drag drop for tool reassignment
}

std::string ToolAssignmentPanel::get_tool_status_text(int tool_index) const {
    bool is_ready = tool_status_cache_.count(tool_index) && tool_status_cache_.at(tool_index);
    return is_ready ? "Ready" : "Not Ready";
}

ImVec4 ToolAssignmentPanel::get_tool_status_color(int tool_index) const {
    bool is_ready = tool_status_cache_.count(tool_index) && tool_status_cache_.at(tool_index);
    return is_ready ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
}

// ═══════════════════════════════════════════════════════════════════════════
// Usage Estimation Panel Implementation
// ═══════════════════════════════════════════════════════════════════════════

UsageEstimationPanel::UsageEstimationPanel() {
    // Initialize default values
    estimated_time_cache_ = 0.0;
}

void UsageEstimationPanel::render(MaterialAssignmentUIState& state,
                                 const multimat::MultiMaterialMesh& mesh) {

    if (!ImGui::CollapsingHeader("Usage Estimation", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

    // Usage overview
    render_usage_overview(state);

    // Material breakdown
    render_material_breakdown(state);

    // Cost analysis
    render_cost_analysis(state);

    // Efficiency metrics
    render_efficiency_metrics(state);

    // Optimization summary
    render_optimization_summary(state);

    ImGui::PopStyleVar();
}

void UsageEstimationPanel::update_estimations(const std::map<int, double>& material_usage_mm,
                                             const std::map<int, double>& material_usage_grams,
                                             const std::map<int, double>& material_costs,
                                             double estimated_time) {
    material_usage_cache_ = material_usage_mm;
    material_cost_cache_ = material_costs;
    estimated_time_cache_ = estimated_time;
}

void UsageEstimationPanel::update_optimization_notes(const std::vector<std::string>& notes) {
    optimization_notes_ = notes;
}

void UsageEstimationPanel::render_usage_overview(MaterialAssignmentUIState& state) {
    ImGui::Text("Print Overview");

    ImGui::BeginChild("UsageOverview", ImVec2(0, 80), true);

    // Calculate totals
    double total_length = 0.0;
    double total_weight = 0.0;
    for (const auto& [material_id, length] : material_usage_cache_) {
        total_length += length;
        auto weight_it = state.material_usage_grams.find(material_id);
        if (weight_it != state.material_usage_grams.end()) {
            total_weight += weight_it->second;
        }
    }

    ImGui::Text("Total Filament: %.1fm (%.1fg)", total_length / 1000.0, total_weight);
    ImGui::Text("Estimated Time: %s", format_time(estimated_time_cache_ * 60).c_str());
    ImGui::Text("Estimated Cost: %s", format_cost(state.total_cost).c_str());
    ImGui::Text("Material Efficiency: %.1f%%", (100.0 - state.waste_percentage));

    ImGui::EndChild();
}

void UsageEstimationPanel::render_material_breakdown(MaterialAssignmentUIState& state) {
    ImGui::Text("Material Breakdown");

    ImGui::BeginChild("MaterialBreakdown", ImVec2(0, 150), true);

    // Prepare data for chart
    std::vector<double> usage_values;
    std::vector<ImVec4> usage_colors;
    std::vector<std::string> material_labels;

    for (const auto& [material_id, usage] : material_usage_cache_) {
        auto color_it = state.material_colors.find(material_id);
        auto name_it = state.material_names.find(material_id);

        if (color_it != state.material_colors.end() && name_it != state.material_names.end()) {
            usage_values.push_back(usage);
            usage_colors.push_back(color_it->second);
            material_labels.push_back(name_it->second);
        }
    }

    // Render usage chart
    if (!usage_values.empty()) {
        multimat_visualization::render_bar_chart(usage_values, usage_colors, ImVec2(200, 100));
    }

    ImGui::EndChild();
}

void UsageEstimationPanel::render_cost_analysis(MaterialAssignmentUIState& state) {
    ImGui::Text("Cost Analysis");

    ImGui::BeginChild("CostAnalysis", ImVec2(0, 120), true);

    double total_material_cost = 0.0;
    for (const auto& [material_id, cost] : material_cost_cache_) {
        total_material_cost += cost;
    }

    ImGui::Text("Material Cost: %s", format_cost(total_material_cost).c_str());
    ImGui::Text("Estimated Print Time Cost: %s", format_cost(estimated_time_cache_ * 0.1).c_str()); // $0.10 per hour
    ImGui::Text("Total Estimated Cost: %s", format_cost(state.total_cost).c_str());

    double waste_cost = total_material_cost * (state.waste_percentage / 100.0);
    ImGui::Text("Waste Cost: %s (%.1f%%)", format_cost(waste_cost).c_str(), state.waste_percentage);

    ImGui::EndChild();
}

void UsageEstimationPanel::render_efficiency_metrics(MaterialAssignmentUIState& state) {
    ImGui::Text("Efficiency Metrics");

    ImGui::BeginChild("EfficiencyMetrics", ImVec2(0, 100), true);

    double efficiency = 100.0 - state.waste_percentage;
    multimat_visualization::render_efficiency_meter(efficiency, ImVec2(150, 50));

    ImGui::SameLine();

    ImGui::BeginGroup();
    ImGui::Text("Material Efficiency");
    ImGui::Text("%.1f%% Efficient", efficiency);
    ImGui::Text("%.1f%% Waste", state.waste_percentage);
    ImGui::EndGroup();

    ImGui::EndChild();
}

void UsageEstimationPanel::render_optimization_summary(MaterialAssignmentUIState& state) {
    if (optimization_notes_.empty()) {
        return;
    }

    ImGui::Text("Optimization Notes");

    ImGui::BeginChild("OptimizationNotes", ImVec2(0, 100), true);

    for (const auto& note : optimization_notes_) {
        ImGui::BulletText("%s", note.c_str());
    }

    ImGui::EndChild();
}

void UsageEstimationPanel::render_usage_chart(const std::map<int, double>& usage_data) {
    // Chart rendering implementation
}

void UsageEstimationPanel::render_cost_chart(const std::map<int, double>& cost_data) {
    // Cost chart rendering implementation
}

void UsageEstimationPanel::render_efficiency_gauge(double efficiency_percentage) {
    multimat_visualization::render_efficiency_meter(efficiency_percentage, ImVec2(100, 100));
}

std::string UsageEstimationPanel::format_usage(double value_mm, double value_grams) const {
    return std::to_string(value_mm / 1000.0) + "m (" + std::to_string(value_grams) + "g)";
}

std::string UsageEstimationPanel::format_cost(double cost) const {
    return "$" + std::to_string(cost).substr(0, std::to_string(cost).find('.') + 3);
}

std::string UsageEstimationPanel::format_time(double minutes) const {
    int hours = static_cast<int>(minutes) / 60;
    int mins = static_cast<int>(minutes) % 60;
    return std::to_string(hours) + "h " + std::to_string(mins) + "m";
}

// ═══════════════════════════════════════════════════════════════════════════
// Optimization Settings Panel Implementation
// ═══════════════════════════════════════════════════════════════════════════

OptimizationSettingsPanel::OptimizationSettingsPanel() {
    // Initialize with default values
}

void OptimizationSettingsPanel::render(MaterialAssignmentUIState& state,
                                      std::function<void()> on_settings_changed) {

    if (!ImGui::CollapsingHeader("Optimization Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

    // Strategy selector
    render_strategy_selector(state);

    // Tool change settings
    render_tool_change_settings(state);

    // Purge tower settings
    render_purge_tower_settings(state);

    // Temperature settings
    render_temperature_settings(state);

    // Waste reduction settings
    render_waste_reduction_settings(state);

    // Optimization preview
    render_optimization_preview();

    ImGui::PopStyleVar();
}

void OptimizationSettingsPanel::update_optimization_preview(const multimat::MaterialSequence& sequence,
                                                           const std::vector<multimat::ToolChange>& tool_changes) {
    current_sequence_ = sequence;
    current_tool_changes_ = tool_changes;
}

void OptimizationSettingsPanel::render_strategy_selector(MaterialAssignmentUIState& state) {
    ImGui::Text("Optimization Strategy");

    const char* strategies[] = {
        "Minimal Changes",
        "Minimal Purge",
        "Balanced",
        "Quality Priority",
        "Speed Priority"
    };

    int current_strategy = static_cast<int>(state.optimization_strategy);
    if (ImGui::Combo("Strategy", &current_strategy, strategies, IM_ARRAYSIZE(strategies))) {
        state.optimization_strategy = static_cast<multimat::ToolChangeOptimizer::OptimizationStrategy>(current_strategy);
        if (on_settings_changed) {
            on_settings_changed();
        }
    }

    // Strategy description
    render_strategy_description(state.optimization_strategy);
}

void OptimizationSettingsPanel::render_tool_change_settings(MaterialAssignmentUIState& state) {
    if (ImGui::TreeNode("Tool Change Settings")) {
        ImGui::Checkbox("Enable Smart Tool Change Optimization", &state.enable_smart_tool_change);

        if (state.enable_smart_tool_change) {
            ImGui::Text("Smart optimization will:");
            ImGui::BulletText("Minimize tool changes using TSP algorithms");
            ImGui::BulletText("Group compatible materials together");
            ImGui::BulletText("Optimize layer-by-layer assignments");
        }

        ImGui::TreePop();
    }
}

void OptimizationSettingsPanel::render_purge_tower_settings(MaterialAssignmentUIState& state) {
    if (ImGui::TreeNode("Purge Tower Settings")) {
        ImGui::Checkbox("Enable Purge Tower", &state.purge_tower_config.enabled);

        if (state.purge_tower_config.enabled) {
            const char* strategies[] = {
                "Fixed Volume",
                "Adaptive Volume",
                "Minimal Waste",
                "Quality Focused"
            };

            int strategy = static_cast<int>(state.purge_tower_config.strategy);
            if (ImGui::Combo("Purge Strategy", &strategy, strategies, IM_ARRAYSIZE(strategies))) {
                state.purge_tower_config.strategy = static_cast<multimat::PurgeTowerConfig::PurgeStrategy>(strategy);
            }

            ImGui::InputDouble("Base Purge Volume", &state.purge_tower_config.base_purge_volume, 1.0f, 5.0f, "%.1f mm³");
            ImGui::Checkbox("Enable Infill Optimization", &state.purge_tower_config.enable_infill_optimization);
            ImGui::Checkbox("Enable Hollow Core", &state.purge_tower_config.enable_hollow_core);
        }

        ImGui::TreePop();
    }
}

void OptimizationSettingsPanel::render_temperature_settings(MaterialAssignmentUIState& state) {
    if (ImGui::TreeNode("Temperature Settings")) {
        ImGui::Checkbox("Enable Temperature Optimization", &state.enable_temperature_optimization);

        if (state.enable_temperature_optimization) {
            ImGui::Checkbox("Enable Preheating", &state.purge_tower_config.enable_temperature_preheat);
            ImGui::InputDouble("Preheat Lead Time", &state.purge_tower_config.preheat_lead_time_s, 1.0f, 5.0f, "%.1f s");
            ImGui::InputDouble("Max Temperature Gradient", &state.purge_tower_config.max_temperature_gradient, 0.5f, 2.0f, "%.1f °C/s");
        }

        ImGui::TreePop();
    }
}

void OptimizationSettingsPanel::render_waste_reduction_settings(MaterialAssignmentUIState& state) {
    if (ImGui::TreeNode("Waste Reduction Settings")) {
        ImGui::Checkbox("Enable Waste Reduction", &state.enable_waste_reduction);

        if (state.enable_waste_reduction) {
            ImGui::Checkbox("Enable Adaptive Purging", &state.enable_adaptive_purging);
            ImGui::Checkbox("Enable Smart Material Ordering", &state.enable_smart_tool_change);
            ImGui::Checkbox("Enable Hollow Core Purge Tower", &state.purge_tower_config.enable_hollow_core);
        }

        ImGui::TreePop();
    }
}

void OptimizationSettingsPanel::render_optimization_preview() {
    if (current_tool_changes_.empty()) {
        return;
    }

    ImGui::Separator();
    ImGui::Text("Optimization Preview");

    ImGui::BeginChild("OptimizationPreview", ImVec2(0, 100), true);

    ImGui::Text("Tool Changes: %zu", current_tool_changes_.size());
    ImGui::Text("Optimization Score: %.1f%%", 85.0); // Example score

    ImGui::EndChild();
}

void OptimizationSettingsPanel::render_strategy_description(multimat::ToolChangeOptimizer::OptimizationStrategy strategy) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));

    switch (strategy) {
        case multimat::ToolChangeOptimizer::OptimizationStrategy::MINIMAL_CHANGES:
            ImGui::Text("Focuses on minimizing the number of tool changes");
            break;
        case multimat::ToolChangeOptimizer::OptimizationStrategy::MINIMAL_PURGE:
            ImGui::Text("Minimizes material waste through reduced purging");
            break;
        case multimat::ToolChangeOptimizer::OptimizationStrategy::BALANCED:
            ImGui::Text("Balances between tool changes and material efficiency");
            break;
        case multimat::ToolChangeOptimizer::OptimizationStrategy::QUALITY_PRIORITY:
            ImGui::Text("Prioritizes print quality over speed/waste reduction");
            break;
        case multimat::ToolChangeOptimizer::OptimizationStrategy::SPEED_PRIORITY:
            ImGui::Text("Prioritizes print speed over material efficiency");
            break;
    }

    ImGui::PopStyleColor();
}

void OptimizationSettingsPanel::render_purge_tower_preview(const multimat::PurgeTowerConfig& config) {
    // Purge tower preview implementation
}

std::string OptimizationSettingsPanel::get_strategy_description(multimat::ToolChangeOptimizer::OptimizationStrategy strategy) const {
    switch (strategy) {
        case multimat::ToolChangeOptimizer::OptimizationStrategy::MINIMAL_CHANGES:
            return "Minimal Changes";
        case multimat::ToolChangeOptimizer::OptimizationStrategy::MINIMAL_PURGE:
            return "Minimal Purge";
        case multimat::ToolChangeOptimizer::OptimizationStrategy::BALANCED:
            return "Balanced";
        case multimat::ToolChangeOptimizer::OptimizationStrategy::QUALITY_PRIORITY:
            return "Quality Priority";
        case multimat::ToolChangeOptimizer::OptimizationStrategy::SPEED_PRIORITY:
            return "Speed Priority";
        default:
            return "Unknown";
    }
}

ImVec4 OptimizationSettingsPanel::get_strategy_color(multimat::ToolChangeOptimizer::OptimizationStrategy strategy) const {
    switch (strategy) {
        case multimat::ToolChangeOptimizer::OptimizationStrategy::MINIMAL_CHANGES:
            return ImVec4(0.2f, 0.8f, 0.2f, 1.0f); // Green
        case multimat::ToolChangeOptimizer::OptimizationStrategy::MINIMAL_PURGE:
            return ImVec4(0.2f, 0.8f, 0.8f, 1.0f); // Cyan
        case multimat::ToolChangeOptimizer::OptimizationStrategy::BALANCED:
            return ImVec4(0.8f, 0.8f, 0.2f, 1.0f); // Yellow
        case multimat::ToolChangeOptimizer::OptimizationStrategy::QUALITY_PRIORITY:
            return ImVec4(0.8f, 0.2f, 0.8f, 1.0f); // Magenta
        case multimat::ToolChangeOptimizer::OptimizationStrategy::SPEED_PRIORITY:
            return ImVec4(0.8f, 0.4f, 0.2f, 1.0f); // Orange
        default:
            return ImVec4(0.5f, 0.5f, 0.5f, 1.0f); // Gray
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Main Multi-Material Assignment Panel Implementation
// ═══════════════════════════════════════════════════════════════════════════

MultiMaterialAssignmentPanel::MultiMaterialAssignmentPanel() {
    initialize_ui_components();
}

void MultiMaterialAssignmentPanel::render(const multimat::MultiMaterialMesh& mesh,
                                         const std::vector<config::MaterialProfile>& available_materials,
                                         const output::PrinterMMConfig& printer_config) {

    current_mesh_ = mesh;
    available_materials_ = available_materials;
    printer_config_ = printer_config;

    if (!ImGui::CollapsingHeader("Multi-Material Assignment", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

    // Main toolbar
    render_main_toolbar();

    // Mode panel
    render_mode_panel();

    // Content area with panels
    render_content_area();

    // Status bar
    render_status_bar();

    // Validation warnings
    render_validation_warnings();

    ImGui::PopStyleVar();
}

void MultiMaterialAssignmentPanel::set_callbacks(std::function<void(int, int)> on_material_assigned,
                                                std::function<void(int, int)> on_tool_assigned,
                                                std::function<void()> on_settings_changed) {
    on_material_assigned_ = on_material_assigned;
    on_tool_assigned_ = on_tool_assigned;
    on_settings_changed_ = on_settings_changed;
}

void MultiMaterialAssignmentPanel::update_mesh_data(const multimat::MultiMaterialMesh& mesh) {
    current_mesh_ = mesh;
    validate_current_setup();
}

void MultiMaterialAssignmentPanel::update_material_usage(const std::map<int, double>& usage_mm,
                                                         const std::map<int, double>& usage_grams) {
    ui_state_.material_usage_mm = usage_mm;
    ui_state_.material_usage_grams = usage_grams;

    if (usage_estimation_) {
        usage_estimation_->update_estimations(usage_mm, usage_grams, ui_state_.material_cost, ui_state_.total_estimated_time);
    }
}

void MultiMaterialAssignmentPanel::update_printer_status(const output::PrinterMMStatus& status) {
    if (tool_assignment_) {
        tool_assignment_->update_printer_status(status);
    }
}

void MultiMaterialAssignmentPanel::update_optimization_results(const multimat::MaterialSequence& sequence,
                                                              const std::vector<multimat::ToolChange>& tool_changes) {
    if (optimization_settings_) {
        optimization_settings_->update_optimization_preview(sequence, tool_changes);
    }
}

void MultiMaterialAssignmentPanel::set_paint_mode(bool enabled) {
    ui_state_.is_paint_mode = enabled;
    ui_state_.current_mode = enabled ? MaterialAssignmentUIState::OperationMode::PAINT_FACE :
                                      MaterialAssignmentUIState::OperationMode::NONE;
}

void MultiMaterialAssignmentPanel::set_gradient_mode(bool enabled) {
    ui_state_.gradient_state.is_active = enabled;
    ui_state_.current_mode = enabled ? MaterialAssignmentUIState::OperationMode::CREATE_GRADIENT :
                                      MaterialAssignmentUIState::OperationMode::NONE;
}

void MultiMaterialAssignmentPanel::set_assignment_mode(MaterialAssignmentUIState::OperationMode mode) {
    ui_state_.current_mode = mode;
}

bool MultiMaterialAssignmentPanel::validate_setup(std::vector<std::string>& errors) const {
    errors.clear();

    // Validate material assignments
    if (current_mesh_.get_unique_material_count() == 0) {
        errors.push_back("No materials assigned to mesh");
    }

    // Validate tool assignments
    int assigned_tools = 0;
    for (const auto& [tool, enabled] : ui_state_.tool_enabled) {
        if (enabled) assigned_tools++;
    }

    if (assigned_tools == 0) {
        errors.push_back("No tools enabled for multi-material printing");
    }

    // Validate printer compatibility
    if (printer_config_.capability == output::MultiMaterialCapability::NONE) {
        errors.push_back("Selected printer does not support multi-material printing");
    }

    // Validate material count vs printer capability
    if (current_mesh_.get_unique_material_count() > printer_config_.max_tools) {
        errors.push_back("Mesh requires more materials than printer supports");
    }

    return errors.empty();
}

std::vector<std::string> MultiMaterialAssignmentPanel::get_optimization_recommendations() const {
    std::vector<std::string> recommendations;

    if (ui_state_.waste_percentage > 15.0) {
        recommendations.push_back("Consider enabling adaptive purging to reduce waste");
    }

    if (ui_state_.total_estimated_time > 600.0) { // 10+ hours
        recommendations.push_back("Consider minimal changes optimization for faster printing");
    }

    if (current_mesh_.get_unique_material_count() > 2) {
        recommendations.push_back("Consider using balanced optimization for best results");
    }

    return recommendations;
}

void MultiMaterialAssignmentPanel::render_main_toolbar() {
    ImGui::Text("Multi-Material Tools");

    // Mode selection buttons
    if (ImGui::Button("Paint Mode")) {
        set_paint_mode(!ui_state_.is_paint_mode);
    }
    ImGui::SameLine();
    if (ImGui::Button("Gradient Mode")) {
        set_gradient_mode(!ui_state_.gradient_state.is_active);
    }
    ImGui::SameLine();
    if (ImGui::Button("Assign Mode")) {
        set_assignment_mode(MaterialAssignmentUIState::OperationMode::ASSIGN_TOOL);
    }

    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);
    if (ImGui::Button("Validate Setup")) {
        validate_current_setup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Auto Optimize")) {
        generate_optimization_notes();
    }

    ImGui::Separator();
}

void MultiMaterialAssignmentPanel::render_mode_panel() {
    if (ui_state_.current_mode == MaterialAssignmentUIState::OperationMode::NONE) {
        return;
    }

    ImGui::Text("Current Mode: %s", get_mode_text(ui_state_.current_mode).c_str());

    switch (ui_state_.current_mode) {
        case MaterialAssignmentUIState::OperationMode::PAINT_FACE:
            render_paint_mode_controls();
            break;
        case MaterialAssignmentUIState::OperationMode::CREATE_GRADIENT:
            render_gradient_mode_controls();
            break;
        case MaterialAssignmentUIState::OperationMode::ASSIGN_TOOL:
            render_assignment_mode_controls();
            break;
        default:
            break;
    }

    ImGui::Separator();
}

void MultiMaterialAssignmentPanel::render_content_area() {
    // Create a split layout for the main content
    if (ImGui::BeginTabBar("MultiMaterialTabs")) {
        if (ImGui::BeginTabItem("Materials")) {
            if (material_palette_) {
                material_palette_->render(ui_state_, available_materials_,
                    [this](int material_id) { handle_material_selection(material_id); },
                    [this](int material_id) { /* Handle material modification */ }
                );
            }
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Tools")) {
            if (tool_assignment_) {
                tool_assignment_->render(ui_state_, current_mesh_,
                    [this](int tool, int material) { handle_tool_assignment(tool, material); },
                    [this](int tool) { /* Handle tool enable/disable */ }
                );
            }
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Usage")) {
            if (usage_estimation_) {
                usage_estimation_->render(ui_state_, current_mesh_);
            }
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Optimization")) {
            if (optimization_settings_) {
                optimization_settings_->render(ui_state_, [this]() {
                    if (on_settings_changed_) on_settings_changed_();
                });
            }
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }
}

void MultiMaterialAssignmentPanel::render_status_bar() {
    ImGui::Separator();

    // Status information
    ImGui::Text("Materials: %d | Tools: %d | Validation: %s",
               current_mesh_.get_unique_material_count(),
               printer_config_.max_tools,
               ui_state_.is_setup_valid ? "✓ Valid" : "✗ Invalid");

    if (!ui_state_.validation_errors.empty()) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        ImGui::Text("(%zu warnings)", ui_state_.validation_errors.size());
        ImGui::PopStyleColor();
    }
}

void MultiMaterialAssignmentPanel::render_validation_warnings() {
    if (ui_state_.validation_errors.empty()) {
        return;
    }

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
    if (ImGui::TreeNode("Validation Warnings")) {
        for (const auto& error : ui_state_.validation_errors) {
            ImGui::BulletText("%s", error.c_str());
        }
        ImGui::TreePop();
    }
    ImGui::PopStyleColor();
}

void MultiMaterialAssignmentPanel::render_paint_mode_controls() {
    ImGui::Text("Paint Controls");

    ImGui::InputFloat("Brush Size", &ui_state_.brush_size, 0.1f, 1.0f, "%.1f");
    ImGui::InputFloat("Brush Strength", &ui_state_.brush_strength, 0.1f, 0.1f, "%.1f");

    ImGui::Text("Click on faces to paint with selected material");
}

void MultiMaterialAssignmentPanel::render_gradient_mode_controls() {
    ImGui::Text("Gradient Controls");

    ImGui::Text("Start Material:");
    ImGui::SameLine();
    if (ImGui::ArrowButton("StartMaterial", ImGuiDir_Left)) {
        // Cycle through materials
    }
    ImGui::SameLine();
    ImGui::Text("Material %d", ui_state_.gradient_state.start_material_id);
    ImGui::SameLine();
    if (ImGui::ArrowButton("StartMaterialRight", ImGuiDir_Right)) {
        // Cycle through materials
    }

    ImGui::Text("End Material:");
    ImGui::SameLine();
    if (ImGui::ArrowButton("EndMaterial", ImGuiDir_Left)) {
        // Cycle through materials
    }
    ImGui::SameLine();
    ImGui::Text("Material %d", ui_state_.gradient_state.end_material_id);
    ImGui::SameLine();
    if (ImGui::ArrowButton("EndMaterialRight", ImGuiDir_Right)) {
        // Cycle through materials
    }

    ImGui::SliderFloat("Gradient Angle", &ui_state_.gradient_state.gradient_angle, 0.0f, 360.0f, "%.0f°");
    ImGui::SliderFloat("Feather", &ui_state_.gradient_state.gradient_feather, 0.0f, 1.0f, "%.2f");
}

void MultiMaterialAssignmentPanel::render_assignment_mode_controls() {
    ImGui::Text("Assignment Controls");

    ImGui::Text("Select objects/faces and assign materials");
    ImGui::Text("Use right-click for context menu");
}

void MultiMaterialAssignmentPanel::handle_material_selection(int material_id) {
    ui_state_.selected_material_id = material_id;

    if (on_material_assigned_) {
        on_material_assigned_(material_id, -1); // -1 means no specific target
    }
}

void MultiMaterialAssignmentPanel::handle_tool_assignment(int tool_index, int material_id) {
    ui_state_.tool_to_material_map[tool_index] = material_id;

    if (on_tool_assigned_) {
        on_tool_assigned_(tool_index, material_id);
    }
}

void MultiMaterialAssignmentPanel::handle_mode_change(MaterialAssignmentUIState::OperationMode new_mode) {
    ui_state_.current_mode = new_mode;
}

void MultiMaterialAssignmentPanel::initialize_ui_components() {
    material_palette_ = std::make_unique<MaterialPalettePanel>();
    tool_assignment_ = std::make_unique<ToolAssignmentPanel>();
    usage_estimation_ = std::make_unique<UsageEstimationPanel>();
    optimization_settings_ = std::make_unique<OptimizationSettingsPanel>();

    // Initialize material colors
    update_material_colors();

    // Initialize default tool states
    for (int i = 0; i < 4; i++) {
        ui_state_.tool_enabled[i] = true;
        ui_state_.tool_filament_remaining[i] = 1000000.0; // 1km default
    }
}

void MultiMaterialAssignmentPanel::update_material_colors() {
    for (size_t i = 0; i < available_materials_.size(); i++) {
        int material_id = static_cast<int>(i);
        ui_state_.material_colors[material_id] = multimat_visualization::generate_material_color(
            material_id, available_materials_[i].display_name);
        ui_state_.material_names[material_id] = available_materials_[i].display_name;
        ui_state_.material_visibility[material_id] = true;
    }
}

void MultiMaterialAssignmentPanel::validate_current_setup() {
    ui_state_.validation_errors.clear();
    ui_state_.is_setup_valid = validate_setup(ui_state_.validation_errors);
}

void MultiMaterialAssignmentPanel::generate_optimization_notes() {
    ui_state_.optimization_notes = get_optimization_recommendations();
}

void MultiMaterialAssignmentPanel::handle_3d_selection(int face_index, int object_index) {
    // Handle 3D mesh selection
    (void)face_index; // Suppress unused parameter warning
    (void)object_index; // Suppress unused parameter warning
}

void MultiMaterialAssignmentPanel::handle_3d_paint_operation(const ImVec2& screen_pos, float radius) {
    // Handle 3D paint operations
    (void)screen_pos; // Suppress unused parameter warning
    (void)radius; // Suppress unused parameter warning
}

void MultiMaterialAssignmentPanel::render_3d_material_overlay() {
    // Render material overlay on 3D mesh
}

std::string MultiMaterialAssignmentPanel::get_mode_text(MaterialAssignmentUIState::OperationMode mode) const {
    switch (mode) {
        case MaterialAssignmentUIState::OperationMode::PAINT_FACE:
            return "Paint Mode";
        case MaterialAssignmentUIState::OperationMode::PAINT_OBJECT:
            return "Object Paint Mode";
        case MaterialAssignmentUIState::OperationMode::ASSIGN_TOOL:
            return "Tool Assignment Mode";
        case MaterialAssignmentUIState::OperationMode::CREATE_GRADIENT:
            return "Gradient Mode";
        case MaterialAssignmentUIState::OperationMode::EDIT_MATERIAL:
            return "Material Edit Mode";
        default:
            return "No Mode";
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Multi-Material Printer Panel Implementation
// ═══════════════════════════════════════════════════════════════════════════

MultiMaterialPrinterPanel::MultiMaterialPrinterPanel() {
    // Initialize printer panel
}

void MultiMaterialPrinterPanel::render(const output::MultiMaterialPrinterManager& printer_manager) {
    if (!ImGui::CollapsingHeader("Multi-Material Printers", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    render_printer_list();
}

void MultiMaterialPrinterPanel::set_callbacks(std::function<void(const std::string&)> on_printer_selected,
                                              std::function<void(const std::string&)> on_printer_connected,
                                              std::function<void()> on_refresh_requested) {
    on_printer_selected_ = on_printer_selected;
    on_printer_connected_ = on_printer_connected;
    on_refresh_requested_ = on_refresh_requested;
}

void MultiMaterialPrinterPanel::update_printer_list(const std::vector<output::PrinterMMConfig>& printers) {
    available_printers_ = printers;
}

void MultiMaterialPrinterPanel::update_printer_status(const std::string& printer_name,
                                                      const output::PrinterMMStatus& status) {
    printer_statuses_[printer_name] = status;
}

void MultiMaterialPrinterPanel::render_printer_list() {
    ImGui::Text("Available Printers (%zu)", available_printers_.size());

    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 60);
    if (ImGui::Button("Refresh")) {
        if (on_refresh_requested_) {
            on_refresh_requested_();
        }
    }

    ImGui::BeginChild("PrinterList", ImVec2(0, 200), true, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    for (const auto& printer : available_printers_) {
        ImGui::PushID(printer.printer_name.c_str());

        bool is_selected = (selected_printer_ == printer.printer_name);
        auto status_it = printer_statuses_.find(printer.printer_name);
        bool has_status = (status_it != printer_statuses_.end());

        // Printer status indicator
        ImVec4 status_color = has_status ? get_printer_status_color(status_it->second) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, status_color);
        ImGui::Bullet();
        ImGui::PopStyleColor();

        ImGui::SameLine();

        // Printer name and info
        if (ImGui::Selectable(printer.printer_name.c_str(), is_selected)) {
            selected_printer_ = printer.printer_name;
            if (on_printer_selected_) {
                on_printer_selected_(printer.printer_name);
            }
        }

        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 100);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
        ImGui::Text("%s", printer.manufacturer.c_str());
        ImGui::PopStyleColor();

        ImGui::PopID();
    }

    ImGui::EndChild();

    // Printer details if selected
    if (!selected_printer_.empty()) {
        auto config_it = std::find_if(available_printers_.begin(), available_printers_.end(),
            [&](const output::PrinterMMConfig& config) {
                return config.printer_name == selected_printer_;
            });

        if (config_it != available_printers_.end()) {
            render_printer_details(selected_printer_);
        }

        auto status_it = printer_statuses_.find(selected_printer_);
        if (status_it != printer_statuses_.end()) {
            render_printer_status(status_it->second);
        }

        render_printer_actions(selected_printer_);
    }
}

void MultiMaterialPrinterPanel::render_printer_details(const std::string& printer_name) {
    auto config_it = std::find_if(available_printers_.begin(), available_printers_.end(),
        [&](const output::PrinterMMConfig& config) {
            return config.printer_name == printer_name;
        });

    if (config_it == available_printers_.end()) {
        return;
    }

    const auto& config = *config_it;

    ImGui::Separator();
    ImGui::Text("Printer Details: %s", printer_name.c_str());

    ImGui::BeginChild("PrinterDetails", ImVec2(0, 120), true);

    ImGui::Text("Manufacturer: %s", config.manufacturer.c_str());
    ImGui::Text("Capability: %d tools", config.max_tools);
    ImGui::Text("Connection: %s", config.connection_protocol.c_str());

    if (config.ams_config) {
        ImGui::Text("AMS Slots: %d", config.ams_config->ams_slots);
    }
    if (config.mmu_config) {
        ImGui::Text("MMU Tools: %d", config.mmu_config->mmu_tools);
    }

    ImGui::EndChild();
}

void MultiMaterialPrinterPanel::render_printer_status(const output::PrinterMMStatus& status) {
    ImGui::Separator();
    ImGui::Text("Printer Status");

    ImGui::BeginChild("PrinterStatus", ImVec2(0, 150), true);

    // Connection status
    ImVec4 conn_color = status.is_connected ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, conn_color);
    ImGui::Text("Status: %s", status.is_connected ? "Connected" : "Disconnected");
    ImGui::PopStyleColor();

    if (status.is_connected) {
        ImGui::Text("Printing: %s", status.is_printing ? "Yes" : "No");

        if (status.ams_status) {
            render_ams_status(*status.ams_status);
        }
        if (status.mmu_status) {
            render_mmu_status(*status.mmu_status);
        }
    }

    if (status.has_error) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
        ImGui::Text("Error: %s", status.error_message.c_str());
        ImGui::PopStyleColor();
    }

    ImGui::EndChild();
}

void MultiMaterialPrinterPanel::render_printer_actions(const std::string& printer_name) {
    ImGui::Separator();

    auto status_it = printer_statuses_.find(printer_name);
    bool is_connected = (status_it != printer_statuses_.end() && status_it->second.is_connected);

    if (is_connected) {
        if (ImGui::Button("Disconnect")) {
            if (on_printer_connected_) {
                on_printer_connected_(printer_name); // Signal disconnect
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Prepare for Print")) {
            render_print_preparation_dialog();
        }
    } else {
        if (ImGui::Button("Connect")) {
            if (on_printer_connected_) {
                on_printer_connected_(printer_name); // Signal connect
            }
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Configure")) {
        auto config_it = std::find_if(available_printers_.begin(), available_printers_.end(),
            [&](const output::PrinterMMConfig& config) {
                return config.printer_name == printer_name;
            });

        if (config_it != available_printers_.end()) {
            render_connection_dialog(*config_it);
        }
    }
}

void MultiMaterialPrinterPanel::render_ams_status(const output::PrinterMMStatus::AMSStatus& status) {
    if (ImGui::TreeNode("AMS Status")) {
        ImGui::Text("AMS Detected: %s", status.ams_detected ? "Yes" : "No");
        ImGui::Text("Active Slot: %d", status.active_slot);

        for (const auto& [slot, loaded] : status.slot_loaded) {
            ImGui::Text("Slot %d: %s", slot, loaded ? "Loaded" : "Empty");
        }

        ImGui::TreePop();
    }
}

void MultiMaterialPrinterPanel::render_mmu_status(const output::PrinterMMStatus::MMUStatus& status) {
    if (ImGui::TreeNode("MMU Status")) {
        ImGui::Text("MMU Detected: %s", status.mmu_detected ? "Yes" : "No");
        ImGui::Text("Active Tool: %d", status.active_tool);
        ImGui::Text("Selector: %s", status.selector_error ? "Error" : "OK");
        ImGui::Text("Idler: %s", status.idler_error ? "Error" : "OK");
        ImGui::Text("Filament Runout: %s", status.filament_runout ? "Yes" : "No");

        ImGui::TreePop();
    }
}

void MultiMaterialPrinterPanel::render_connection_dialog(const output::PrinterMMConfig& config) {
    // Connection dialog implementation
}

void MultiMaterialPrinterPanel::render_print_preparation_dialog() {
    // Print preparation dialog implementation
}

std::string MultiMaterialPrinterPanel::get_printer_status_text(const output::PrinterMMStatus& status) const {
    if (status.has_error) return "Error";
    if (status.is_printing) return "Printing";
    if (status.is_connected) return "Connected";
    return "Disconnected";
}

ImVec4 MultiMaterialPrinterPanel::get_printer_status_color(const output::PrinterMMStatus& status) const {
    if (status.has_error) return ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
    if (status.is_printing) return ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
    if (status.is_connected) return ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
    return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
}

bool MultiMaterialPrinterPanel::is_printer_compatible(const output::PrinterMMConfig& config,
                                                      const multimat::MultiMaterialMesh& mesh) const {
    return config.capability != output::MultiMaterialCapability::NONE &&
           mesh.get_unique_material_count() <= config.max_tools;
}

// ═══════════════════════════════════════════════════════════════════════════
// Multi-Material Visualization Helpers Implementation
// ═══════════════════════════════════════════════════════════════════════════

namespace multimat_visualization {

ImVec4 generate_material_color(int material_id, const std::string& material_name) {
    // Generate consistent colors based on material ID and name
    float hue = (material_id * 137.508f) % 360.0f; // Golden angle for good distribution

    // Adjust hue based on material name for consistency
    float name_hash = 0.0f;
    for (char c : material_name) {
        name_hash += static_cast<float>(c);
    }
    hue = std::fmod(hue + name_hash * 0.1f, 360.0f);

    // Convert HSV to RGB
    float h = hue / 360.0f;
    float s = 0.7f;
    float v = 0.9f;

    float c = v * s;
    float x = c * (1 - std::abs(std::fmod(h * 6.0f, 2.0f) - 1.0f));
    float m = v - c;

    float r, g, b;
    if (h < 1.0f / 6.0f) { r = c; g = x; b = 0; }
    else if (h < 2.0f / 6.0f) { r = x; g = c; b = 0; }
    else if (h < 3.0f / 6.0f) { r = 0; g = c; b = x; }
    else if (h < 4.0f / 6.0f) { r = 0; g = x; b = c; }
    else if (h < 5.0f / 6.0f) { r = x; g = 0; b = c; }
    else { r = c; g = 0; b = x; }

    return ImVec4(r + m, g + m, b + m, 1.0f);
}

ImVec4 generate_tool_color(int tool_index) {
    // Generate distinct colors for tools
    const ImVec4 tool_colors[] = {
        ImVec4(1.0f, 0.2f, 0.2f, 1.0f),  // Red
        ImVec4(0.2f, 1.0f, 0.2f, 1.0f),  // Green
        ImVec4(0.2f, 0.2f, 1.0f, 1.0f),  // Blue
        ImVec4(1.0f, 1.0f, 0.2f, 1.0f),  // Yellow
        ImVec4(1.0f, 0.2f, 1.0f, 1.0f),  // Magenta
        ImVec4(0.2f, 1.0f, 1.0f, 1.0f),  // Cyan
        ImVec4(1.0f, 0.6f, 0.2f, 1.0f),  // Orange
        ImVec4(0.6f, 0.2f, 1.0f, 1.0f),  // Purple
    };

    return tool_colors[tool_index % 8];
}

ImVec4 get_status_color(bool is_ready, bool is_error) {
    if (is_error) return ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
    if (is_ready) return ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
    return ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
}

void render_pie_chart(const std::map<int, double>& data,
                     const std::map<int, ImVec4>& colors,
                     const ImVec2& size) {
    if (data.empty()) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 center = ImGui::GetCursorScreenPos() + size / 2;
    float radius = std::min(size.x, size.y) / 2 - 5;

    double total = 0.0;
    for (const auto& [key, value] : data) {
        total += value;
    }

    float current_angle = 0.0f;
    for (const auto& [key, value] : data) {
        float angle_span = static_cast<float>(value / total * 2 * 3.14159);

        ImVec4 color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        auto color_it = colors.find(key);
        if (color_it != colors.end()) {
            color = color_it->second;
        }

        draw_list->PathArcTo(center, radius, current_angle, current_angle + angle_span, 32);
        draw_list->PathFillConvex(ImGui::ColorConvertFloat4ToU32(color));

        current_angle += angle_span;
    }
}

void render_bar_chart(const std::vector<double>& values,
                     const std::vector<ImVec4>& colors,
                     const ImVec2& size) {
    if (values.empty() || colors.empty()) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    double max_value = *std::max_element(values.begin(), values.end());
    if (max_value <= 0) return;

    float bar_width = size.x / values.size();
    float spacing = 2.0f;

    for (size_t i = 0; i < values.size(); i++) {
        float bar_height = static_cast<float>(values[i] / max_value * size.y);
        ImVec4 color = colors[i % colors.size()];

        ImVec2 bar_min = pos + ImVec2(i * bar_width + spacing, size.y - bar_height);
        ImVec2 bar_max = pos + ImVec2((i + 1) * bar_width - spacing, size.y);

        draw_list->AddRectFilled(bar_min, bar_max, ImGui::ColorConvertFloat4ToU32(color));
    }
}

void render_line_chart(const std::vector<double>& values,
                      const ImVec4& color,
                      const ImVec2& size) {
    if (values.size() < 2) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    double max_value = *std::max_element(values.begin(), values.end());
    double min_value = *std::min_element(values.begin(), values.end());
    double range = max_value - min_value;
    if (range <= 0) return;

    std::vector<ImVec2> points;
    for (size_t i = 0; i < values.size(); i++) {
        float x = pos.x + (static_cast<float>(i) / (values.size() - 1)) * size.x;
        float y = pos.y + size.y - static_cast<float>((values[i] - min_value) / range * size.y);
        points.push_back(ImVec2(x, y));
    }

    for (size_t i = 1; i < points.size(); i++) {
        draw_list->AddLine(points[i - 1], points[i], ImGui::ColorConvertFloat4ToU32(color), 2.0f);
    }
}

void render_circular_progress(float progress, const ImVec4& color, float radius) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 center = ImGui::GetCursorScreenPos() + ImVec2(radius, radius);

    // Background circle
    draw_list->AddCircle(center, radius, ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 0.3f, 0.3f, 1.0f)), 32, 3.0f);

    // Progress arc
    float angle = progress * 2.0f * 3.14159f;
    draw_list->PathArcTo(center, radius, -3.14159f / 2.0f, -3.14159f / 2.0f + angle, 32);
    draw_list->PathStroke(ImGui::ColorConvertFloat4ToU32(color), false, 3.0f);

    // Progress text
    std::string text = std::to_string(static_cast<int>(progress * 100)) + "%";
    ImVec2 text_size = ImGui::CalcTextSize(text.c_str());
    ImVec2 text_pos = center - text_size / 2;
    draw_list->AddText(text_pos, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), text.c_str());

    ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(radius * 2 + 10, 0));
}

void render_linear_progress(float progress, const ImVec4& color, const ImVec2& size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    // Background
    draw_list->AddRectFilled(pos, pos + size, ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 0.3f, 0.3f, 1.0f)));

    // Progress fill
    ImVec2 fill_size = ImVec2(size.x * progress, size.y);
    draw_list->AddRectFilled(pos, pos + fill_size, ImGui::ColorConvertFloat4ToU32(color));

    // Border
    draw_list->AddRect(pos, pos + size, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), 0.0f, 0, 1.0f);

    ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(0, size.y + 5));
}

void render_efficiency_meter(double efficiency, const ImVec2& size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    // Background
    draw_list->AddRectFilled(pos, pos + size, ImGui::ColorConvertFloat4ToU32(ImVec4(0.2f, 0.2f, 0.2f, 1.0f)));

    // Efficiency fill with gradient color
    ImVec4 color = ImVec4(0.0f, 1.0f, 0.0f, 1.0f); // Green
    if (efficiency < 70.0) color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f); // Yellow
    if (efficiency < 50.0) color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f); // Red

    float fill_width = size.x * static_cast<float>(efficiency / 100.0);
    draw_list->AddRectFilled(pos, pos + ImVec2(fill_width, size.y), ImGui::ColorConvertFloat4ToU32(color));

    // Border
    draw_list->AddRect(pos, pos + size, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), 0.0f, 0, 1.0f);

    // Efficiency text
    std::string text = std::to_string(static_cast<int>(efficiency)) + "%";
    ImVec2 text_size = ImGui::CalcTextSize(text.c_str());
    ImVec2 text_pos = pos + ImVec2((size.x - text_size.x) / 2, (size.y - text_size.y) / 2);
    draw_list->AddText(text_pos, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), text.c_str());

    ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(0, size.y + 5));
}

void render_material_swatch(const ImVec4& color, const std::string& label, float size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    // Color swatch
    draw_list->AddRectFilled(pos, pos + ImVec2(size, size), ImGui::ColorConvertFloat4ToU32(color));
    draw_list->AddRect(pos, pos + ImVec2(size, size), ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), 0.0f, 0, 1.0f);

    // Label
    ImVec2 text_pos = pos + ImVec2(size + 5, size / 2 - ImGui::GetTextLineHeight() / 2);
    draw_list->AddText(text_pos, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), label.c_str());

    ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(size + ImGui::CalcTextSize(label.c_str()).x + 10, 0));
}

void render_tool_indicator(int tool_index, const ImVec4& color, bool is_active) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    float size = 16.0f;
    ImVec4 bg_color = is_active ? color : ImVec4(color.x * 0.3f, color.y * 0.3f, color.z * 0.3f, color.w);

    draw_list->AddRectFilled(pos, pos + ImVec2(size, size), ImGui::ColorConvertFloat4ToU32(bg_color));
    draw_list->AddRect(pos, pos + ImVec2(size, size), ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), 0.0f, 0, 1.0f);

    // Tool number
    std::string text = "T" + std::to_string(tool_index);
    ImVec2 text_size = ImGui::CalcTextSize(text.c_str());
    ImVec2 text_pos = pos + ImVec2((size - text_size.x) / 2, (size - text_size.y) / 2);
    draw_list->AddText(text_pos, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), text.c_str());

    ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(size + 5, 0));
}

void render_gradient_preview(const ImVec4& start_color, const ImVec4& end_color,
                            float angle, const ImVec2& size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    // Create gradient effect with multiple rectangles
    int steps = 20;
    for (int i = 0; i < steps; i++) {
        float t = static_cast<float>(i) / (steps - 1);
        ImVec4 color = ImVec4(
            start_color.x + (end_color.x - start_color.x) * t,
            start_color.y + (end_color.y - start_color.y) * t,
            start_color.z + (end_color.z - start_color.z) * t,
            start_color.w + (end_color.w - start_color.w) * t
        );

        float x_offset = (static_cast<float>(i) / steps) * size.x;
        float next_x_offset = (static_cast<float>(i + 1) / steps) * size.x;

        draw_list->AddRectFilled(
            pos + ImVec2(x_offset, 0),
            pos + ImVec2(next_x_offset, size.y),
            ImGui::ColorConvertFloat4ToU32(color)
        );
    }

    // Border
    draw_list->AddRect(pos, pos + size, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), 0.0f, 0, 1.0f);

    ImGui::SetCursorScreenPos(ImGui::GetCursorScreenPos() + ImVec2(0, size.y + 5));
}

void render_warning_icon(const ImVec2& pos) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddText(pos, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 0.0f, 1.0f)), "⚠");
}

void render_error_icon(const ImVec2& pos) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddText(pos, ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 0.0f, 0.0f, 1.0f)), "✗");
}

void render_success_icon(const ImVec2& pos) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddText(pos, ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 1.0f, 0.0f, 1.0f)), "✓");
}

void render_info_icon(const ImVec2& pos) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddText(pos, ImGui::ColorConvertFloat4ToU32(ImVec4(0.5f, 0.8f, 1.0f, 1.0f)), "ℹ");
}

std::string format_percentage(double value) {
    return std::to_string(static_cast<int>(value)) + "%";
}

std::string format_currency(double value) {
    std::string str = std::to_string(value);
    size_t dot_pos = str.find('.');
    if (dot_pos != std::string::npos) {
        str = str.substr(0, dot_pos + 3); // Keep 2 decimal places
    }
    return "$" + str;
}

std::string format_duration(double seconds) {
    int hours = static_cast<int>(seconds) / 3600;
    int minutes = (static_cast<int>(seconds) % 3600) / 60;
    int secs = static_cast<int>(seconds) % 60;

    if (hours > 0) {
        return std::to_string(hours) + "h " + std::to_string(minutes) + "m";
    } else if (minutes > 0) {
        return std::to_string(minutes) + "m " + std::to_string(secs) + "s";
    } else {
        return std::to_string(secs) + "s";
    }
}

std::string format_file_size(double bytes) {
    const char* units[] = {"B", "KB", "MB", "GB"};
    int unit = 0;
    while (bytes >= 1024 && unit < 3) {
        bytes /= 1024;
        unit++;
    }
    return std::to_string(static_cast<int>(bytes)) + " " + units[unit];
}

ImVec2 calculate_centered_text(const std::string& text, const ImVec2& area) {
    ImVec2 text_size = ImGui::CalcTextSize(text.c_str());
    return ImVec2((area.x - text_size.x) / 2, (area.y - text_size.y) / 2);
}

void render_centered_text(const std::string& text, const ImVec2& area) {
    ImVec2 pos = calculate_centered_text(text, area);
    ImGui::SetCursorPos(pos);
    ImGui::Text("%s", text.c_str());
}

void render_wrapped_text(const std::string& text, float max_width) {
    ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + max_width);
    ImGui::Text("%s", text.c_str());
    ImGui::PopTextWrapPos();
}

} // namespace multimat_visualization

// ═══════════════════════════════════════════════════════════════════════════
// Multi-Material UI Utilities Implementation
// ═══════════════════════════════════════════════════════════════════════════

namespace multimat_ui_utils {

void register_material_drag_drop(int material_id, const std::string& material_name) {
    if (ImGui::BeginDragDropSource()) {
        ImGui::SetDragDropPayload("MATERIAL_PAYLOAD", &material_id, sizeof(int));
        ImGui::Text("Assign %s", material_name.c_str());
        ImGui::EndDragDropSource();
    }
}

void register_tool_drag_drop(int tool_index) {
    if (ImGui::BeginDragDropSource()) {
        ImGui::SetDragDropPayload("TOOL_PAYLOAD", &tool_index, sizeof(int));
        ImGui::Text("Tool T%d", tool_index);
        ImGui::EndDragDropSource();
    }
}

bool handle_material_drop(int& target_material_id) {
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MATERIAL_PAYLOAD")) {
            target_material_id = *static_cast<const int*>(payload->Data);
            ImGui::EndDragDropTarget();
            return true;
        }
        ImGui::EndDragDropTarget();
    }
    return false;
}

bool handle_tool_drop(int& target_tool_index) {
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("TOOL_PAYLOAD")) {
            target_tool_index = *static_cast<const int*>(payload->Data);
            ImGui::EndDragDropTarget();
            return true;
        }
        ImGui::EndDragDropTarget();
    }
    return false;
}

void render_validation_error(const std::string& error) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
    multimat_visualization::render_error_icon(ImGui::GetCursorScreenPos());
    ImGui::SameLine();
    ImGui::Text("%s", error.c_str());
    ImGui::PopStyleColor();
}

void render_validation_success() {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
    multimat_visualization::render_success_icon(ImGui::GetCursorScreenPos());
    ImGui::SameLine();
    ImGui::Text("Setup is valid");
    ImGui::PopStyleColor();
}

void render_validation_warning(const std::string& warning) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 0.3f, 1.0f));
    multimat_visualization::render_warning_icon(ImGui::GetCursorScreenPos());
    ImGui::SameLine();
    ImGui::Text("%s", warning.c_str());
    ImGui::PopStyleColor();
}

void render_tooltip(const std::string& text) {
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("%s", text.c_str());
        ImGui::EndTooltip();
    }
}

void render_material_tooltip(const config::MaterialProfile& material) {
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Material: %s", material.display_name.c_str());
        ImGui::Text("Type: %s", material.material_type.c_str());
        ImGui::Text("Manufacturer: %s", material.manufacturer.c_str());
        ImGui::Text("Nozzle Temp: %.0f°C", material.thermal.nozzle_temperature);
        ImGui::Text("Bed Temp: %.0f°C", material.thermal.bed_temperature);
        ImGui::EndTooltip();
    }
}

void render_tool_tooltip(int tool_index, const output::PrinterMMConfig::ToolConfig& config) {
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Tool T%d", tool_index);
        ImGui::Text("Nozzle: %.1fmm %s", config.nozzle_diameter, config.nozzle_material.c_str());
        ImGui::Text("Max Temp: %.0f°C", config.max_temperature);
        ImGui::Text("Filament: %.1fmm", config.filament_diameter);
        ImGui::EndTooltip();
    }
}

void render_material_context_menu(int material_id, bool can_modify) {
    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Edit Properties", NULL, false, can_modify)) {
            // Handle edit
        }
        if (ImGui::MenuItem("Duplicate", NULL, false, can_modify)) {
            // Handle duplicate
        }
        if (ImGui::MenuItem("Remove", NULL, false, can_modify)) {
            // Handle remove
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Assign to All Faces")) {
            // Handle assign to all
        }
        if (ImGui::MenuItem("Clear Assignments")) {
            // Handle clear
        }
        ImGui::EndPopup();
    }
}

void render_tool_context_menu(int tool_index) {
    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Enable Tool")) {
            // Handle enable
        }
        if (ImGui::MenuItem("Disable Tool")) {
            // Handle disable
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Configure Tool")) {
            // Handle configure
        }
        if (ImGui::MenuItem("Calibrate Tool")) {
            // Handle calibrate
        }
        ImGui::EndPopup();
    }
}

void render_assignment_context_menu(int face_index, int object_index) {
    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Assign Material")) {
            // Handle assign material
        }
        if (ImGui::MenuItem("Clear Assignment")) {
            // Handle clear assignment
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Select Connected Faces")) {
            // Handle select connected
        }
        if (ImGui::MenuItem("Select Object")) {
            // Handle select object
        }
        ImGui::EndPopup();
    }
}

bool render_confirmation_dialog(const std::string& title, const std::string& message) {
    bool confirmed = false;

    if (ImGui::BeginPopupModal(title.c_str(), NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", message.c_str());
        ImGui::Separator();

        if (ImGui::Button("OK", ImVec2(120, 0))) {
            confirmed = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    return confirmed;
}

bool render_input_dialog(const std::string& title, const std::string& label,
                        std::string& buffer, ImGuiInputTextFlags flags) {
    bool submitted = false;

    if (ImGui::BeginPopupModal(title.c_str(), NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", label.c_str());

        char buf[256];
        strncpy_s(buf, buffer.c_str(), sizeof(buf));

        if (ImGui::InputText("##input", buf, sizeof(buf), flags)) {
            buffer = buf;
        }

        ImGui::Separator();

        if (ImGui::Button("OK", ImVec2(120, 0))) {
            submitted = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    return submitted;
}

bool render_color_picker(const std::string& title, ImVec4& color) {
    bool changed = false;

    if (ImGui::BeginPopupModal(title.c_str(), NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (ImGui::ColorPicker4("##color_picker", &color.x)) {
            changed = true;
        }

        ImGui::Separator();

        if (ImGui::Button("OK", ImVec2(120, 0))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    return changed;
}

// Animation system (simplified)
static std::map<std::string, float> animated_floats_;
static std::map<std::string, ImVec4> animated_colors_;

void update_animations() {
    float delta_time = ImGui::GetIO().DeltaTime;

    // Update float animations
    for (auto& [key, value] : animated_floats_) {
        // Simple easing animation would go here
        (void)key; (void)value; (void)delta_time; // Suppress unused warnings
    }

    // Update color animations
    for (auto& [key, value] : animated_colors_) {
        // Color interpolation would go here
        (void)key; (void)value; // Suppress unused warnings
    }
}

float get_animated_value(const std::string& key, float target_value, float speed) {
    float& current = animated_floats_[key];
    float diff = target_value - current;
    current += diff * speed * ImGui::GetIO().DeltaTime;
    return current;
}

ImVec4 get_animated_color(const std::string& key, const ImVec4& target_color, float speed) {
    ImVec4& current = animated_colors_[key];
    float delta_time = ImGui::GetIO().DeltaTime;

    current.x += (target_color.x - current.x) * speed * delta_time;
    current.y += (target_color.y - current.y) * speed * delta_time;
    current.z += (target_color.z - current.z) * speed * delta_time;
    current.w += (target_color.w - current.w) * speed * delta_time;

    return current;
}

} // namespace multimat_ui_utils

} // namespace gui
} // namespace turbo_snail