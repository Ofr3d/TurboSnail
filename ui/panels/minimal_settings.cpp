#include "minimal_settings.hpp"
#include "imgui.h"
#include <algorithm>
#include <sstream>

namespace turbo_snail {
namespace gui {

MinimalSettingsManager::MinimalSettingsManager(turbo_snail::config::PrintConfig& config)
    : config_(config) {
    initialize_settings_structure();
}

void MinimalSettingsManager::initialize_settings_structure() {
    main_sections_.clear();
    
    // ═══════════════════════════════════════════════════════════
    // QUALITY SECTION - Core print quality settings
    // ═══════════════════════════════════════════════════════════
    auto quality_section = std::make_unique<SettingGroup>("quality", "🎯 QUALITY", "🎯");
    quality_section->default_expanded = true;
    quality_section->expanded = true;
    
    // Layer settings
    auto layer_group = std::make_unique<SettingGroup>("layer_settings", "Layer Settings");
    layer_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    layer_group->add_setting(create_float_setting("layer_height", "Layer Height", 
        reinterpret_cast<float*>(&config_.layer_height), 0.05f, 0.4f, "mm", "%.2f"));
    layer_group->add_setting(create_float_setting("first_layer_height", "First Layer Height", 
        reinterpret_cast<float*>(&config_.first_layer_height), 0.1f, 0.5f, "mm", "%.2f"));
    layer_group->add_setting(create_float_setting("line_width", "Line Width", 
        reinterpret_cast<float*>(&config_.line_width), 0.2f, 0.8f, "mm", "%.2f"));
    layer_group->add_setting(create_float_setting("nozzle_diameter", "Nozzle Diameter", 
        reinterpret_cast<float*>(&config_.nozzle_diameter), 0.2f, 1.2f, "mm", "%.2f"));
    quality_section->add_subgroup(std::move(layer_group));
    
    // Wall settings
    auto wall_group = std::make_unique<SettingGroup>("wall_settings", "Wall Settings");
    wall_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    wall_group->add_setting(create_int_setting("perimeter_count", "Perimeter Count", 
        &config_.perimeter_count, 1, 10));
    wall_group->add_setting(create_float_setting("perimeter_overlap", "Perimeter Overlap", 
        reinterpret_cast<float*>(&config_.perimeter_overlap), 0.0f, 0.5f, "mm", "%.2f"));
    wall_group->add_setting(create_bool_setting("external_perimeters_first", "External Perimeters First", 
        &config_.external_perimeters_first));
    quality_section->add_subgroup(std::move(wall_group));
    
    // Surface quality
    auto surface_group = std::make_unique<SettingGroup>("surface_settings", "Surface Quality");
    surface_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    surface_group->add_setting(create_float_setting("resolution", "Resolution", 
        reinterpret_cast<float*>(&config_.resolution), 0.001f, 0.1f, "mm", "%.3f"));
    surface_group->add_setting(create_bool_setting("adaptive_layer_heights", "Adaptive Layer Heights", 
        &config_.adaptive_layer_heights));
    
    // Seam position combo
    static int seam_position = 2; // Back
    auto seam_setting = create_combo_setting("seam_position", "Seam Position", &seam_position,
        {"Nearest", "Aligned", "Back", "Random"});
    surface_group->add_setting(std::move(seam_setting));
    quality_section->add_subgroup(std::move(surface_group));
    
    main_sections_.push_back(std::move(quality_section));
    
    // ─────────────────────────────────────────────────────────────
    // SPEED SECTION - All speed and motion settings  
    // ─────────────────────────────────────────────────────────────
    auto speed_section = std::make_unique<SettingGroup>("speed", "🏃 SPEED", "🏃");
    
    // Print speeds
    auto print_speed_group = std::make_unique<SettingGroup>("print_speeds", "Print Speeds");
    print_speed_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    print_speed_group->add_setting(create_float_setting("print_speed", "Default Print Speed", 
        reinterpret_cast<float*>(&config_.print_speed), 5.0f, 200.0f, "mm/s", "%.0f"));
    print_speed_group->add_setting(create_float_setting("outer_perimeter_speed", "Outer Perimeter Speed", 
        reinterpret_cast<float*>(&config_.outer_perimeter_speed), 5.0f, 150.0f, "mm/s", "%.0f"));
    print_speed_group->add_setting(create_float_setting("inner_perimeter_speed", "Inner Perimeter Speed", 
        reinterpret_cast<float*>(&config_.inner_perimeter_speed), 5.0f, 200.0f, "mm/s", "%.0f"));
    print_speed_group->add_setting(create_float_setting("infill_speed", "Infill Speed", 
        reinterpret_cast<float*>(&config_.infill_speed), 10.0f, 200.0f, "mm/s", "%.0f"));
    print_speed_group->add_setting(create_float_setting("solid_infill_speed", "Solid Infill Speed", 
        reinterpret_cast<float*>(&config_.solid_infill_speed), 10.0f, 150.0f, "mm/s", "%.0f"));
    speed_section->add_subgroup(std::move(print_speed_group));
    
    // Travel and first layer speeds
    auto travel_speed_group = std::make_unique<SettingGroup>("travel_speeds", "Travel & First Layer");
    travel_speed_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    travel_speed_group->add_setting(create_float_setting("travel_speed", "Travel Speed", 
        reinterpret_cast<float*>(&config_.travel_speed), 50.0f, 300.0f, "mm/s", "%.0f"));
    travel_speed_group->add_setting(create_float_setting("first_layer_speed", "First Layer Speed", 
        reinterpret_cast<float*>(&config_.first_layer_speed), 5.0f, 50.0f, "mm/s", "%.0f"));
    travel_speed_group->add_setting(create_float_setting("z_hop_speed", "Z-Hop Speed", 
        reinterpret_cast<float*>(&config_.z_hop_speed), 1.0f, 20.0f, "mm/s", "%.1f"));
    speed_section->add_subgroup(std::move(travel_speed_group));
    
    // Special feature speeds
    auto special_speed_group = std::make_unique<SettingGroup>("special_speeds", "Special Features");
    special_speed_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    special_speed_group->add_setting(create_float_setting("bridge_speed", "Bridge Speed", 
        reinterpret_cast<float*>(&config_.bridge_speed), 5.0f, 60.0f, "mm/s", "%.0f"));
    special_speed_group->add_setting(create_float_setting("gap_fill_speed", "Gap Fill Speed", 
        reinterpret_cast<float*>(&config_.gap_fill_speed), 5.0f, 50.0f, "mm/s", "%.0f"));
    special_speed_group->add_setting(create_float_setting("top_surface_speed", "Top Surface Speed", 
        reinterpret_cast<float*>(&config_.top_surface_speed), 10.0f, 100.0f, "mm/s", "%.0f"));
    speed_section->add_subgroup(std::move(special_speed_group));
    
    // Acceleration settings
    auto accel_group = std::make_unique<SettingGroup>("acceleration", "Acceleration");
    accel_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    accel_group->add_setting(create_float_setting("max_acceleration", "Max Acceleration", 
        reinterpret_cast<float*>(&config_.max_acceleration), 100.0f, 5000.0f, "mm/s²", "%.0f"));
    accel_group->add_setting(create_float_setting("max_acceleration_x", "Max Acceleration X", 
        reinterpret_cast<float*>(&config_.max_acceleration_x), 100.0f, 5000.0f, "mm/s²", "%.0f"));
    accel_group->add_setting(create_float_setting("max_acceleration_y", "Max Acceleration Y", 
        reinterpret_cast<float*>(&config_.max_acceleration_y), 100.0f, 5000.0f, "mm/s²", "%.0f"));
    accel_group->add_setting(create_float_setting("max_acceleration_z", "Max Acceleration Z", 
        reinterpret_cast<float*>(&config_.max_acceleration_z), 50.0f, 500.0f, "mm/s²", "%.0f"));
    speed_section->add_subgroup(std::move(accel_group));
    
    main_sections_.push_back(std::move(speed_section));
    
    // ─────────────────────────────────────────────────────────────
    // PLATE SECTION - Bed adhesion settings (CRITICAL NEW SECTION)
    // ─────────────────────────────────────────────────────────────
    auto plate_section = std::make_unique<SettingGroup>("plate", "🛏️ PLATE", "🛏️");
    plate_section->default_expanded = true;
    plate_section->expanded = true;
    
    // Bed adhesion type
    auto adhesion_group = std::make_unique<SettingGroup>("bed_adhesion", "Bed Adhesion");
    adhesion_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    
    // Bed adhesion type combo
    static int adhesion_type = 1; // Skirt (default)
    auto adhesion_type_setting = create_combo_setting("bed_adhesion_type", "Adhesion Type", &adhesion_type,
        {"None", "Skirt", "Brim", "Raft"});
    adhesion_group->add_setting(std::move(adhesion_type_setting));
    plate_section->add_subgroup(std::move(adhesion_group));
    
    // Skirt settings
    auto skirt_group = std::make_unique<SettingGroup>("skirt_settings", "Skirt Settings");
    skirt_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    skirt_group->add_setting(create_int_setting("skirt_line_count", "Skirt Line Count", 
        &config_.skirt_line_count, 1, 10));
    skirt_group->add_setting(create_float_setting("skirt_distance", "Skirt Distance", 
        reinterpret_cast<float*>(&config_.skirt_distance), 3.0f, 20.0f, "mm", "%.1f"));
    skirt_group->add_setting(create_int_setting("skirt_height", "Skirt Height", 
        &config_.skirt_height, 1, 10));
    plate_section->add_subgroup(std::move(skirt_group));
    
    // Brim settings
    auto brim_group = std::make_unique<SettingGroup>("brim_settings", "Brim Settings");
    brim_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    brim_group->add_setting(create_float_setting("brim_width", "Brim Width", 
        reinterpret_cast<float*>(&config_.brim_width), 2.0f, 20.0f, "mm", "%.1f"));
    brim_group->add_setting(create_int_setting("brim_line_count", "Brim Line Count", 
        &config_.brim_line_count, 3, 50));
    brim_group->add_setting(create_bool_setting("brim_only_on_outside", "Outside Brim Only", 
        &config_.brim_only_on_outside));
    plate_section->add_subgroup(std::move(brim_group));
    
    // Raft settings
    auto raft_group = std::make_unique<SettingGroup>("raft_settings", "Raft Settings");
    raft_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    raft_group->add_setting(create_int_setting("raft_layers", "Raft Layers", 
        &config_.raft_layers, 2, 5));
    raft_group->add_setting(create_float_setting("raft_contact_z_distance", "Raft Z Distance", 
        reinterpret_cast<float*>(&config_.raft_contact_z_distance), 0.1f, 0.5f, "mm", "%.2f"));
    raft_group->add_setting(create_float_setting("raft_expansion", "Raft Expansion", 
        reinterpret_cast<float*>(&config_.raft_expansion), 1.0f, 5.0f, "mm", "%.1f"));
    plate_section->add_subgroup(std::move(raft_group));
    
    main_sections_.push_back(std::move(plate_section));
    
    // ─────────────────────────────────────────────────────────────
    // SUPPORT SECTION - Enhanced support structure settings
    // ─────────────────────────────────────────────────────────────
    auto support_section = std::make_unique<SettingGroup>("support", "🌲 SUPPORT", "🌲");
    
    // Basic support settings
    auto basic_support_group = std::make_unique<SettingGroup>("basic_support", "Support Generation");
    basic_support_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    basic_support_group->add_setting(create_bool_setting("enable_support", "Enable Support", 
        &config_.enable_support));
    basic_support_group->add_setting(create_float_setting("support_overhang_threshold", "Overhang Threshold", 
        reinterpret_cast<float*>(&config_.support_overhang_threshold), 10.0f, 89.0f, "°", "%.0f"));
    basic_support_group->add_setting(create_float_setting("support_density", "Support Density", 
        reinterpret_cast<float*>(&config_.support_density), 0.05f, 0.95f, "%", "%.0f"));
    
    // Support type combo - ENHANCED OPTIONS
    static int support_type = 1; // Tree Auto (enhanced default)
    auto support_type_setting = create_combo_setting("support_type", "Support Type", &support_type,
        {"Normal", "Tree (Auto)", "Tree (Slim)", "Organic", "Hybrid"});
    basic_support_group->add_setting(std::move(support_type_setting));
    support_section->add_subgroup(std::move(basic_support_group));
    
    // Support interface - ENHANCED WITH COMMERCIAL FEATURES
    auto interface_group = std::make_unique<SettingGroup>("support_interface", "Support Interface");
    interface_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    interface_group->add_setting(create_bool_setting("enable_support_interface", "Enable Support Interface", 
        &config_.enable_support_interface));
    interface_group->add_setting(create_int_setting("support_interface_layers", "Interface Layers", 
        &config_.support_interface_layers, 1, 5));
    interface_group->add_setting(create_float_setting("support_interface_density", "Interface Density", 
        reinterpret_cast<float*>(&config_.support_interface_density), 0.5f, 1.0f, "%", "%.0f"));
    
    // Support interface pattern combo - ENHANCED OPTIONS
    static int interface_pattern = 3; // Concentric (better quality)
    auto interface_pattern_setting = create_combo_setting("interface_pattern", "Interface Pattern", &interface_pattern,
        {"Grid", "Lines", "Zigzag", "Concentric"});
    interface_group->add_setting(std::move(interface_pattern_setting));
    support_section->add_subgroup(std::move(interface_group));
    
    // Support spacing and gaps - NEW PRECISION SECTION
    auto spacing_group = std::make_unique<SettingGroup>("support_spacing", "Support Spacing");
    spacing_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    spacing_group->add_setting(create_float_setting("support_xy_distance", "XY Distance", 
        reinterpret_cast<float*>(&config_.support_xy_distance), 0.3f, 2.0f, "mm", "%.2f"));
    spacing_group->add_setting(create_float_setting("support_z_distance", "Z Distance", 
        reinterpret_cast<float*>(&config_.support_z_distance), 0.1f, 0.4f, "mm", "%.2f"));
    spacing_group->add_setting(create_float_setting("support_top_z_distance", "Top Z Distance", 
        reinterpret_cast<float*>(&config_.support_top_z_distance), 0.1f, 0.4f, "mm", "%.2f"));
    support_section->add_subgroup(std::move(spacing_group));
    
    // Tree support specific - NEW ADVANCED SECTION
    auto tree_group = std::make_unique<SettingGroup>("tree_support", "Tree Support Advanced");
    tree_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    tree_group->add_setting(create_float_setting("tree_support_branch_angle", "Branch Angle", 
        reinterpret_cast<float*>(&config_.tree_support_branch_angle), 20.0f, 60.0f, "°", "%.0f"));
    tree_group->add_setting(create_float_setting("tree_support_branch_diameter", "Branch Diameter", 
        reinterpret_cast<float*>(&config_.tree_support_branch_diameter), 1.0f, 5.0f, "mm", "%.1f"));
    tree_group->add_setting(create_bool_setting("tree_support_adaptive_layers", "Adaptive Tree Layers", 
        &config_.tree_support_adaptive_layers));
    support_section->add_subgroup(std::move(tree_group));
    
    main_sections_.push_back(std::move(support_section));
    
    // ─────────────────────────────────────────────────────────────
    // ADVANCED SECTION - Advanced and experimental features
    // ─────────────────────────────────────────────────────────────
    auto advanced_section = std::make_unique<SettingGroup>("advanced", "⚙️ ADVANCED", "⚙️");
    
    // Temperature settings
    auto temp_group = std::make_unique<SettingGroup>("temperatures", "Temperature");
    temp_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    temp_group->add_setting(create_float_setting("nozzle_temperature", "Nozzle Temperature", 
        reinterpret_cast<float*>(&config_.nozzle_temperature), 150.0f, 350.0f, "°C", "%.0f"));
    temp_group->add_setting(create_float_setting("bed_temperature", "Bed Temperature", 
        reinterpret_cast<float*>(&config_.bed_temperature), 0.0f, 150.0f, "°C", "%.0f"));
    temp_group->add_setting(create_float_setting("chamber_temperature", "Chamber Temperature", 
        reinterpret_cast<float*>(&config_.chamber_temperature), 0.0f, 100.0f, "°C", "%.0f"));
    advanced_section->add_subgroup(std::move(temp_group));
    
    // Infill settings
    auto infill_group = std::make_unique<SettingGroup>("infill_settings", "Infill");
    infill_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    infill_group->add_setting(create_float_setting("infill_density", "Infill Density", 
        reinterpret_cast<float*>(&config_.infill_density), 0.0f, 1.0f, "%", "%.0f"));
    
    // Infill pattern combo
    static int infill_pattern = 0; // Grid (matches config_.infill_pattern)
    auto infill_pattern_setting = create_combo_setting("infill_pattern", "Infill Pattern", &infill_pattern,
        {"Grid", "Gyroid", "Triangular", "Cubic", "Honeycomb", "3D Honeycomb", "Hilbert Curve"});
    infill_group->add_setting(std::move(infill_pattern_setting));
    
    infill_group->add_setting(create_float_setting("infill_overlap", "Infill Overlap", 
        reinterpret_cast<float*>(&config_.infill_overlap), 0.0f, 0.5f, "mm", "%.2f"));
    advanced_section->add_subgroup(std::move(infill_group));
    
    // Cooling settings - ENHANCED FOR COMMERCIAL QUALITY
    auto cooling_group = std::make_unique<SettingGroup>("cooling", "Cooling");
    cooling_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    cooling_group->add_setting(create_bool_setting("enable_cooling", "Enable Cooling", 
        &config_.enable_cooling));
    cooling_group->add_setting(create_float_setting("fan_speed", "Fan Speed", 
        reinterpret_cast<float*>(&config_.fan_speed), 0.0f, 100.0f, "%", "%.0f"));
    cooling_group->add_setting(create_float_setting("max_fan_speed", "Max Fan Speed", 
        reinterpret_cast<float*>(&config_.max_fan_speed), 50.0f, 100.0f, "%", "%.0f"));
    cooling_group->add_setting(create_float_setting("min_fan_speed", "Min Fan Speed", 
        reinterpret_cast<float*>(&config_.min_fan_speed), 0.0f, 50.0f, "%", "%.0f"));
    cooling_group->add_setting(create_int_setting("cooling_start_layer", "Cooling Start Layer", 
        &config_.cooling_start_layer, 1, 20));
    advanced_section->add_subgroup(std::move(cooling_group));
    
    // Advanced cooling curves - NEW PROFESSIONAL SECTION
    auto advanced_cooling_group = std::make_unique<SettingGroup>("advanced_cooling", "Advanced Cooling");
    advanced_cooling_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    advanced_cooling_group->add_setting(create_bool_setting("enable_auto_cooling", "Auto Cooling", 
        &config_.enable_auto_cooling));
    advanced_cooling_group->add_setting(create_float_setting("bridge_fan_speed", "Bridge Fan Speed", 
        reinterpret_cast<float*>(&config_.bridge_fan_speed), 50.0f, 100.0f, "%", "%.0f"));
    advanced_cooling_group->add_setting(create_float_setting("overhang_fan_speed", "Overhang Fan Speed", 
        reinterpret_cast<float*>(&config_.overhang_fan_speed), 50.0f, 100.0f, "%", "%.0f"));
    advanced_cooling_group->add_setting(create_float_setting("top_surface_fan_speed", "Top Surface Fan Speed", 
        reinterpret_cast<float*>(&config_.top_surface_fan_speed), 50.0f, 100.0f, "%", "%.0f"));
    advanced_cooling_group->add_setting(create_float_setting("min_layer_time", "Min Layer Time", 
        reinterpret_cast<float*>(&config_.min_layer_time), 5.0f, 60.0f, "s", "%.0f"));
    advanced_section->add_subgroup(std::move(advanced_cooling_group));
    
    // Retraction settings
    auto retraction_group = std::make_unique<SettingGroup>("retraction", "Retraction");
    retraction_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    retraction_group->add_setting(create_float_setting("retraction_distance", "Retraction Distance", 
        reinterpret_cast<float*>(&config_.retraction_distance), 0.0f, 10.0f, "mm", "%.2f"));
    retraction_group->add_setting(create_float_setting("retraction_speed", "Retraction Speed", 
        reinterpret_cast<float*>(&config_.retraction_speed), 10.0f, 100.0f, "mm/s", "%.0f"));
    retraction_group->add_setting(create_float_setting("retraction_lift", "Retraction Lift", 
        reinterpret_cast<float*>(&config_.retraction_lift), 0.0f, 2.0f, "mm", "%.2f"));
    advanced_section->add_subgroup(std::move(retraction_group));
    
    // AI and optimization features
    auto ai_group = std::make_unique<SettingGroup>("ai_optimization", "AI Optimization");
    ai_group->add_setting(create_divider(DividerType::SUB_CATEGORY));
    ai_group->add_setting(create_bool_setting("enable_ai_optimization", "Enable AI Optimization", 
        &config_.enable_ai_optimization));
    ai_group->add_setting(create_bool_setting("enable_smart_width_distribution", "Smart Width Distribution", 
        &config_.enable_smart_width_distribution));
    ai_group->add_setting(create_bool_setting("enable_intelligent_toolpath", "Intelligent Toolpath", 
        &config_.enable_intelligent_toolpath));
    ai_group->add_setting(create_bool_setting("enable_critical_zone_enhancement", "Critical Zone Enhancement", 
        &config_.enable_critical_zone_enhancement));
    advanced_section->add_subgroup(std::move(ai_group));
    
    main_sections_.push_back(std::move(advanced_section));
}

void MinimalSettingsManager::render_settings_panel() {
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 3.0f));
    
    // Search/filter box
    static char search_buffer[256] = "";
    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::InputText("🔍 Search Settings", search_buffer, sizeof(search_buffer))) {
        set_search_filter(std::string(search_buffer));
    }
    
    ImGui::Separator();
    ImGui::Spacing();
    
    // Render all main sections
    for (auto& section : main_sections_) {
        render_setting_group(*section, 0);
        ImGui::Spacing();
    }
    
    ImGui::PopStyleVar(2);
}

void MinimalSettingsManager::render_setting_group(SettingGroup& group, int depth) {
    // Apply indentation for nested groups
    float indent = get_indent_for_depth(depth);
    if (indent > 0) {
        ImGui::Indent(indent);
    }
    
    // Render group header
    bool is_main_section = (depth == 0);
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_None;
    
    if (is_main_section) {
        flags |= ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed;
        render_divider(DividerType::MAJOR_SECTION);
    } else {
        flags |= ImGuiTreeNodeFlags_DefaultOpen;
        render_divider(DividerType::SUB_CATEGORY);
    }
    
    // Use CollapsingHeader for clean minimal look
    std::string header_text = group.icon.empty() ? group.display_name : 
                             group.icon + " " + group.display_name;
    
    bool expanded = ImGui::CollapsingHeader(header_text.c_str(), 
                                          group.default_expanded ? ImGuiTreeNodeFlags_DefaultOpen : 0);
    
    if (expanded) {
        // Render all settings in this group
        for (auto& setting : group.settings) {
            if (is_setting_visible(*setting)) {
                render_setting(*setting);
            }
        }
        
        // Render all subgroups
        for (auto& subgroup : group.subgroups) {
            render_setting_group(*subgroup, depth + 1);
        }
    }
    
    // Remove indentation
    if (indent > 0) {
        ImGui::Unindent(indent);
    }
}

void MinimalSettingsManager::render_setting(Setting& setting) {
    if (!setting.visible || !setting.enabled) {
        return;
    }
    
    switch (setting.type) {
        case SettingType::FLOAT:
            render_float_setting(setting);
            break;
        case SettingType::INT:
            render_int_setting(setting);
            break;
        case SettingType::BOOL:
            render_bool_setting(setting);
            break;
        case SettingType::COMBO:
            render_combo_setting(setting);
            break;
        case SettingType::SECTION_HEADER:
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.8f, 1.0f), "%s", setting.display_name.c_str());
            break;
        case SettingType::DIVIDER:
            // Dividers are handled in render_divider function
            break;
        default:
            break;
    }
}

void MinimalSettingsManager::render_float_setting(Setting& setting) {
    ImGui::SetNextItemWidth(setting_value_width_);
    
    float value = setting.get_float ? setting.get_float() : 0.0f;
    std::string label = "##" + setting.id;
    
    if (ImGui::SliderFloat(label.c_str(), &value, setting.min_float, setting.max_float, 
                          (setting.format + setting.unit).c_str())) {
        if (setting.set_float) {
            setting.set_float(value);
        }
    }
    
    // Show setting name as clickable text button
    ImGui::SameLine();
    ImGui::SetCursorPosX(setting_value_width_ + 20.0f);
    if (ImGui::Button(setting.display_name.c_str(), ImVec2(setting_label_width_, 0))) {
        // Optional: Focus the slider or show detailed help
    }
    
    if (!setting.description.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", setting.description.c_str());
    }
}

void MinimalSettingsManager::render_int_setting(Setting& setting) {
    ImGui::SetNextItemWidth(setting_value_width_);
    
    int value = setting.get_int ? setting.get_int() : 0;
    std::string label = "##" + setting.id;
    
    if (ImGui::SliderInt(label.c_str(), &value, setting.min_int, setting.max_int)) {
        if (setting.set_int) {
            setting.set_int(value);
        }
    }
    
    // Show setting name as clickable text button
    ImGui::SameLine();
    ImGui::SetCursorPosX(setting_value_width_ + 20.0f);
    if (ImGui::Button(setting.display_name.c_str(), ImVec2(setting_label_width_, 0))) {
        // Optional: Focus the slider or show detailed help
    }
    
    if (!setting.description.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", setting.description.c_str());
    }
}

void MinimalSettingsManager::render_bool_setting(Setting& setting) {
    bool value = setting.get_bool ? setting.get_bool() : false;
    std::string label = "##" + setting.id;
    
    if (ImGui::Checkbox(label.c_str(), &value)) {
        if (setting.set_bool) {
            setting.set_bool(value);
        }
    }
    
    // Show setting name as clickable text button
    ImGui::SameLine();
    if (ImGui::Button(setting.display_name.c_str(), ImVec2(setting_label_width_ + setting_value_width_, 0))) {
        // Toggle the boolean value
        if (setting.set_bool) {
            setting.set_bool(!value);
        }
    }
    
    if (!setting.description.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", setting.description.c_str());
    }
}

void MinimalSettingsManager::render_combo_setting(Setting& setting) {
    ImGui::SetNextItemWidth(setting_value_width_);
    
    int current_item = setting.get_int ? setting.get_int() : 0;
    std::string label = "##" + setting.id;
    
    // Create array of c_str pointers for ImGui::Combo
    std::vector<const char*> items;
    for (const auto& option : setting.combo_options) {
        items.push_back(option.c_str());
    }
    
    if (ImGui::Combo(label.c_str(), &current_item, items.data(), static_cast<int>(items.size()))) {
        if (setting.set_int) {
            setting.set_int(current_item);
        }
        // Also update string value if available
        if (setting.set_string && current_item < setting.combo_options.size()) {
            setting.set_string(setting.combo_options[current_item]);
        }
    }
    
    // Show setting name as clickable text button
    ImGui::SameLine();
    ImGui::SetCursorPosX(setting_value_width_ + 20.0f);
    if (ImGui::Button(setting.display_name.c_str(), ImVec2(setting_label_width_, 0))) {
        // Optional: Focus the combo or show detailed help
    }
    
    if (!setting.description.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", setting.description.c_str());
    }
}

void MinimalSettingsManager::render_divider(DividerType type, const std::string& text) {
    std::string divider_str = get_divider_string(type);
    
    if (!text.empty()) {
        // Center text in divider
        std::string full_text = divider_str + " " + text + " " + divider_str;
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "%s", full_text.c_str());
    } else {
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "%s", divider_str.c_str());
    }
}

std::string MinimalSettingsManager::get_divider_string(DividerType type) {
    switch (type) {
        case DividerType::MAJOR_SECTION:
            return "═══════════════════════════════";
        case DividerType::MAIN_CATEGORY:
            return "───────────────────────────────";
        case DividerType::SUB_CATEGORY:
            return "─────────────";
        case DividerType::GROUP_SEPARATOR:
            return "───────";
        default:
            return "───────";
    }
}

float MinimalSettingsManager::get_indent_for_depth(int depth) {
    return static_cast<float>(depth) * 20.0f;
}

// Setting creation helpers implementation
std::unique_ptr<Setting> MinimalSettingsManager::create_float_setting(
    const std::string& id, const std::string& name, float* value_ptr,
    float min_val, float max_val, const std::string& unit, const std::string& format) {
    
    auto setting = std::make_unique<Setting>(id, name, SettingType::FLOAT);
    setting->get_float = [value_ptr]() { return *value_ptr; };
    setting->set_float = [value_ptr](float val) { *value_ptr = val; };
    setting->min_float = min_val;
    setting->max_float = max_val;
    setting->unit = unit;
    setting->format = format;
    return setting;
}

std::unique_ptr<Setting> MinimalSettingsManager::create_int_setting(
    const std::string& id, const std::string& name, int* value_ptr,
    int min_val, int max_val) {
    
    auto setting = std::make_unique<Setting>(id, name, SettingType::INT);
    setting->get_int = [value_ptr]() { return *value_ptr; };
    setting->set_int = [value_ptr](int val) { *value_ptr = val; };
    setting->min_int = min_val;
    setting->max_int = max_val;
    return setting;
}

std::unique_ptr<Setting> MinimalSettingsManager::create_bool_setting(
    const std::string& id, const std::string& name, bool* value_ptr) {
    
    auto setting = std::make_unique<Setting>(id, name, SettingType::BOOL);
    setting->get_bool = [value_ptr]() { return *value_ptr; };
    setting->set_bool = [value_ptr](bool val) { *value_ptr = val; };
    return setting;
}

std::unique_ptr<Setting> MinimalSettingsManager::create_combo_setting(
    const std::string& id, const std::string& name, int* value_ptr,
    const std::vector<std::string>& options) {
    
    auto setting = std::make_unique<Setting>(id, name, SettingType::COMBO);
    setting->get_int = [value_ptr]() { return *value_ptr; };
    setting->set_int = [value_ptr](int val) { *value_ptr = val; };
    setting->combo_options = options;
    return setting;
}

std::unique_ptr<Setting> MinimalSettingsManager::create_divider(DividerType type) {
    auto setting = std::make_unique<Setting>("divider", "", SettingType::DIVIDER);
    // Store divider type in format string for later rendering
    setting->format = std::to_string(static_cast<int>(type));
    return setting;
}

std::unique_ptr<Setting> MinimalSettingsManager::create_section_header(const std::string& name) {
    return std::make_unique<Setting>("header_" + name, name, SettingType::SECTION_HEADER);
}

void MinimalSettingsManager::set_search_filter(const std::string& filter) {
    search_filter_ = filter;
    // Convert to lowercase for case-insensitive search
    std::transform(search_filter_.begin(), search_filter_.end(), search_filter_.begin(), ::tolower);
}

void MinimalSettingsManager::reset_search_filter() {
    search_filter_.clear();
}

bool MinimalSettingsManager::is_setting_visible(const Setting& setting) {
    if (search_filter_.empty()) {
        return true;
    }
    
    // Search in setting name
    std::string name_lower = setting.display_name;
    std::transform(name_lower.begin(), name_lower.end(), name_lower.begin(), ::tolower);
    
    if (name_lower.find(search_filter_) != std::string::npos) {
        return true;
    }
    
    // Search in description
    std::string desc_lower = setting.description;
    std::transform(desc_lower.begin(), desc_lower.end(), desc_lower.begin(), ::tolower);
    
    if (desc_lower.find(search_filter_) != std::string::npos) {
        return true;
    }
    
    return false;
}

void MinimalSettingsManager::save_ui_state() {
    // TODO: Implement settings persistence
}

void MinimalSettingsManager::load_ui_state() {
    // TODO: Implement settings loading
}

} // namespace gui
} // namespace turbo_snail