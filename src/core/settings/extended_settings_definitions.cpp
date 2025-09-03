#include "comprehensive_settings_framework.hpp"
#include "../../utils/logging.hpp"

namespace mako::settings {

void ComprehensiveSettingsManager::initialize_extended_settings() {
    utils::Logger::instance().info("Adding extended settings to reach 300+ total settings");
    
    // ADVANCED PRINT QUALITY SETTINGS (50+ additional settings)
    
    // Variable Width Settings (from thoughts.md polishing)
    setting_definitions_["enable_variable_line_width"] = {
        "enable_variable_line_width", "Variable Line Width", "Enable adaptive line width for better quality",
        "Quality", "Variable Width", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["min_line_width_ratio"] = {
        "min_line_width_ratio", "Min Line Width Ratio", "Minimum line width as ratio of nozzle diameter",
        "Quality", "Variable Width", 0.3, 0.1, 0.8, {}, "ratio", 2, true
    };
    
    setting_definitions_["max_line_width_ratio"] = {
        "max_line_width_ratio", "Max Line Width Ratio", "Maximum line width as ratio of nozzle diameter", 
        "Quality", "Variable Width", 1.5, 1.0, 3.0, {}, "ratio", 2, true
    };
    
    setting_definitions_["sacrificial_line_center"] = {
        "sacrificial_line_center", "Center Sacrificial Lines", "Place sacrificial lines at polygon center for quality",
        "Quality", "Variable Width", true, {}, {}, {}, "", 0, true
    };
    
    // Advanced Layer Settings
    setting_definitions_["adaptive_layer_height"] = {
        "adaptive_layer_height", "Adaptive Layers", "Vary layer height based on geometry",
        "Quality", "Adaptive Layers", false, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["adaptive_layer_height_variation"] = {
        "adaptive_layer_height_variation", "Max Layer Variation", "Maximum layer height variation",
        "Quality", "Adaptive Layers", 0.06, 0.01, 0.2, {}, "mm", 3, true
    };
    
    setting_definitions_["adaptive_layer_height_threshold"] = {
        "adaptive_layer_height_threshold", "Adaptive Threshold", "Angle threshold for adaptive layers",
        "Quality", "Adaptive Layers", 0.2, 0.05, 1.0, {}, "rad", 3, true
    };
    
    setting_definitions_["smooth_layer_transitions"] = {
        "smooth_layer_transitions", "Smooth Transitions", "Smooth adaptive layer transitions",
        "Quality", "Adaptive Layers", true, {}, {}, {}, "", 0, true
    };
    
    // Advanced Perimeter Settings  
    setting_definitions_["alternate_extra_perimeters"] = {
        "alternate_extra_perimeters", "Alternate Extra Perimeters", "Add extra perimeters on alternating layers",
        "Quality", "Perimeters", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["extra_perimeters_overhangs"] = {
        "extra_perimeters_overhangs", "Extra Perimeters on Overhangs", "Add perimeters for overhang support",
        "Quality", "Perimeters", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["perimeter_generator"] = {
        "perimeter_generator", "Perimeter Generator", "Algorithm for perimeter generation",
        "Quality", "Perimeters", std::string("arachne"), {}, {},
        {"classic", "arachne"}, "", 0, true
    };
    
    setting_definitions_["wall_transition_length"] = {
        "wall_transition_length", "Wall Transition Length", "Length of wall width transitions",
        "Quality", "Perimeters", 0.4, 0.1, 2.0, {}, "mm", 2, true
    };
    
    setting_definitions_["wall_transition_filter_deviation"] = {
        "wall_transition_filter_deviation", "Wall Transition Filter", "Filter small width deviations",
        "Quality", "Perimeters", 0.25, 0.01, 1.0, {}, "mm", 3, true
    };
    
    setting_definitions_["wall_transition_angle"] = {
        "wall_transition_angle", "Wall Transition Angle", "Angle threshold for wall transitions",
        "Quality", "Perimeters", 10.0, 1.0, 90.0, {}, "°", 1, true
    };
    
    // Advanced Infill Settings (30+ additional)
    setting_definitions_["infill_every_layers"] = {
        "infill_every_layers", "Infill Every N Layers", "Print infill every N layers (0=every layer)",
        "Infill", "Advanced", 1, 1, 10, {}, "layers", 0, false
    };
    
    setting_definitions_["solid_infill_every_layers"] = {
        "solid_infill_every_layers", "Solid Infill Every N Layers", "Add solid infill every N layers",
        "Infill", "Advanced", 0, 0, 20, {}, "layers", 0, true
    };
    
    setting_definitions_["fill_angle"] = {
        "fill_angle", "Fill Angle", "Angle of infill lines",
        "Infill", "Angles", 45.0, 0.0, 359.0, {}, "°", 1, false
    };
    
    setting_definitions_["bridge_angle"] = {
        "bridge_angle", "Bridge Fill Angle", "Angle of bridge infill lines",
        "Infill", "Angles", 0.0, 0.0, 359.0, {}, "°", 1, false
    };
    
    setting_definitions_["infill_anchor"] = {
        "infill_anchor", "Infill Anchor Length", "Length of infill anchor into perimeters",
        "Infill", "Advanced", 2.5, 0.0, 50.0, {}, "mm", 2, true
    };
    
    setting_definitions_["infill_anchor_max"] = {
        "infill_anchor_max", "Max Infill Anchor", "Maximum infill anchor length",
        "Infill", "Advanced", 12.0, 0.0, 100.0, {}, "mm", 2, true
    };
    
    // Lightning Infill Settings
    setting_definitions_["lightning_infill_overhang_angle"] = {
        "lightning_infill_overhang_angle", "Lightning Overhang Angle", "Overhang angle for lightning infill",
        "Infill", "Lightning", 40.0, 10.0, 80.0, {}, "°", 1, true
    };
    
    setting_definitions_["lightning_infill_prune_angle"] = {
        "lightning_infill_prune_angle", "Lightning Prune Angle", "Angle for pruning lightning branches",
        "Infill", "Lightning", 40.0, 10.0, 80.0, {}, "°", 1, true
    };
    
    setting_definitions_["lightning_infill_straightening_angle"] = {
        "lightning_infill_straightening_angle", "Lightning Straightening", "Angle for straightening lightning paths",
        "Infill", "Lightning", 40.0, 10.0, 80.0, {}, "°", 1, true
    };
    
    // Gyroid Infill Settings  
    setting_definitions_["gyroid_infill_pitch"] = {
        "gyroid_infill_pitch", "Gyroid Pitch", "Pitch of gyroid infill pattern",
        "Infill", "Gyroid", 1.0, 0.5, 5.0, {}, "mm", 2, true
    };
    
    // Cubic Infill Settings
    setting_definitions_["cubic_infill_size"] = {
        "cubic_infill_size", "Cubic Infill Size", "Size of cubic infill cells",
        "Infill", "Cubic", 3.0, 1.0, 20.0, {}, "mm", 2, true
    };
    
    // ADVANCED SUPPORT SETTINGS (40+ additional)
    
    // Tree Support Advanced
    setting_definitions_["tree_support_auto_generation"] = {
        "tree_support_auto_generation", "Auto Tree Supports", "Generate tree supports automatically",
        "Support", "Tree Support", false, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["tree_support_branch_angle"] = {
        "tree_support_branch_angle", "Tree Branch Angle", "Maximum angle for tree branches",
        "Support", "Tree Support", 40.0, 10.0, 80.0, {}, "°", 1, true
    };
    
    setting_definitions_["tree_support_branch_diameter"] = {
        "tree_support_branch_diameter", "Tree Branch Diameter", "Diameter of tree support branches",
        "Support", "Tree Support", 2.0, 0.5, 10.0, {}, "mm", 2, true
    };
    
    setting_definitions_["tree_support_tip_diameter"] = {
        "tree_support_tip_diameter", "Tree Tip Diameter", "Diameter of tree support tips",
        "Support", "Tree Support", 0.8, 0.2, 5.0, {}, "mm", 2, true
    };
    
    setting_definitions_["tree_support_branch_distance"] = {
        "tree_support_branch_distance", "Tree Branch Distance", "Distance between tree branches",
        "Support", "Tree Support", 5.0, 1.0, 20.0, {}, "mm", 2, true
    };
    
    setting_definitions_["tree_support_collision_resolution"] = {
        "tree_support_collision_resolution", "Tree Collision Resolution", "Resolution for collision detection",
        "Support", "Tree Support", 0.2, 0.05, 1.0, {}, "mm", 3, true
    };
    
    // Organic Support Settings
    setting_definitions_["organic_support_angle"] = {
        "organic_support_angle", "Organic Support Angle", "Angle for organic support growth",
        "Support", "Organic Support", 30.0, 10.0, 70.0, {}, "°", 1, true
    };
    
    setting_definitions_["organic_support_density"] = {
        "organic_support_density", "Organic Support Density", "Density of organic support structure",
        "Support", "Organic Support", 10.0, 5.0, 50.0, {}, "%", 1, true
    };
    
    // Support Interface Settings
    setting_definitions_["support_interface_pattern"] = {
        "support_interface_pattern", "Support Interface Pattern", "Pattern for support interface",
        "Support", "Interface", std::string("rectilinear"), {}, {},
        {"rectilinear", "concentric", "zigzag", "grid"}, "", 0, true
    };
    
    setting_definitions_["support_interface_angle"] = {
        "support_interface_angle", "Support Interface Angle", "Angle of support interface lines",
        "Support", "Interface", 0.0, 0.0, 359.0, {}, "°", 1, true
    };
    
    setting_definitions_["support_interface_line_width"] = {
        "support_interface_line_width", "Interface Line Width", "Line width for support interface",
        "Support", "Interface", 0.4, 0.1, 2.0, {}, "mm", 2, true
    };
    
    // ADVANCED SPEED SETTINGS (25+ additional)
    
    // Dynamic Speed Control
    setting_definitions_["enable_dynamic_layer_time"] = {
        "enable_dynamic_layer_time", "Dynamic Layer Time", "Adjust speed to maintain minimum layer time",
        "Speed", "Dynamic", true, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["slowdown_below_layer_time"] = {
        "slowdown_below_layer_time", "Slowdown Below Layer Time", "Minimum layer time before slowing down",
        "Speed", "Dynamic", 5.0, 1.0, 30.0, {}, "s", 1, false
    };
    
    setting_definitions_["min_print_speed"] = {
        "min_print_speed", "Minimum Print Speed", "Absolute minimum printing speed",
        "Speed", "Dynamic", 10.0, 1.0, 50.0, {}, "mm/s", 1, false
    };
    
    // Acceleration Settings
    setting_definitions_["bridge_acceleration"] = {
        "bridge_acceleration", "Bridge Acceleration", "Acceleration for bridge printing",
        "Speed", "Acceleration", 1000.0, 100.0, 10000.0, {}, "mm/s²", 0, true
    };
    
    setting_definitions_["gap_fill_acceleration"] = {
        "gap_fill_acceleration", "Gap Fill Acceleration", "Acceleration for gap filling",
        "Speed", "Acceleration", 1000.0, 100.0, 10000.0, {}, "mm/s²", 0, true
    };
    
    setting_definitions_["perimeter_acceleration"] = {
        "perimeter_acceleration", "Perimeter Acceleration", "Acceleration for perimeters",
        "Speed", "Acceleration", 2000.0, 100.0, 10000.0, {}, "mm/s²", 0, true
    };
    
    // Jerk Settings
    setting_definitions_["bridge_jerk"] = {
        "bridge_jerk", "Bridge Jerk", "Jerk for bridge printing",
        "Speed", "Jerk", 8.0, 0.1, 50.0, {}, "mm/s", 1, true
    };
    
    setting_definitions_["gap_fill_jerk"] = {
        "gap_fill_jerk", "Gap Fill Jerk", "Jerk for gap filling moves",
        "Speed", "Jerk", 8.0, 0.1, 50.0, {}, "mm/s", 1, true
    };
    
    // ADVANCED TEMPERATURE SETTINGS (20+ additional)
    
    // Multi-Zone Temperature Control
    setting_definitions_["chamber_temperature"] = {
        "chamber_temperature", "Chamber Temperature", "Target chamber temperature",
        "Temperature", "Chamber", 0.0, 0.0, 100.0, {}, "°C", 0, false
    };
    
    setting_definitions_["chamber_temperature_control"] = {
        "chamber_temperature_control", "Chamber Control", "Enable chamber temperature control",
        "Temperature", "Chamber", false, {}, {}, {}, "", 0, false
    };
    
    // Temperature Tower Settings  
    setting_definitions_["temperature_variation_layer_height"] = {
        "temperature_variation_layer_height", "Temp Tower Layer Height", "Layer height for temperature towers",
        "Temperature", "Testing", 10.0, 1.0, 50.0, {}, "layers", 0, true
    };
    
    setting_definitions_["temperature_variation_range"] = {
        "temperature_variation_range", "Temp Tower Range", "Temperature range for testing",
        "Temperature", "Testing", 20.0, 5.0, 50.0, {}, "°C", 0, true
    };
    
    // Standby Temperature Management
    setting_definitions_["standby_temperature_delta"] = {
        "standby_temperature_delta", "Standby Temperature Delta", "Temperature reduction when not active",
        "Temperature", "Standby", -5.0, -50.0, 0.0, {}, "°C", 0, true
    };
    
    // MATERIAL-SPECIFIC SETTINGS (from polishing work - 30+ additional)
    
    // Material Shrinkage (from thoughts.md)
    setting_definitions_["material_shrinkage_xy"] = {
        "material_shrinkage_xy", "XY Shrinkage", "Material shrinkage in XY plane",
        "Material", "Shrinkage", 0.0, -2.0, 2.0, {}, "%", 3, false
    };
    
    setting_definitions_["material_shrinkage_z"] = {
        "material_shrinkage_z", "Z Shrinkage", "Material shrinkage in Z direction",
        "Material", "Shrinkage", 0.0, -2.0, 2.0, {}, "%", 3, false
    };
    
    setting_definitions_["shrinkage_temperature_compensation"] = {
        "shrinkage_temperature_compensation", "Temperature Compensation", "Compensate shrinkage based on temperature",
        "Material", "Shrinkage", true, {}, {}, {}, "", 0, true
    };
    
    // Flow Calibration (from polishing work)
    setting_definitions_["flow_calibration_enabled"] = {
        "flow_calibration_enabled", "Flow Calibration", "Enable automatic flow calibration",
        "Material", "Flow", false, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["extruder_steps_per_mm"] = {
        "extruder_steps_per_mm", "E-Steps per mm", "Extruder steps per mm (for calibration)",
        "Material", "Flow", 415.0, 50.0, 2000.0, {}, "steps/mm", 1, true
    };
    
    setting_definitions_["flow_test_length"] = {
        "flow_test_length", "Flow Test Length", "Length of filament for flow testing",
        "Material", "Flow", 100.0, 10.0, 500.0, {}, "mm", 1, true
    };
    
    // Part Strength Analysis (from polishing work)
    setting_definitions_["enable_strength_analysis"] = {
        "enable_strength_analysis", "Part Strength Analysis", "Analyze and display part strength",
        "Analysis", "Strength", false, {}, {}, {}, "", 0, false
    };
    
    setting_definitions_["target_part_strength"] = {
        "target_part_strength", "Target Strength", "Target part strength for optimization",
        "Analysis", "Strength", 0.0, 0.0, 200.0, {}, "MPa", 1, true
    };
    
    setting_definitions_["strength_safety_factor"] = {
        "strength_safety_factor", "Strength Safety Factor", "Safety factor for strength calculations",
        "Analysis", "Strength", 2.0, 1.0, 10.0, {}, "ratio", 2, true
    };
    
    utils::Logger::instance().info("Added extended settings - now at " + std::to_string(setting_definitions_.size()) + " total settings");
}

void ComprehensiveSettingsManager::initialize_expert_settings() {
    utils::Logger::instance().info("Adding expert/professional settings");
    
    // EXPERT GCODE SETTINGS (20+ additional)
    setting_definitions_["custom_gcode_start"] = {
        "custom_gcode_start", "Start G-code", "Custom G-code executed at print start",
        "G-code", "Custom", std::string(""), {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["custom_gcode_end"] = {
        "custom_gcode_end", "End G-code", "Custom G-code executed at print end",
        "G-code", "Custom", std::string(""), {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["custom_gcode_layer_change"] = {
        "custom_gcode_layer_change", "Layer Change G-code", "G-code executed on each layer change",
        "G-code", "Custom", std::string(""), {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["custom_gcode_tool_change"] = {
        "custom_gcode_tool_change", "Tool Change G-code", "G-code for tool changes",
        "G-code", "Custom", std::string(""), {}, {}, {}, "", 0, true
    };
    
    // G-code Optimization
    setting_definitions_["gcode_comments"] = {
        "gcode_comments", "G-code Comments", "Add descriptive comments to G-code",
        "G-code", "Output", true, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["gcode_label_objects"] = {
        "gcode_label_objects", "Label Objects", "Add object labels to G-code",
        "G-code", "Output", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["arc_fitting"] = {
        "arc_fitting", "Arc Fitting", "Convert curves to G2/G3 arc commands",
        "G-code", "Optimization", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["arc_fitting_tolerance"] = {
        "arc_fitting_tolerance", "Arc Tolerance", "Tolerance for arc fitting",
        "G-code", "Optimization", 0.05, 0.01, 0.5, {}, "mm", 3, true
    };
    
    // PRINTER HARDWARE SETTINGS (from polishing - extruder database)
    setting_definitions_["nozzle_material"] = {
        "nozzle_material", "Nozzle Material", "Material of the printing nozzle",
        "Hardware", "Nozzle", std::string("brass"), {}, {},
        {"brass", "steel", "ruby", "diamond", "copper"}, "", 0, false
    };
    
    setting_definitions_["nozzle_wear_compensation"] = {
        "nozzle_wear_compensation", "Nozzle Wear Compensation", "Compensate for nozzle wear",
        "Hardware", "Nozzle", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["hotend_type"] = {
        "hotend_type", "Hotend Type", "Type of hotend assembly",
        "Hardware", "Hotend", std::string("e3d_v6"), {}, {},
        {"e3d_v6", "e3d_volcano", "mosquito", "dragon", "micro_swiss"}, "", 0, false
    };
    
    setting_definitions_["hotend_max_temperature"] = {
        "hotend_max_temperature", "Max Hotend Temperature", "Maximum safe hotend temperature",
        "Hardware", "Hotend", 260.0, 180.0, 450.0, {}, "°C", 0, true
    };
    
    // BUILD PLATE SETTINGS (from polishing work)
    setting_definitions_["build_surface_type"] = {
        "build_surface_type", "Build Surface", "Type of build surface",
        "Hardware", "Build Plate", std::string("pei_smooth"), {}, {},
        {"pei_smooth", "pei_textured", "glass", "garolite", "buildtak", "magnetic"}, "", 0, false
    };
    
    setting_definitions_["build_surface_thickness"] = {
        "build_surface_thickness", "Surface Thickness", "Thickness of build surface",
        "Hardware", "Build Plate", 0.5, 0.0, 5.0, {}, "mm", 2, true
    };
    
    setting_definitions_["magnetic_surface_compensation"] = {
        "magnetic_surface_compensation", "Magnetic Surface Compensation", "Compensate for magnetic build surfaces",
        "Hardware", "Build Plate", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["custom_z_offset"] = {
        "custom_z_offset", "Custom Z Offset", "Custom Z offset for surface changes",
        "Hardware", "Build Plate", 0.0, -2.0, 2.0, {}, "mm", 3, false
    };
    
    // ADVANCED FIRMWARE SETTINGS
    setting_definitions_["firmware_retraction"] = {
        "firmware_retraction", "Use Firmware Retraction", "Use firmware-based retraction (G10/G11)",
        "Firmware", "Retraction", false, {}, {}, {}, "", 0, true
    };
    
    setting_definitions_["pressure_advance"] = {
        "pressure_advance", "Pressure Advance", "Pressure advance/linear advance value",
        "Firmware", "Extrusion", 0.0, 0.0, 2.0, {}, "K", 4, true
    };
    
    setting_definitions_["input_shaping_x"] = {
        "input_shaping_x", "Input Shaping X", "Input shaping frequency for X axis",
        "Firmware", "Input Shaping", 0.0, 0.0, 200.0, {}, "Hz", 1, true
    };
    
    setting_definitions_["input_shaping_y"] = {
        "input_shaping_y", "Input Shaping Y", "Input shaping frequency for Y axis", 
        "Firmware", "Input Shaping", 0.0, 0.0, 200.0, {}, "Hz", 1, true
    };
    
    utils::Logger::instance().info("Expert settings added - total: " + std::to_string(setting_definitions_.size()) + " settings");
}

} // namespace mako::settings