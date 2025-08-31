#include "mmu_system.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace mako {
namespace multimaterial {

// === PURGE VOLUME MATRIX ===

void PurgeVolumeMatrix::set_purge_volume(const std::string& from_material,
                                        const std::string& to_material,
                                        double volume_mm3) {
    volume_matrix_[from_material][to_material] = volume_mm3;
}

double PurgeVolumeMatrix::get_purge_volume(const std::string& from_material,
                                         const std::string& to_material) const {
    auto from_it = volume_matrix_.find(from_material);
    if (from_it == volume_matrix_.end()) {
        return 100.0; // Default volume
    }
    
    auto to_it = from_it->second.find(to_material);
    if (to_it == from_it->second.end()) {
        return 100.0; // Default volume
    }
    
    return to_it->second;
}

void PurgeVolumeMatrix::generate_default_volumes(const std::vector<MaterialProperties>& materials) {
    // Generate default purge volumes based on material compatibility
    for (const auto& from_mat : materials) {
        for (const auto& to_mat : materials) {
            if (from_mat.material_id == to_mat.material_id) {
                set_purge_volume(from_mat.material_id, to_mat.material_id, 0.0);
                continue;
            }
            
            double base_volume = 120.0; // Base purge volume
            
            // Adjust based on temperature difference
            double temp_diff = std::abs(from_mat.nozzle_temperature - to_mat.nozzle_temperature);
            double temp_factor = 1.0 + (temp_diff / 50.0) * 0.3; // 30% increase per 50°C diff
            
            // Adjust based on material types
            double material_factor = 1.0;
            
            if (from_mat.material_type == "ABS" && to_mat.material_type == "PLA") {
                material_factor = 1.5; // ABS->PLA needs more purging
            } else if (from_mat.material_type == "PLA" && to_mat.material_type == "ABS") {
                material_factor = 1.3; // PLA->ABS needs moderate purging
            } else if (from_mat.material_type == "PETG" || to_mat.material_type == "PETG") {
                material_factor = 1.2; // PETG generally needs more purging
            } else if (from_mat.material_type == "TPU" || to_mat.material_type == "TPU") {
                material_factor = 1.8; // Flexible materials need significant purging
            }
            
            // Check compatibility
            bool compatible = std::find(from_mat.compatible_materials.begin(),
                                      from_mat.compatible_materials.end(),
                                      to_mat.material_id) != from_mat.compatible_materials.end();
            
            if (!compatible) {
                material_factor *= 1.4; // Incompatible materials need more purging
            }
            
            // Check for incompatibility
            bool incompatible = std::find(from_mat.incompatible_materials.begin(),
                                        from_mat.incompatible_materials.end(),
                                        to_mat.material_id) != from_mat.incompatible_materials.end();
            
            if (incompatible) {
                material_factor *= 2.0; // Incompatible materials need much more purging
            }
            
            double final_volume = base_volume * temp_factor * material_factor;
            final_volume = std::max(50.0, std::min(500.0, final_volume)); // Clamp to reasonable range
            
            set_purge_volume(from_mat.material_id, to_mat.material_id, final_volume);
        }
    }
}

// === MULTI-MATERIAL SYSTEM ===

MultiMaterialSystem::MultiMaterialSystem() {
    // Initialize with common materials
    add_material({
        .material_id = "generic_pla",
        .display_name = "Generic PLA",
        .material_type = "PLA",
        .nozzle_temperature = 210.0,
        .bed_temperature = 60.0,
        .flow_rate_multiplier = 1.0,
        .linear_advance = 0.05,
        .retraction_distance = 2.0,
        .fan_speed = 100.0,
        .density = 1.25,
        .cost_per_kg = 20.0,
        .supports_soluble_support = false
    });
    
    add_material({
        .material_id = "generic_abs",
        .display_name = "Generic ABS", 
        .material_type = "ABS",
        .nozzle_temperature = 245.0,
        .bed_temperature = 80.0,
        .flow_rate_multiplier = 1.0,
        .linear_advance = 0.03,
        .retraction_distance = 1.5,
        .fan_speed = 30.0,
        .density = 1.05,
        .cost_per_kg = 25.0,
        .requires_enclosure = true,
        .supports_soluble_support = false
    });
    
    add_material({
        .material_id = "generic_petg",
        .display_name = "Generic PETG",
        .material_type = "PETG", 
        .nozzle_temperature = 230.0,
        .bed_temperature = 70.0,
        .flow_rate_multiplier = 1.0,
        .linear_advance = 0.07,
        .retraction_distance = 3.0,
        .fan_speed = 50.0,
        .density = 1.27,
        .cost_per_kg = 30.0,
        .supports_soluble_support = false
    });
    
    add_material({
        .material_id = "pva_support",
        .display_name = "PVA Support",
        .material_type = "PVA",
        .nozzle_temperature = 215.0,
        .bed_temperature = 60.0,
        .flow_rate_multiplier = 0.9,
        .linear_advance = 0.08,
        .retraction_distance = 4.0,
        .fan_speed = 80.0,
        .density = 1.23,
        .cost_per_kg = 45.0,
        .supports_soluble_support = true,
        .compatible_materials = {"generic_pla"}
    });
}

bool MultiMaterialSystem::initialize(const std::string& mmu_type, int num_tools) {
    config_.mmu_type = mmu_type;
    
    // Initialize tools
    tools_.clear();
    tools_.reserve(num_tools);
    
    for (int i = 0; i < num_tools; ++i) {
        ToolConfiguration tool;
        tool.tool_index = i;
        tool.material_id = (i == 0) ? "generic_pla" : "";
        tool.nozzle_diameter = 0.4;
        tool.is_active = true;
        
        tools_.push_back(tool);
        tool_lookup_[i] = tool;
    }
    
    // Setup MMU-specific configurations
    setup_mmu_specifics(mmu_type);
    
    // Generate default purge volumes
    purge_volumes_.generate_default_volumes(materials_);
    
    return true;
}

void MultiMaterialSystem::add_material(const MaterialProperties& material) {
    materials_.push_back(material);
    material_lookup_[material.material_id] = material;
}

bool MultiMaterialSystem::configure_tool(int tool_index, const ToolConfiguration& config) {
    if (tool_index < 0 || tool_index >= static_cast<int>(tools_.size())) {
        return false;
    }
    
    tools_[tool_index] = config;
    tool_lookup_[tool_index] = config;
    
    return true;
}

std::string MultiMaterialSystem::load_filament(int tool_index, const std::string& material_id) {
    std::ostringstream gcode;
    
    if (tool_index < 0 || tool_index >= static_cast<int>(tools_.size())) {
        return "; Error: Invalid tool index\n";
    }
    
    auto material_it = material_lookup_.find(material_id);
    if (material_it == material_lookup_.end()) {
        return "; Error: Material not found\n";
    }
    
    const auto& material = material_it->second;
    const auto& tool = tools_[tool_index];
    
    gcode << "; Loading " << material.display_name << " into T" << tool_index << "\n";
    
    // Set temperatures
    gcode << "M104 T" << tool_index << " S" << std::fixed << std::setprecision(0) 
          << material.nozzle_temperature << " ; Set hotend temperature\n";
    
    if (tool_index == 0) { // Only set bed temperature for first tool
        gcode << "M140 S" << material.bed_temperature << " ; Set bed temperature\n";
    }
    
    // MMU-specific load commands
    gcode << generate_mmu_gcode("load_filament", {std::to_string(tool_index), material_id});
    
    // Wait for temperature
    gcode << "M109 T" << tool_index << " S" << material.nozzle_temperature 
          << " ; Wait for temperature\n";
    
    // Prime the nozzle
    gcode << "G92 E0 ; Reset extruder\n";
    gcode << "T" << tool_index << " ; Select tool\n";
    gcode << "G1 E" << tool.prime_volume / (M_PI * std::pow(material.diameter/2.0, 2)) 
          << " F300 ; Prime nozzle\n";
    gcode << "G92 E0 ; Reset extruder\n";
    
    // Update tool configuration
    tools_[tool_index].material_id = material_id;
    tool_lookup_[tool_index].material_id = material_id;
    
    return gcode.str();
}

std::string MultiMaterialSystem::unload_filament(int tool_index) {
    std::ostringstream gcode;
    
    if (tool_index < 0 || tool_index >= static_cast<int>(tools_.size())) {
        return "; Error: Invalid tool index\n";
    }
    
    const auto& tool = tools_[tool_index];
    
    gcode << "; Unloading filament from T" << tool_index << "\n";
    
    // Select tool
    gcode << "T" << tool_index << " ; Select tool\n";
    
    // Heat up if needed
    if (!tool.material_id.empty()) {
        auto material_it = material_lookup_.find(tool.material_id);
        if (material_it != material_lookup_.end()) {
            gcode << "M109 T" << tool_index << " S" 
                  << material_it->second.nozzle_temperature << " ; Heat for unload\n";
        }
    }
    
    // Retract filament
    gcode << "G92 E0 ; Reset extruder\n";
    gcode << "G1 E-5 F1200 ; Quick retract\n";
    
    // MMU-specific unload commands
    gcode << generate_mmu_gcode("unload_filament", {std::to_string(tool_index)});
    
    // Cool down
    gcode << "M104 T" << tool_index << " S0 ; Turn off hotend\n";
    
    // Update tool configuration
    tools_[tool_index].material_id = "";
    tool_lookup_[tool_index].material_id = "";
    
    return gcode.str();
}

std::string MultiMaterialSystem::generate_tool_change(int from_tool, int to_tool,
                                                     double layer_z, double x_pos, double y_pos) {
    std::ostringstream gcode;
    
    if (!validate_tool_change(from_tool, to_tool)) {
        return "; Error: Invalid tool change\n";
    }
    
    const auto& from_config = tools_[from_tool];
    const auto& to_config = tools_[to_tool];
    
    gcode << "; Tool change T" << from_tool << " -> T" << to_tool << "\n";
    
    // Get material properties
    std::string from_material = from_config.material_id;
    std::string to_material = to_config.material_id;
    
    auto from_mat_it = material_lookup_.find(from_material);
    auto to_mat_it = material_lookup_.find(to_material);
    
    if (from_mat_it == material_lookup_.end() || to_mat_it == material_lookup_.end()) {
        return "; Error: Material not found for tool change\n";
    }
    
    const auto& from_material_props = from_mat_it->second;
    const auto& to_material_props = to_mat_it->second;
    
    // Calculate purge volume
    double purge_volume = calculate_purge_volume(from_material, to_material);
    
    // Pre-tool-change operations
    gcode << "G1 E-" << config_.toolchange_retraction << " F1200 ; Extra retract for tool change\n";
    
    // Set target tool temperature
    gcode << "M104 T" << to_tool << " S" << to_material_props.nozzle_temperature 
          << " ; Preheat target tool\n";
    
    // Move to safe position if not at prime tower
    if (std::abs(x_pos - prime_tower_.x_position) > 5.0 || 
        std::abs(y_pos - prime_tower_.y_position) > 5.0) {
        gcode << "G1 X" << prime_tower_.x_position << " Y" << prime_tower_.y_position 
              << " F6000 ; Move to prime tower\n";
    }
    
    // MMU-specific tool change
    gcode << generate_mmu_gcode("tool_change", {std::to_string(from_tool), std::to_string(to_tool)});
    
    // Wait for temperature
    gcode << "M109 T" << to_tool << " S" << to_material_props.nozzle_temperature 
          << " ; Wait for target temperature\n";
    
    // Purge old material
    if (purge_volume > 0 && config_.enable_advanced_purging) {
        gcode << generate_purge_pattern(purge_volume, to_config.nozzle_diameter);
    } else if (purge_volume > 0) {
        // Simple purge
        double purge_length = purge_volume / (M_PI * std::pow(to_config.nozzle_diameter/2.0, 2));
        gcode << "G1 E" << purge_length << " F300 ; Purge " << purge_volume << "mm³\n";
    }
    
    // Wipe nozzle
    gcode << "G1 X" << (prime_tower_.x_position + 5) << " F3000 ; Wipe move\n";
    gcode << "G1 X" << prime_tower_.x_position << " F3000\n";
    
    // Apply tool offset
    gcode << "G1 X" << (x_pos + to_config.nozzle_offset_x) 
          << " Y" << (y_pos + to_config.nozzle_offset_y) 
          << " F6000 ; Apply tool offset\n";
    
    // Cool down previous tool if enabled
    if (config_.enable_ooze_prevention) {
        gcode << "M104 T" << from_tool << " S" 
              << (from_material_props.nozzle_temperature - config_.idle_temperature_reduction)
              << " ; Reduce idle tool temperature\n";
    }
    
    // Reset extruder
    gcode << "G92 E0 ; Reset extruder after tool change\n";
    
    // Update current state
    current_tool_ = to_tool;
    current_material_ = to_material;
    
    return gcode.str();
}

double MultiMaterialSystem::calculate_purge_volume(const std::string& from_material,
                                                  const std::string& to_material,
                                                  double mixing_ratio) {
    double base_volume = purge_volumes_.get_purge_volume(from_material, to_material);
    
    // Adjust for mixing ratio (if materials have mixed)
    double mixing_factor = 1.0 + mixing_ratio * 0.5; // Up to 50% increase if fully mixed
    
    double final_volume = base_volume * mixing_factor;
    
    // Apply system limits
    final_volume = std::max(config_.min_purge_volume, 
                           std::min(config_.max_purge_volume, final_volume));
    
    return final_volume;
}

std::string MultiMaterialSystem::generate_prime_tower_layer(int layer_index, double layer_z,
                                                           const std::vector<int>& tools_used) {
    if (!config_.enable_prime_tower || !prime_tower_.enabled) {
        return "";
    }
    
    // Skip tower if only one tool is used and sparse layers are enabled
    if (config_.enable_wipe_tower_sparse && tools_used.size() <= 1) {
        return "; Skipping prime tower - single tool layer\n";
    }
    
    std::ostringstream gcode;
    
    gcode << "; Prime tower layer " << layer_index << " at Z=" << layer_z << "\n";
    
    // Calculate tower dimensions for this layer
    double tower_x = prime_tower_.x_position;
    double tower_y = prime_tower_.y_position;
    double tower_width = prime_tower_.width;
    
    // Generate tower walls
    for (int tool_idx : tools_used) {
        if (tool_idx < 0 || tool_idx >= static_cast<int>(tools_.size())) continue;
        
        gcode << "T" << tool_idx << " ; Select tool for tower\n";
        
        // Move to tower position
        gcode << "G1 X" << tower_x << " Y" << tower_y << " F6000\n";
        
        // Calculate extrusion amount for this tool's section
        double perimeter_length = tower_width * 4.0; // Rectangle perimeter
        double volume_per_tool = prime_tower_.volume_per_layer / tools_used.size();
        double extrude_length = volume_per_tool / (M_PI * std::pow(tools_[tool_idx].nozzle_diameter/2.0, 2));
        
        // Draw tower outline
        gcode << "G1 X" << (tower_x + tower_width) << " E" << (extrude_length * 0.25) 
              << " F1200 ; Tower wall 1\n";
        gcode << "G1 Y" << (tower_y + tower_width) << " E" << (extrude_length * 0.25) 
              << " F1200 ; Tower wall 2\n";
        gcode << "G1 X" << tower_x << " E" << (extrude_length * 0.25) 
              << " F1200 ; Tower wall 3\n";
        gcode << "G1 Y" << tower_y << " E" << (extrude_length * 0.25) 
              << " F1200 ; Tower wall 4\n";
        
        // Add infill if needed
        if (prime_tower_.infill_density > 0.0 && tools_used.size() == 1) {
            double infill_spacing = 2.0; // mm
            for (double x = tower_x + infill_spacing; x < tower_x + tower_width - infill_spacing; x += infill_spacing * 2) {
                gcode << "G1 X" << x << " Y" << tower_y << "\n";
                gcode << "G1 Y" << (tower_y + tower_width) << " E" 
                      << (tower_width / perimeter_length * extrude_length * prime_tower_.infill_density)
                      << " F1200\n";
            }
        }
    }
    
    return gcode.str();
}

bool MultiMaterialSystem::check_material_compatibility(const std::string& material1,
                                                      const std::string& material2) const {
    auto mat1_it = material_lookup_.find(material1);
    auto mat2_it = material_lookup_.find(material2);
    
    if (mat1_it == material_lookup_.end() || mat2_it == material_lookup_.end()) {
        return false;
    }
    
    const auto& mat1 = mat1_it->second;
    const auto& mat2 = mat2_it->second;
    
    // Check if materials are explicitly incompatible
    if (std::find(mat1.incompatible_materials.begin(), mat1.incompatible_materials.end(), 
                  material2) != mat1.incompatible_materials.end()) {
        return false;
    }
    
    if (std::find(mat2.incompatible_materials.begin(), mat2.incompatible_materials.end(),
                  material1) != mat2.incompatible_materials.end()) {
        return false;
    }
    
    // Check temperature compatibility (within 50°C)
    double temp_diff = std::abs(mat1.nozzle_temperature - mat2.nozzle_temperature);
    if (temp_diff > 50.0) {
        return false;
    }
    
    // Check enclosure requirements
    if (mat1.requires_enclosure != mat2.requires_enclosure) {
        return false;
    }
    
    return true;
}

// === PRIVATE HELPER FUNCTIONS ===

void MultiMaterialSystem::setup_mmu_specifics(const std::string& mmu_type) {
    if (mmu_type == "prusa_mmu2s") {
        config_.toolchange_retraction = 5.0;
        config_.min_purge_volume = 80.0;
        config_.max_purge_volume = 400.0;
        
        // Setup tool change sequences for MMU2S
        for (int from = 0; from < static_cast<int>(tools_.size()); ++from) {
            for (int to = 0; to < static_cast<int>(tools_.size()); ++to) {
                if (from != to) {
                    ToolChangeSequence sequence;
                    sequence.from_tool = from;
                    sequence.to_tool = to;
                    sequence.unload_distance = 120.0;
                    sequence.load_distance = 120.0;
                    sequence.unload_speed = 20.0;
                    sequence.load_speed = 20.0;
                    tool_change_sequences_.push_back(sequence);
                }
            }
        }
    } else if (mmu_type == "ercf_v2") {
        config_.toolchange_retraction = 3.0;
        config_.min_purge_volume = 60.0;
        config_.max_purge_volume = 300.0;
        
        // ERCF has faster tool changes
        for (int from = 0; from < static_cast<int>(tools_.size()); ++from) {
            for (int to = 0; to < static_cast<int>(tools_.size()); ++to) {
                if (from != to) {
                    ToolChangeSequence sequence;
                    sequence.from_tool = from;
                    sequence.to_tool = to;
                    sequence.unload_distance = 100.0;
                    sequence.load_distance = 100.0;
                    sequence.unload_speed = 30.0;
                    sequence.load_speed = 30.0;
                    tool_change_sequences_.push_back(sequence);
                }
            }
        }
    } else if (mmu_type == "manual") {
        config_.toolchange_retraction = 10.0; // More retraction for manual changes
        config_.min_purge_volume = 100.0;
        config_.max_purge_volume = 500.0;
        config_.enable_ooze_prevention = false; // Manual changes are slower
    }
}

std::string MultiMaterialSystem::generate_mmu_gcode(const std::string& command,
                                                   const std::vector<std::string>& parameters) {
    std::ostringstream gcode;
    
    if (config_.mmu_type == "prusa_mmu2s") {
        if (command == "load_filament") {
            gcode << "M701 S" << parameters[0] << " ; MMU2S load filament to tool " << parameters[0] << "\n";
        } else if (command == "unload_filament") {
            gcode << "M702 S" << parameters[0] << " ; MMU2S unload filament from tool " << parameters[0] << "\n";
        } else if (command == "tool_change") {
            gcode << "T" << parameters[1] << " ; MMU2S tool change\n";
            gcode << "M400 ; Wait for tool change to complete\n";
        }
    } else if (config_.mmu_type == "ercf_v2") {
        if (command == "load_filament") {
            gcode << "ERCF_LOAD_FILAMENT TOOL=" << parameters[0] << "\n";
        } else if (command == "unload_filament") {
            gcode << "ERCF_UNLOAD_FILAMENT TOOL=" << parameters[0] << "\n";
        } else if (command == "tool_change") {
            gcode << "T" << parameters[1] << " ; ERCF tool change\n";
            gcode << "ERCF_CHANGE_TOOL TOOL=" << parameters[1] << "\n";
        }
    } else if (config_.mmu_type == "manual") {
        if (command == "load_filament" || command == "unload_filament") {
            gcode << "M0 ; Pause for manual filament " << command << "\n";
            gcode << "M117 " << command << " T" << parameters[0] << " ; Display message\n";
        } else if (command == "tool_change") {
            gcode << "M0 ; Pause for manual tool change T" << parameters[0] << "->T" << parameters[1] << "\n";
            gcode << "T" << parameters[1] << " ; Select new tool\n";
        }
    } else {
        gcode << "; Unknown MMU type: " << config_.mmu_type << "\n";
        gcode << "T" << (parameters.empty() ? "0" : parameters[0]) << " ; Generic tool selection\n";
    }
    
    return gcode.str();
}

std::string MultiMaterialSystem::generate_purge_pattern(double purge_volume, double nozzle_diameter) {
    std::ostringstream gcode;
    
    // Calculate purge line length
    double line_width = nozzle_diameter * 1.2;
    double line_height = current_layer_height_;
    double volume_per_mm = line_width * line_height;
    double purge_length = purge_volume / volume_per_mm;
    
    // Generate purge pattern (spiral)
    gcode << "; Advanced purge pattern (" << purge_volume << "mm³)\n";
    
    double center_x = prime_tower_.x_position + prime_tower_.width / 2.0;
    double center_y = prime_tower_.y_position + prime_tower_.width / 2.0;
    double radius = 1.0;
    double angle = 0.0;
    double total_length = 0.0;
    
    gcode << "G1 X" << center_x << " Y" << center_y << " F6000 ; Move to purge center\n";
    
    while (total_length < purge_length && radius < prime_tower_.width / 3.0) {
        double x = center_x + radius * std::cos(angle);
        double y = center_y + radius * std::sin(angle);
        
        double segment_length = radius * (angle - (angle - 0.2));
        double extrude_amount = segment_length / purge_length * (purge_volume / volume_per_mm);
        
        gcode << "G1 X" << std::fixed << std::setprecision(3) << x 
              << " Y" << y << " E" << extrude_amount << " F300\n";
        
        angle += 0.2; // Radians
        radius += 0.1; // mm
        total_length += segment_length;
    }
    
    return gcode.str();
}

bool MultiMaterialSystem::validate_tool_change(int from_tool, int to_tool) {
    if (from_tool < 0 || from_tool >= static_cast<int>(tools_.size()) ||
        to_tool < 0 || to_tool >= static_cast<int>(tools_.size())) {
        return false;
    }
    
    if (from_tool == to_tool) {
        return false; // No change needed
    }
    
    if (!tools_[from_tool].is_active || !tools_[to_tool].is_active) {
        return false; // Tool not available
    }
    
    // Check material compatibility
    if (!tools_[from_tool].material_id.empty() && !tools_[to_tool].material_id.empty()) {
        if (!check_material_compatibility(tools_[from_tool].material_id, 
                                         tools_[to_tool].material_id)) {
            // Still allow but warn
            // Could log warning here
        }
    }
    
    return true;
}

// === MATERIAL INTERLOCKING ===

std::vector<std::vector<std::pair<double, double>>> 
MaterialInterlocking::generate_interlocking(
    const std::vector<std::vector<std::pair<double, double>>>& layer_data,
    const std::unordered_map<int, std::string>& material_regions) {
    
    // Find interfaces between different materials
    auto interfaces = find_material_interfaces(layer_data, material_regions);
    
    // Generate interlocking teeth along interfaces
    std::vector<std::vector<std::pair<double, double>>> interlocking_geometry;
    
    for (const auto& interface : interfaces) {
        auto teeth = generate_interlocking_teeth(interface, 0.8, 2.0); // 0.8mm teeth, 2mm spacing
        if (!teeth.empty()) {
            interlocking_geometry.push_back(teeth);
        }
    }
    
    return interlocking_geometry;
}

std::vector<std::vector<std::pair<double, double>>>
MaterialInterlocking::find_material_interfaces(
    const std::vector<std::vector<std::pair<double, double>>>& layer_data,
    const std::unordered_map<int, std::string>& material_regions) {
    
    std::vector<std::vector<std::pair<double, double>>> interfaces;
    
    // Simple implementation: find boundaries between polygons assigned to different materials
    for (size_t i = 0; i < layer_data.size(); ++i) {
        for (size_t j = i + 1; j < layer_data.size(); ++j) {
            auto mat_i_it = material_regions.find(i);
            auto mat_j_it = material_regions.find(j);
            
            if (mat_i_it != material_regions.end() && 
                mat_j_it != material_regions.end() &&
                mat_i_it->second != mat_j_it->second) {
                
                // Different materials - find interface
                // This is a simplified approach; real implementation would use computational geometry
                const auto& poly_i = layer_data[i];
                const auto& poly_j = layer_data[j];
                
                // Find closest edges (simplified)
                std::vector<std::pair<double, double>> interface_points;
                for (const auto& point_i : poly_i) {
                    for (const auto& point_j : poly_j) {
                        double dist = std::sqrt(std::pow(point_i.first - point_j.first, 2) +
                                              std::pow(point_i.second - point_j.second, 2));
                        if (dist < 1.0) { // Within 1mm - consider interface
                            interface_points.push_back({
                                (point_i.first + point_j.first) / 2.0,
                                (point_i.second + point_j.second) / 2.0
                            });
                        }
                    }
                }
                
                if (!interface_points.empty()) {
                    interfaces.push_back(interface_points);
                }
            }
        }
    }
    
    return interfaces;
}

std::vector<std::pair<double, double>>
MaterialInterlocking::generate_interlocking_teeth(
    const std::vector<std::pair<double, double>>& interface,
    double tooth_size, double tooth_spacing) {
    
    std::vector<std::pair<double, double>> teeth;
    
    if (interface.size() < 2) {
        return teeth;
    }
    
    // Generate teeth along the interface
    for (size_t i = 0; i < interface.size() - 1; ++i) {
        double x1 = interface[i].first;
        double y1 = interface[i].second;
        double x2 = interface[i + 1].first;
        double y2 = interface[i + 1].second;
        
        double segment_length = std::sqrt(std::pow(x2 - x1, 2) + std::pow(y2 - y1, 2));
        
        if (segment_length > tooth_spacing) {
            // Generate teeth along this segment
            double num_teeth = segment_length / tooth_spacing;
            
            for (int t = 0; t < static_cast<int>(num_teeth); ++t) {
                double t_param = static_cast<double>(t) / num_teeth;
                double x = x1 + t_param * (x2 - x1);
                double y = y1 + t_param * (y2 - y1);
                
                // Calculate perpendicular direction for tooth
                double dx = x2 - x1;
                double dy = y2 - y1;
                double length = std::sqrt(dx * dx + dy * dy);
                double perp_x = -dy / length * tooth_size;
                double perp_y = dx / length * tooth_size;
                
                // Add tooth geometry (simplified rectangle)
                teeth.push_back({x, y});
                teeth.push_back({x + perp_x, y + perp_y});
                teeth.push_back({x + perp_x + dx * 0.1, y + perp_y + dy * 0.1});
                teeth.push_back({x + dx * 0.1, y + dy * 0.1});
            }
        }
    }
    
    return teeth;
}

// === PRESET CONFIGURATIONS ===

namespace multimaterial_presets {

MultiMaterialSystem::Config prusa_mmu2s_preset() {
    MultiMaterialSystem::Config config;
    config.mmu_type = "prusa_mmu2s";
    config.enable_prime_tower = true;
    config.enable_ooze_prevention = true;
    config.idle_temperature_reduction = 15.0;
    config.toolchange_retraction = 5.0;
    config.min_purge_volume = 80.0;
    config.max_purge_volume = 400.0;
    config.enable_advanced_purging = true;
    config.enable_wipe_tower_sparse = true;
    return config;
}

MultiMaterialSystem::Config ercf_v2_preset() {
    MultiMaterialSystem::Config config;
    config.mmu_type = "ercf_v2";
    config.enable_prime_tower = true;
    config.enable_ooze_prevention = true;
    config.idle_temperature_reduction = 10.0;
    config.toolchange_retraction = 3.0;
    config.min_purge_volume = 60.0;
    config.max_purge_volume = 300.0;
    config.enable_advanced_purging = true;
    config.enable_wipe_tower_sparse = true;
    return config;
}

MultiMaterialSystem::Config manual_toolchange_preset() {
    MultiMaterialSystem::Config config;
    config.mmu_type = "manual";
    config.enable_prime_tower = true;
    config.enable_ooze_prevention = false;
    config.toolchange_retraction = 10.0;
    config.min_purge_volume = 100.0;
    config.max_purge_volume = 500.0;
    config.enable_advanced_purging = false;
    config.enable_wipe_tower_sparse = false;
    return config;
}

MultiMaterialSystem::Config quality_multimaterial_preset() {
    MultiMaterialSystem::Config config;
    config.enable_prime_tower = true;
    config.enable_ooze_prevention = true;
    config.idle_temperature_reduction = 20.0;
    config.toolchange_retraction = 6.0;
    config.min_purge_volume = 120.0;
    config.max_purge_volume = 600.0;
    config.enable_advanced_purging = true;
    config.enable_wipe_tower_sparse = false; // Always use tower for quality
    return config;
}

MultiMaterialSystem::Config speed_multimaterial_preset() {
    MultiMaterialSystem::Config config;
    config.enable_prime_tower = true;
    config.enable_ooze_prevention = false; // Skip to save time
    config.toolchange_retraction = 2.0;
    config.min_purge_volume = 40.0;
    config.max_purge_volume = 200.0;
    config.enable_advanced_purging = false;
    config.enable_wipe_tower_sparse = true;
    return config;
}

} // namespace multimaterial_presets

} // namespace multimaterial
} // namespace mako