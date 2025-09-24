/**
 * @file layout_manager.cpp
 * @brief Implementation of layout manager
 */

#include "layout_manager.hpp"
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <numeric>

namespace turbo_snail {
namespace gui {
namespace professional {

// ═══════════════════════════════════════════════════════════════════════════
// LayoutManager Implementation
// ═══════════════════════════════════════════════════════════════════════════

LayoutManager::LayoutManager() {
    // Initialize default configuration
    config_.window_size = ImVec2(1400, 900);
    config_.min_window_size = ImVec2(800, 600);
    config_.max_window_size = ImVec2(FLT_MAX, FLT_MAX);

    // Register default panel presets
    LayoutPresets::register_default_presets(*this);
}

LayoutManager::~LayoutManager() = default;

void LayoutManager::add_panel(const LayoutPanel& panel) {
    // Ensure unique ID
    std::string unique_id = panel.id;
    int counter = 1;
    while (panel_index_.find(unique_id) != panel_index_.end()) {
        unique_id = panel.id + "_" + std::to_string(counter++);
    }

    // Create panel with unique ID
    LayoutPanel new_panel = panel;
    new_panel.id = unique_id;

    panels_.push_back(new_panel);
    panel_index_[unique_id] = panels_.size() - 1;

    needs_relayout_ = true;
}

void LayoutManager::remove_panel(const std::string& panel_id) {
    auto it = panel_index_.find(panel_id);
    if (it != panel_index_.end()) {
        size_t index = it->second;
        panels_.erase(panels_.begin() + index);

        // Update index mapping
        panel_index_.clear();
        for (size_t i = 0; i < panels_.size(); ++i) {
            panel_index_[panels_[i].id] = i;
        }

        needs_relayout_ = true;
    }
}

LayoutPanel* LayoutManager::get_panel(const std::string& panel_id) {
    auto it = panel_index_.find(panel_id);
    return (it != panel_index_.end()) ? &panels_[it->second] : nullptr;
}

void LayoutManager::show_panel(const std::string& panel_id) {
    LayoutPanel* panel = get_panel(panel_id);
    if (panel) {
        panel->visible = true;
        needs_relayout_ = true;
    }
}

void LayoutManager::hide_panel(const std::string& panel_id) {
    LayoutPanel* panel = get_panel(panel_id);
    if (panel) {
        panel->visible = false;
        needs_relayout_ = true;
    }
}

void LayoutManager::toggle_panel(const std::string& panel_id) {
    LayoutPanel* panel = get_panel(panel_id);
    if (panel) {
        panel->visible = !panel->visible;
        needs_relayout_ = true;
    }
}

bool LayoutManager::is_panel_visible(const std::string& panel_id) const {
    auto it = panel_index_.find(panel_id);
    return (it != panel_index_.end()) ? panels_[it->second].visible : false;
}

void LayoutManager::set_layout_mode(LayoutConfig::Mode mode) {
    if (config_.current_mode != mode) {
        config_.current_mode = mode;
        needs_relayout_ = true;

        // Apply mode-specific configuration
        switch (mode) {
            case LayoutConfig::Mode::COMPACT:
                hide_panel("left_sidebar");
                hide_panel("right_panel");
                break;
            case LayoutConfig::Mode::FULLSCREEN:
                hide_panel("left_sidebar");
                hide_panel("right_panel");
                hide_panel("top_ribbon");
                hide_panel("bottom_status");
                break;
            case LayoutConfig::Mode::DEFAULT:
            default:
                show_panel("left_sidebar");
                show_panel("right_panel");
                show_panel("top_ribbon");
                show_panel("bottom_status");
                break;
        }
    }
}

void LayoutManager::save_layout_preset(const std::string& name) {
    std::vector<LayoutPanel> preset_panels;
    for (const auto& panel : panels_) {
        preset_panels.push_back(panel);
    }
    config_.presets[name] = std::move(preset_panels);
}

void LayoutManager::load_layout_preset(const std::string& name) {
    auto it = config_.presets.find(name);
    if (it != config_.presets.end()) {
        panels_ = it->second;

        // Rebuild index
        panel_index_.clear();
        for (size_t i = 0; i < panels_.size(); ++i) {
            panel_index_[panels_[i].id] = i;
        }

        needs_relayout_ = true;
    }
}

void LayoutManager::set_window_size(const ImVec2& size) {
    if (config_.window_size.x != size.x || config_.window_size.y != size.y) {
        config_.window_size = size;
        needs_relayout_ = true;

        // Handle responsive layout
        if (config_.enable_responsive_layout) {
            update_responsive_layout();
        }
    }
}

void LayoutManager::calculate_layout() {
    if (!needs_relayout_) {
        return;
    }

    switch (config_.current_mode) {
        case LayoutConfig::Mode::COMPACT:
            calculate_compact_layout();
            break;
        case LayoutConfig::Mode::FOCUS:
            // For focus mode, determine which panel should be focused
            // For now, focus on main viewport
            calculate_focus_layout("main_viewport");
            break;
        case LayoutConfig::Mode::FULLSCREEN:
            calculate_fullscreen_layout();
            break;
        case LayoutConfig::Mode::DEFAULT:
        default:
            calculate_default_layout();
            break;
    }

    // Apply constraints and resolve overlaps
    apply_constraints_to_all_panels();
    resolve_panel_overlaps();

    needs_relayout_ = false;
    layout_calculated_ = true;
}

ImVec2 LayoutManager::get_available_workspace_size() const {
    ImRect workspace = calculate_workspace_rect();
    return ImVec2(workspace.GetWidth(), workspace.GetHeight());
}

ImRect LayoutManager::get_panel_bounds(const std::string& panel_id) const {
    auto it = panel_index_.find(panel_id);
    if (it != panel_index_.end()) {
        const LayoutPanel& panel = panels_[it->second];
        return ImRect(panel.position, panel.position + panel.size);
    }
    return ImRect();
}

ImVec2 LayoutManager::get_panel_position(const std::string& panel_id) const {
    auto it = panel_index_.find(panel_id);
    return (it != panel_index_.end()) ? panels_[it->second].position : ImVec2(0, 0);
}

ImVec2 LayoutManager::get_panel_size(const std::string& panel_id) const {
    auto it = panel_index_.find(panel_id);
    return (it != panel_index_.end()) ? panels_[it->second].size : ImVec2(0, 0);
}

void LayoutManager::dock_panel(const std::string& panel_id, const std::string& target_panel_id,
                               AnchorPosition anchor, const ImVec2& offset) {
    LayoutPanel* panel = get_panel(panel_id);
    if (!panel) return;

    panel->dock_to_panel = target_panel_id;
    panel->anchor = anchor;
    panel->dock_offset = offset;
    needs_relayout_ = true;
}

void LayoutManager::undock_panel(const std::string& panel_id) {
    LayoutPanel* panel = get_panel(panel_id);
    if (!panel) return;

    panel->dock_to_panel.clear();
    panel->anchor = AnchorPosition::MIDDLE_CENTER;
    panel->dock_offset = ImVec2(0, 0);
    needs_relayout_ = true;
}

bool LayoutManager::is_panel_docked(const std::string& panel_id) const {
    auto it = panel_index_.find(panel_id);
    return (it != panel_index_.end()) ? !panels_[it->second].dock_to_panel.empty() : false;
}

void LayoutManager::resize_panel(const std::string& panel_id, const ImVec2& new_size) {
    LayoutPanel* panel = get_panel(panel_id);
    if (!panel || !panel->resizable) return;

    // Apply constraints
    ImVec2 constrained_size = new_size;
    constrain_panel_size(panel_id, constrained_size);

    panel->size = constrained_size;
    needs_relayout_ = true;
}

void LayoutManager::move_panel(const std::string& panel_id, const ImVec2& new_position) {
    LayoutPanel* panel = get_panel(panel_id);
    if (!panel || !panel->movable) return;

    panel->position = new_position;
    needs_relayout_ = true;
}

void LayoutManager::set_panel_constraints(const std::string& panel_id, const SizeConstraints& constraints) {
    LayoutPanel* panel = get_panel(panel_id);
    if (panel) {
        panel->constraints = constraints;
        needs_relayout_ = true;
    }
}

void LayoutManager::constrain_panel_size(const std::string& panel_id, ImVec2& size) const {
    auto it = panel_index_.find(panel_id);
    if (it != panel_index_.end()) {
        size = constrain_size_to_constraints(size, panels_[it->second].constraints);
    }
}

void LayoutManager::update_responsive_layout() {
    if (!config_.enable_responsive_layout) {
        return;
    }

    LayoutConfig::Mode responsive_mode = determine_responsive_mode();
    if (responsive_mode != config_.current_mode) {
        apply_responsive_preset(responsive_mode);
    }
}

LayoutConfig::Mode LayoutManager::get_responsive_mode() const {
    return determine_responsive_mode();
}

void LayoutManager::begin_frame() {
    // Check if layout recalculation is needed
    if (needs_relayout_) {
        calculate_layout();
    }
}

void LayoutManager::render_panels() {
    for (auto& panel : panels_) {
        if (panel.visible) {
            render_panel(panel);
        }
    }
}

void LayoutManager::end_frame() {
    // Handle post-frame cleanup and state updates
    if (debug_mode_) {
        render_debug_overlay();
    }
}

void LayoutManager::handle_window_resize(const ImVec2& new_size) {
    set_window_size(new_size);
}

void LayoutManager::handle_panel_interaction(const std::string& panel_id, ImGuiWindowFlags flags) {
    LayoutPanel* panel = get_panel(panel_id);
    if (!panel) return;

    // Handle resize if needed
    if (flags & ImGuiWindowFlags_ChildWindow) {
        handle_panel_resize(*panel);
    }

    // Handle move if needed
    if (flags & ImGuiWindowFlags_ChildWindow && (flags & ImGuiWindowFlags_NoMove) == 0) {
        handle_panel_move(*panel);
    }

    // Handle docking
    handle_panel_docking(*panel);

    // Handle collapse
    handle_panel_collapse(*panel);
}

void LayoutManager::update_panel_state(const std::string& panel_id, bool visible,
                                      const ImVec2& position, const ImVec2& size) {
    LayoutPanel* panel = get_panel(panel_id);
    if (!panel) return;

    panel->visible = visible;
    panel->position = position;
    panel->size = size;

    needs_relayout_ = true;
}

bool LayoutManager::validate_layout() const {
    for (const auto& panel : panels_) {
        if (!validate_panel_position(panel) ||
            !validate_panel_size(panel) ||
            !validate_panel_constraints(panel)) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> LayoutManager::get_layout_issues() const {
    std::vector<std::string> issues;

    for (const auto& panel : panels_) {
        if (!validate_panel_position(panel)) {
            issues.push_back("Panel '" + panel.id + "' has invalid position");
        }
        if (!validate_panel_size(panel)) {
            issues.push_back("Panel '" + panel.id + "' has invalid size");
        }
        if (!validate_panel_constraints(panel)) {
            issues.push_back("Panel '" + panel.id + "' violates constraints");
        }
    }

    return issues;
}

// ═══════════════════════════════════════════════════════════════════════════
// Layout Calculation Methods
// ═══════════════════════════════════════════════════════════════════════════

void LayoutManager::calculate_default_layout() {
    ImRect workspace = calculate_workspace_rect();
    float top_height = config_.default_top_ribbon_height;
    float bottom_height = config_.default_bottom_status_height;
    float sidebar_width = config_.default_sidebar_width;
    float right_panel_width = config_.default_right_panel_width;

    // Calculate main viewport area
    float viewport_y = workspace.Min.y + top_height;
    float viewport_height = workspace.GetHeight() - top_height - bottom_height;
    float viewport_x = workspace.Min.x + sidebar_width;
    float viewport_width = workspace.GetWidth() - sidebar_width - right_panel_width;

    // Update panel positions and sizes
    for (auto& panel : panels_) {
        switch (panel.type) {
            case PanelType::TOP_RIBBON:
                panel.position = workspace.Min;
                panel.size = ImVec2(workspace.GetWidth(), top_height);
                break;
            case PanelType::BOTTOM_STATUS:
                panel.position = ImVec2(workspace.Min.x, workspace.Max.y - bottom_height);
                panel.size = ImVec2(workspace.GetWidth(), bottom_height);
                break;
            case PanelType::LEFT_SIDEBAR:
                panel.position = ImVec2(workspace.Min.x, workspace.Min.y + top_height);
                panel.size = ImVec2(sidebar_width, viewport_height);
                break;
            case PanelType::RIGHT_PANEL:
                panel.position = ImVec2(workspace.Max.x - right_panel_width, workspace.Min.y + top_height);
                panel.size = ImVec2(right_panel_width, viewport_height);
                break;
            case PanelType::MAIN_VIEWPORT:
                panel.position = ImVec2(viewport_x, viewport_y);
                panel.size = ImVec2(viewport_width, viewport_height);
                break;
            default:
                // Keep floating panels as-is or dock them appropriately
                if (!panel.dock_to_panel.empty()) {
                    ImVec2 docked_pos = calculate_docked_position(panel);
                    ImVec2 docked_size = calculate_docked_size(panel);
                    panel.position = docked_pos;
                    panel.size = docked_size;
                }
                break;
        }
    }
}

void LayoutManager::calculate_compact_layout() {
    ImRect workspace = calculate_workspace_rect();
    float top_height = config_.default_top_ribbon_height * 0.7f;
    float bottom_height = config_.default_bottom_status_height;

    // Hide side panels and show main viewport full width
    for (auto& panel : panels_) {
        switch (panel.type) {
            case PanelType::TOP_RIBBON:
                panel.position = workspace.Min;
                panel.size = ImVec2(workspace.GetWidth(), top_height);
                break;
            case PanelType::BOTTOM_STATUS:
                panel.position = ImVec2(workspace.Min.x, workspace.Max.y - bottom_height);
                panel.size = ImVec2(workspace.GetWidth(), bottom_height);
                break;
            case PanelType::MAIN_VIEWPORT:
                panel.position = ImVec2(workspace.Min.x, workspace.Min.y + top_height);
                panel.size = ImVec2(workspace.GetWidth(), workspace.GetHeight() - top_height - bottom_height);
                break;
            case PanelType::LEFT_SIDEBAR:
            case PanelType::RIGHT_PANEL:
                panel.visible = false;
                break;
            default:
                break;
        }
    }
}

void LayoutManager::calculate_focus_layout(const std::string& focus_panel_id) {
    ImRect workspace = calculate_workspace_rect();

    // Hide all panels except the focus panel
    for (auto& panel : panels_) {
        if (panel.id == focus_panel_id) {
            panel.position = workspace.Min;
            panel.size = ImVec2(workspace.GetWidth(), workspace.GetHeight());
            panel.visible = true;
        } else {
            panel.visible = false;
        }
    }
}

void LayoutManager::calculate_fullscreen_layout() {
    ImRect workspace = calculate_workspace_rect();

    // Only show main viewport fullscreen
    for (auto& panel : panels_) {
        if (panel.type == PanelType::MAIN_VIEWPORT) {
            panel.position = workspace.Min;
            panel.size = ImVec2(workspace.GetWidth(), workspace.GetHeight());
            panel.visible = true;
        } else {
            panel.visible = false;
        }
    }
}

void LayoutManager::arrange_docked_panels() {
    for (auto& panel : panels_) {
        if (!panel.dock_to_panel.empty() && panel.visible) {
            ImVec2 docked_pos = calculate_docked_position(panel);
            ImVec2 docked_size = calculate_docked_size(panel);
            panel.position = docked_pos;
            panel.size = docked_size;
        }
    }
}

void LayoutManager::arrange_floating_panels() {
    // Floating panels arrange themselves based on their manual positions
    // or default positions if not set
}

void LayoutManager::apply_constraints_to_all_panels() {
    for (auto& panel : panels_) {
        if (panel.visible) {
            constrain_panel_size(panel.id, panel.size);
        }
    }
}

void LayoutManager::resolve_panel_overlaps() {
    // Simple overlap resolution - move overlapping panels apart
    for (size_t i = 0; i < panels_.size(); ++i) {
        for (size_t j = i + 1; j < panels_.size(); ++j) {
            if (panels_[i].visible && panels_[j].visible &&
                panels_overlap(panels_[i].id, panels_[j].id)) {
                // Simple resolution: move second panel down and right
                panels_[j].position.x += 10.0f;
                panels_[j].position.y += 10.0f;
            }
        }
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Validation Methods
// ═══════════════════════════════════════════════════════════════════════════

bool LayoutManager::validate_panel_position(const LayoutPanel& panel) const {
    ImRect workspace = calculate_workspace_rect();
    return workspace.Contains(panel.position);
}

bool LayoutManager::validate_panel_size(const LayoutPanel& panel) const {
    return panel.size.x > 0 && panel.size.y > 0 &&
           panel.size.x <= config_.max_window_size.x &&
           panel.size.y <= config_.max_window_size.y;
}

bool LayoutManager::validate_panel_constraints(const LayoutPanel& panel) const {
    return panel.size.x >= panel.constraints.min_size.x &&
           panel.size.y >= panel.constraints.min_size.y &&
           panel.size.x <= panel.constraints.max_size.x &&
           panel.size.y <= panel.constraints.max_size.y;
}

// ═══════════════════════════════════════════════════════════════════════════
// Rendering Methods
// ═══════════════════════════════════════════════════════════════════════════

void LayoutManager::render_panel(LayoutPanel& panel) {
    if (!panel.visible || !panel.render_callback) {
        return;
    }

    // Setup window flags
    ImGuiWindowFlags flags = panel.window_flags;
    if (!panel.resizable) flags |= ImGuiWindowFlags_NoResize;
    if (!panel.movable) flags |= ImGuiWindowFlags_NoMove;
    if (!panel.collapsible) flags |= ImGuiWindowFlags_NoCollapse;
    if (panel.always_on_top) flags |= ImGuiWindowFlags_AlwaysAutoResize;

    // Push styling
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, panel.border_rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, panel.border_thickness);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, panel.background_color);

    // Begin window
    if (ImGui::Begin(panel.title.c_str(), nullptr, flags)) {
        // Handle panel interaction
        handle_panel_interaction(panel.id, flags);

        // Render content
        panel.render_callback(panel);

        // Render resize handles
        if (panel.resizable) {
            render_resize_handles(panel);
        }

        // Render dock indicators
        if (panel.dockable) {
            render_dock_indicators(panel);
        }
    }

    ImGui::End();

    // Pop styling
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

void LayoutManager::render_panel_frame(LayoutPanel& panel) {
    // Custom panel frame rendering can be implemented here
    // For now, we rely on ImGui's default window rendering
}

void LayoutManager::render_panel_content(LayoutPanel& panel) {
    if (panel.render_callback) {
        panel.render_callback(panel);
    }
}

void LayoutManager::render_resize_handles(LayoutPanel& panel) {
    // Render resize handles for resizable panels
    // This is a simplified implementation
    ImGui::SameLine();
    ImGui::Text("🔲");  // Resize handle indicator
}

void LayoutManager::render_dock_indicators(LayoutPanel& panel) {
    // Render docking indicators when dragging
    // This is a simplified implementation
    if (ImGui::IsMouseDragging(0)) {
        ImGui::Text("📌");  // Dock indicator
    }
}

void LayoutManager::render_debug_overlay() {
    if (ImGui::Begin("Layout Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Panels: %zu", panels_.size());
        ImGui::Text("Mode: %d", static_cast<int>(config_.current_mode));
        ImGui::Text("Window: %.0f x %.0f", config_.window_size.x, config_.window_size.y);
        ImGui::Text("Needs relayout: %s", needs_relayout_ ? "Yes" : "No");

        if (ImGui::CollapsingHeader("Panel List")) {
            for (const auto& panel : panels_) {
                ImGui::BulletText("%s (%s) - %s", panel.title.c_str(),
                                 panel.id.c_str(), panel.visible ? "Visible" : "Hidden");
            }
        }

        auto issues = get_layout_issues();
        if (!issues.empty()) {
            ImGui::TextColored(ImVec4(1, 0, 0, 1), "Issues: %zu", issues.size());
            for (const auto& issue : issues) {
                ImGui::Text("  - %s", issue.c_str());
            }
        }
    }
    ImGui::End();
}

// ═══════════════════════════════════════════════════════════════════════════
// Interaction Handling Methods
// ═══════════════════════════════════════════════════════════════════════════

void LayoutManager::handle_panel_resize(LayoutPanel& panel) {
    // Panel resize handling would be implemented here
    // This would track mouse drag operations on panel edges
}

void LayoutManager::handle_panel_move(LayoutPanel& panel) {
    // Panel move handling would be implemented here
    // This would track mouse drag operations on panel title bars
}

void LayoutManager::handle_panel_docking(LayoutPanel& panel) {
    // Panel docking handling would be implemented here
    // This would handle drag-and-drop docking operations
}

void LayoutManager::handle_panel_collapse(LayoutPanel& panel) {
    // Panel collapse handling would be implemented here
    // This would handle panel collapse/expand state changes
}

// ═══════════════════════════════════════════════════════════════════════════
// Helper Methods
// ═══════════════════════════════════════════════════════════════════════════

ImRect LayoutManager::calculate_workspace_rect() const {
    return ImRect(ImVec2(0, 0), config_.window_size);
}

ImVec2 LayoutManager::calculate_docked_position(const LayoutPanel& panel) const {
    LayoutPanel* target = get_panel(panel.dock_to_panel);
    if (!target) return panel.position;

    ImRect target_bounds(target->position, target->position + target->size);
    return LayoutUtils::calculate_anchor_position(panel.anchor, target_bounds) + panel.dock_offset;
}

ImVec2 LayoutManager::calculate_docked_size(const LayoutPanel& panel) const {
    // For now, return the panel's current size
    // More sophisticated docking logic would calculate size based on target and anchor
    return panel.size;
}

bool LayoutManager::panels_overlap(const std::string& panel1_id, const std::string& panel2_id) const {
    ImRect bounds1 = get_panel_bounds(panel1_id);
    ImRect bounds2 = get_panel_bounds(panel2_id);
    return bounds1.Overlaps(bounds2);
}

LayoutConfig::Mode LayoutManager::determine_responsive_mode() const {
    return LayoutUtils::get_responsive_mode_for_size(
        config_.window_size,
        config_.responsive_breakpoint_small,
        config_.responsive_breakpoint_medium
    );
}

void LayoutManager::apply_responsive_preset(LayoutConfig::Mode mode) {
    switch (mode) {
        case LayoutConfig::Mode::COMPACT:
            set_layout_mode(LayoutConfig::Mode::COMPACT);
            break;
        case LayoutConfig::Mode::FULLSCREEN:
            set_layout_mode(LayoutConfig::Mode::FULLSCREEN);
            break;
        default:
            set_layout_mode(LayoutConfig::Mode::DEFAULT);
            break;
    }
}

ImVec2 LayoutManager::constrain_size_to_constraints(const ImVec2& size, const SizeConstraints& constraints) const {
    ImVec2 constrained_size = size;

    // Apply min/max constraints
    constrained_size.x = std::max(constraints.min_size.x, std::min(constraints.max_size.x, constrained_size.x));
    constrained_size.y = std::max(constraints.min_size.y, std::min(constraints.max_size.y, constrained_size.y));

    // Apply aspect ratio constraint if needed
    if (constraints.preserve_aspect_ratio && constraints.aspect_ratio > 0) {
        float current_ratio = constrained_size.x / constrained_size.y;
        if (current_ratio > constraints.aspect_ratio) {
            constrained_size.y = constrained_size.x / constraints.aspect_ratio;
        } else {
            constrained_size.x = constrained_size.y * constraints.aspect_ratio;
        }
    }

    return constrained_size;
}

bool LayoutManager::is_point_in_panel(const ImVec2& point, const LayoutPanel& panel) const {
    ImRect bounds(panel.position, panel.position + panel.size);
    return bounds.Contains(point);
}

// ═══════════════════════════════════════════════════════════════════════════
// LayoutPresets Implementation
// ═══════════════════════════════════════════════════════════════════════════

void LayoutPresets::register_default_presets(LayoutManager& manager) {
    // Add default panels
    manager.add_panel(create_sidebar_panel());
    manager.add_panel(create_right_panel());
    manager.add_panel(create_top_ribbon());
    manager.add_panel(create_bottom_status());
    manager.add_panel(create_main_viewport());

    // Save default preset
    manager.save_layout_preset("default");
}

LayoutPanel LayoutPresets::create_sidebar_panel() {
    LayoutPanel panel;
    panel.id = "left_sidebar";
    panel.title = "Sidebar";
    panel.type = PanelType::LEFT_SIDEBAR;
    panel.visible = true;
    panel.resizable = true;
    panel.movable = false;
    panel.dockable = false;
    panel.constraints.min_size = ImVec2(150, 200);
    panel.constraints.max_size = ImVec2(400, FLT_MAX);
    return panel;
}

LayoutPanel LayoutPresets::create_right_panel() {
    LayoutPanel panel;
    panel.id = "right_panel";
    panel.title = "Properties";
    panel.type = PanelType::RIGHT_PANEL;
    panel.visible = true;
    panel.resizable = true;
    panel.movable = false;
    panel.dockable = false;
    panel.constraints.min_size = ImVec2(200, 200);
    panel.constraints.max_size = ImVec2(500, FLT_MAX);
    return panel;
}

LayoutPanel LayoutPresets::create_top_ribbon() {
    LayoutPanel panel;
    panel.id = "top_ribbon";
    panel.title = "Ribbon";
    panel.type = PanelType::TOP_RIBBON;
    panel.visible = true;
    panel.resizable = false;
    panel.movable = false;
    panel.dockable = false;
    panel.constraints.min_size = ImVec2(400, 60);
    panel.constraints.max_size = ImVec2(FLT_MAX, 120);
    return panel;
}

LayoutPanel LayoutPresets::create_bottom_status() {
    LayoutPanel panel;
    panel.id = "bottom_status";
    panel.title = "Status";
    panel.type = PanelType::BOTTOM_STATUS;
    panel.visible = true;
    panel.resizable = false;
    panel.movable = false;
    panel.dockable = false;
    panel.constraints.min_size = ImVec2(400, 20);
    panel.constraints.max_size = ImVec2(FLT_MAX, 40);
    return panel;
}

LayoutPanel LayoutPresets::create_main_viewport() {
    LayoutPanel panel;
    panel.id = "main_viewport";
    panel.title = "3D Viewport";
    panel.type = PanelType::MAIN_VIEWPORT;
    panel.visible = true;
    panel.resizable = true;
    panel.movable = false;
    panel.dockable = false;
    panel.constraints.min_size = ImVec2(300, 300);
    return panel;
}

LayoutPanel LayoutPresets::create_floating_metrics() {
    LayoutPanel panel;
    panel.id = "floating_metrics";
    panel.title = "Metrics";
    panel.type = PanelType::FLOATING;
    panel.visible = false;  // Hidden by default
    panel.resizable = true;
    panel.movable = true;
    panel.dockable = true;
    panel.constraints.min_size = ImVec2(200, 150);
    panel.constraints.max_size = ImVec2(400, 300);
    return panel;
}

LayoutPanel LayoutPresets::create_settings_dialog() {
    LayoutPanel panel;
    panel.id = "settings_dialog";
    panel.title = "Settings";
    panel.type = PanelType::FLOATING;
    panel.visible = false;  // Hidden by default
    panel.resizable = true;
    panel.movable = true;
    panel.dockable = true;
    panel.constraints.min_size = ImVec2(400, 300);
    panel.constraints.max_size = ImVec2(800, 600);
    return panel;
}

// ═══════════════════════════════════════════════════════════════════════════
// LayoutUtils Implementation
// ═══════════════════════════════════════════════════════════════════════════

ImVec2 LayoutUtils::calculate_anchor_position(AnchorPosition anchor, const ImRect& bounds) {
    switch (anchor) {
        case AnchorPosition::TOP_LEFT: return bounds.Min;
        case AnchorPosition::TOP_CENTER: return ImVec2(bounds.GetCenter().x, bounds.Min.y);
        case AnchorPosition::TOP_RIGHT: return ImVec2(bounds.Max.x, bounds.Min.y);
        case AnchorPosition::MIDDLE_LEFT: return ImVec2(bounds.Min.x, bounds.GetCenter().y);
        case AnchorPosition::MIDDLE_CENTER: return bounds.GetCenter();
        case AnchorPosition::MIDDLE_RIGHT: return ImVec2(bounds.Max.x, bounds.GetCenter().y);
        case AnchorPosition::BOTTOM_LEFT: return ImVec2(bounds.Min.x, bounds.Max.y);
        case AnchorPosition::BOTTOM_CENTER: return ImVec2(bounds.GetCenter().x, bounds.Max.y);
        case AnchorPosition::BOTTOM_RIGHT: return bounds.Max;
        default: return bounds.GetCenter();
    }
}

ImVec2 LayoutUtils::calculate_centered_size(const ImVec2& content_size, const ImRect& bounds) {
    float scale_x = bounds.GetWidth() / content_size.x;
    float scale_y = bounds.GetHeight() / content_size.y;
    float scale = std::min(scale_x, scale_y);
    return ImVec2(content_size.x * scale, content_size.y * scale);
}

ImRect LayoutUtils::inflate_rect(const ImRect& rect, float padding) {
    return ImRect(
        rect.Min.x - padding,
        rect.Min.y - padding,
        rect.Max.x + padding,
        rect.Max.y + padding
    );
}

ImRect LayoutUtils::deflate_rect(const ImRect& rect, float padding) {
    return inflate_rect(rect, -padding);
}

ImVec2 LayoutUtils::snap_to_grid(const ImVec2& position, float grid_size) {
    return ImVec2(
        std::round(position.x / grid_size) * grid_size,
        std::round(position.y / grid_size) * grid_size
    );
}

ImVec2 LayoutUtils::align_to_pixels(const ImVec2& position) {
    return ImVec2(std::round(position.x), std::round(position.y));
}

ImVec2 LayoutUtils::calculate_grid_position(int col, int row, float cell_width, float cell_height,
                                           const ImVec2& offset) {
    return ImVec2(
        offset.x + col * cell_width,
        offset.y + row * cell_height
    );
}

float LayoutUtils::calculate_aspect_ratio(const ImVec2& size) {
    return (size.y > 0) ? size.x / size.y : 1.0f;
}

ImVec2 LayoutUtils::maintain_aspect_ratio(const ImVec2& current_size, float target_aspect_ratio) {
    float current_ratio = current_size.x / current_size.y;
    if (current_ratio > target_aspect_ratio) {
        return ImVec2(current_size.y * target_aspect_ratio, current_size.y);
    } else {
        return ImVec2(current_size.x, current_size.x / target_aspect_ratio);
    }
}

ImVec2 LayoutUtils::fit_within_bounds(const ImVec2& size, const ImRect& bounds, bool maintain_aspect) {
    ImVec2 fitted_size = size;

    if (maintain_aspect) {
        float scale_x = bounds.GetWidth() / size.x;
        float scale_y = bounds.GetHeight() / size.y;
        float scale = std::min(scale_x, scale_y);
        fitted_size = ImVec2(size.x * scale, size.y * scale);
    } else {
        fitted_size.x = std::min(size.x, bounds.GetWidth());
        fitted_size.y = std::min(size.y, bounds.GetHeight());
    }

    return fitted_size;
}

ImVec2 LayoutUtils::lerp_position(const ImVec2& start, const ImVec2& end, float t) {
    return ImVec2(
        start.x + (end.x - start.x) * t,
        start.y + (end.y - start.y) * t
    );
}

ImVec2 LayoutUtils::lerp_size(const ImVec2& start, const ImVec2& end, float t) {
    return lerp_position(start, end, t);
}

float LayoutUtils::ease_in_out(float t) {
    return t * t * (3.0f - 2.0f * t);
}

LayoutConfig::Mode LayoutUtils::get_responsive_mode_for_size(const ImVec2& window_size,
                                                            float small_breakpoint, float medium_breakpoint) {
    float area = window_size.x * window_size.y;
    float width = std::max(window_size.x, window_size.y);

    if (width <= small_breakpoint) {
        return LayoutConfig::Mode::COMPACT;
    } else if (width <= medium_breakpoint) {
        return LayoutConfig::Mode::DEFAULT;
    } else {
        return LayoutConfig::Mode::DEFAULT;  // Could be FULLSCREEN for very large screens
    }
}

ImVec2 LayoutUtils::calculate_responsive_panel_size(const ImVec2& window_size, float width_ratio) {
    return ImVec2(window_size.x * width_ratio, window_size.y);
}

ImVec2 LayoutUtils::ImVec4_to_size(const ImVec4& vec) {
    return ImVec2(vec.x, vec.y);
}

ImVec4 LayoutUtils::size_to_ImVec4(const ImVec2& size) {
    return ImVec4(size.x, size.y, 0, 0);
}

ImRect LayoutUtils::rect_from_position_size(const ImVec2& pos, const ImVec2& size) {
    return ImRect(pos, pos + size);
}

// ═══════════════════════════════════════════════════════════════════════════
// Global Instance
// ═══════════════════════════════════════════════════════════════════════════

LayoutManager& get_layout_manager() {
    static LayoutManager instance;
    return instance;
}

} // namespace professional
} // namespace gui
} // namespace turbo_snail