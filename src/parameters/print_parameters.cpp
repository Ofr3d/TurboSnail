#include "print_parameters.hpp"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <cmath>

namespace mako {
namespace parameters {

PrintParameterManager::PrintParameterManager() {
    initializeParameters();
    setupParameterGroups();
}

void PrintParameterManager::initializeParameters() {
    defineLayerParameters();
    defineInfillParameters();
    defineSupportParameters();
    defineBedAdhesionParameters();
    defineSpeedParameters();
    defineCoolingParameters();
    defineSeamParameters();
    defineVariableLayerParameters();
    defineIroningParameters();
    defineModifierParameters();
    defineBridgingParameters();
    defineSequencingParameters();
    defineFlowCalibrationParameters();
    definePostProcessingParameters();
    defineMacroParameters();
}

void PrintParameterManager::defineLayerParameters() {
    // Layer height - The most fundamental parameter
    ParameterDef layer_height;
    layer_height.key = "layer_height";
    layer_height.display_name = "Layer Height";
    layer_height.description = "The height of each printed layer. Lower values increase quality but print time.";
    layer_height.tooltip = "Typical range: 0.1-0.3mm for 0.4mm nozzle";
    layer_height.type = ParameterType::DISTANCE;
    layer_height.default_value = 0.2;
    layer_height.min_value = 0.05;
    layer_height.max_value = 0.5;
    layer_height.unit = "mm";
    layer_height.decimal_places = 2;
    parameter_definitions_["layer_height"] = layer_height;
    
    // First layer height
    ParameterDef first_layer_height;
    first_layer_height.key = "first_layer_height";
    first_layer_height.display_name = "First Layer Height";
    first_layer_height.description = "Height of the first layer for better bed adhesion. Usually thicker than normal layers.";
    first_layer_height.tooltip = "Typically 150-200% of normal layer height";
    first_layer_height.type = ParameterType::DISTANCE;
    first_layer_height.default_value = 0.3;
    first_layer_height.min_value = 0.1;
    first_layer_height.max_value = 1.0;
    first_layer_height.unit = "mm";
    parameter_definitions_["first_layer_height"] = first_layer_height;
    
    // Adaptive layers
    ParameterDef adaptive_layers;
    adaptive_layers.key = "adaptive_layers";
    adaptive_layers.display_name = "Adaptive Layers";
    adaptive_layers.description = "Automatically vary layer height based on model geometry for optimal quality/speed balance.";
    adaptive_layers.tooltip = "Reduces layer height on curves, increases on straight sections";
    adaptive_layers.type = ParameterType::BOOLEAN;
    adaptive_layers.default_value = false;
    adaptive_layers.is_advanced = true;
    parameter_definitions_["adaptive_layers"] = adaptive_layers;
    
    // Top solid layers
    ParameterDef top_solid_layers;
    top_solid_layers.key = "top_solid_layers";
    top_solid_layers.display_name = "Top Solid Layers";
    top_solid_layers.description = "Number of solid layers on top surfaces. More layers = smoother top surface.";
    top_solid_layers.tooltip = "3-5 layers typical for good surface quality";
    top_solid_layers.type = ParameterType::INTEGER;
    top_solid_layers.default_value = 3;
    top_solid_layers.min_value = 0;
    top_solid_layers.max_value = 20;
    parameter_definitions_["top_solid_layers"] = top_solid_layers;
    
    // Bottom solid layers
    ParameterDef bottom_solid_layers;
    bottom_solid_layers.key = "bottom_solid_layers";
    bottom_solid_layers.display_name = "Bottom Solid Layers";
    bottom_solid_layers.description = "Number of solid layers on bottom surfaces for structural integrity.";
    bottom_solid_layers.tooltip = "3-4 layers typical for good bottom surface";
    bottom_solid_layers.type = ParameterType::INTEGER;
    bottom_solid_layers.default_value = 3;
    bottom_solid_layers.min_value = 0;
    bottom_solid_layers.max_value = 20;
    parameter_definitions_["bottom_solid_layers"] = bottom_solid_layers;
}

void PrintParameterManager::defineInfillParameters() {
    // Infill density - Critical for strength vs speed balance
    ParameterDef infill_density;
    infill_density.key = "infill_density";
    infill_density.display_name = "Infill Density";
    infill_density.description = "Percentage of internal volume filled with material. Higher = stronger but slower.";
    infill_density.tooltip = "10-20% general purpose, 40%+ for functional parts";
    infill_density.type = ParameterType::PERCENTAGE;
    infill_density.default_value = 20.0;
    infill_density.min_value = 0.0;
    infill_density.max_value = 100.0;
    infill_density.unit = "%";
    parameter_definitions_["infill_density"] = infill_density;
    
    // Infill pattern
    ParameterDef infill_pattern;
    infill_pattern.key = "infill_pattern";
    infill_pattern.display_name = "Infill Pattern";
    infill_pattern.description = "Internal structure pattern affecting strength, print speed, and material usage.";
    infill_pattern.tooltip = "Grid=balanced, Honeycomb=strong, Lightning=fast";
    infill_pattern.type = ParameterType::ENUM;
    infill_pattern.default_value = std::string("grid");
    infill_pattern.enum_options = {
        "line", "grid", "triangular", "stars", "cubic", "honeycomb",
        "3dhoneycomb", "gyroid", "hilbert_curve", "lightning", "adaptive_cubic"
    };
    parameter_definitions_["infill_pattern"] = infill_pattern;
    
    // Gradual infill
    ParameterDef gradual_infill;
    gradual_infill.key = "gradual_infill";
    gradual_infill.display_name = "Gradual Infill";
    gradual_infill.description = "Gradually reduce infill density towards the center for material savings.";
    gradual_infill.tooltip = "Maintains surface quality while reducing material usage";
    gradual_infill.type = ParameterType::BOOLEAN;
    gradual_infill.default_value = false;
    gradual_infill.is_advanced = true;
    parameter_definitions_["gradual_infill"] = gradual_infill;
    
    // Infill overlap
    ParameterDef infill_overlap;
    infill_overlap.key = "infill_overlap";
    infill_overlap.display_name = "Infill Overlap";
    infill_overlap.description = "How much infill overlaps with perimeters for better bonding.";
    infill_overlap.tooltip = "15-25% typical for good bonding";
    infill_overlap.type = ParameterType::PERCENTAGE;
    infill_overlap.default_value = 25.0;
    infill_overlap.min_value = 0.0;
    infill_overlap.max_value = 50.0;
    infill_overlap.unit = "%";
    infill_overlap.is_advanced = true;
    parameter_definitions_["infill_overlap"] = infill_overlap;
}

void PrintParameterManager::defineSupportParameters() {
    // Generate supports - Master enable
    ParameterDef generate_supports;
    generate_supports.key = "generate_supports";
    generate_supports.display_name = "Generate Supports";
    generate_supports.description = "Automatically generate support structures for overhanging geometry.";
    generate_supports.tooltip = "Required for overhangs steeper than 45-60°";
    generate_supports.type = ParameterType::BOOLEAN;
    generate_supports.default_value = true;
    parameter_definitions_["generate_supports"] = generate_supports;
    
    // Support angle threshold
    ParameterDef support_angle;
    support_angle.key = "support_angle";
    support_angle.display_name = "Support Overhang Threshold";
    support_angle.description = "Maximum overhang angle that can print without supports.";
    support_angle.tooltip = "45° typical, lower = more supports, higher = fewer supports";
    support_angle.type = ParameterType::ANGLE;
    support_angle.default_value = 45.0;
    support_angle.min_value = 10.0;
    support_angle.max_value = 85.0;
    support_angle.unit = "°";
    support_angle.depends_on = {"generate_supports"};
    support_angle.enable_condition = "generate_supports == true";
    parameter_definitions_["support_angle"] = support_angle;
    
    // Support density
    ParameterDef support_density;
    support_density.key = "support_density";
    support_density.display_name = "Support Density";
    support_density.description = "Density of support structure infill. Higher = stronger but harder to remove.";
    support_density.tooltip = "10-20% typical, 15% balanced strength/removability";
    support_density.type = ParameterType::PERCENTAGE;
    support_density.default_value = 15.0;
    support_density.min_value = 5.0;
    support_density.max_value = 50.0;
    support_density.unit = "%";
    support_density.depends_on = {"generate_supports"};
    parameter_definitions_["support_density"] = support_density;
    
    // Tree supports
    ParameterDef tree_supports;
    tree_supports.key = "tree_supports";
    tree_supports.display_name = "Tree Supports";
    tree_supports.description = "Organic tree-like supports that use less material and are easier to remove.";
    tree_supports.tooltip = "Better for complex organic shapes, may be slower to generate";
    tree_supports.type = ParameterType::BOOLEAN;
    tree_supports.default_value = false;
    tree_supports.depends_on = {"generate_supports"};
    tree_supports.is_advanced = true;
    parameter_definitions_["tree_supports"] = tree_supports;
    
    // Support interface layers
    ParameterDef support_interface_layers;
    support_interface_layers.key = "support_interface_layers";
    support_interface_layers.display_name = "Support Interface Layers";
    support_interface_layers.description = "Dense interface layers between support and object for better surface quality.";
    support_interface_layers.tooltip = "3-4 layers typical for smooth undersides";
    support_interface_layers.type = ParameterType::INTEGER;
    support_interface_layers.default_value = 3;
    support_interface_layers.min_value = 0;
    support_interface_layers.max_value = 10;
    support_interface_layers.depends_on = {"generate_supports"};
    parameter_definitions_["support_interface_layers"] = support_interface_layers;
    
    // Support Z distance
    ParameterDef support_z_distance;
    support_z_distance.key = "support_z_distance";
    support_z_distance.display_name = "Support Z Distance";
    support_z_distance.description = "Vertical gap between support top and object bottom for easy removal.";
    support_z_distance.tooltip = "0.2mm typical, one layer height";
    support_z_distance.type = ParameterType::DISTANCE;
    support_z_distance.default_value = 0.2;
    support_z_distance.min_value = 0.0;
    support_z_distance.max_value = 1.0;
    support_z_distance.unit = "mm";
    support_z_distance.depends_on = {"generate_supports"};
    support_z_distance.is_advanced = true;
    parameter_definitions_["support_z_distance"] = support_z_distance;
}

void PrintParameterManager::defineBedAdhesionParameters() {
    // Bed adhesion type
    ParameterDef bed_adhesion_type;
    bed_adhesion_type.key = "bed_adhesion_type";
    bed_adhesion_type.display_name = "Bed Adhesion Type";
    bed_adhesion_type.description = "Method used to improve first layer adhesion to the print bed.";
    bed_adhesion_type.tooltip = "Skirt=outline only, Brim=adhesion helper, Raft=printed platform";
    bed_adhesion_type.type = ParameterType::ENUM;
    bed_adhesion_type.default_value = std::string("skirt");
    bed_adhesion_type.enum_options = {"none", "skirt", "brim", "raft"};
    parameter_definitions_["bed_adhesion_type"] = bed_adhesion_type;
    
    // Skirt loops
    ParameterDef skirt_loops;
    skirt_loops.key = "skirt_loops";
    skirt_loops.display_name = "Skirt Loops";
    skirt_loops.description = "Number of outline loops around the print for nozzle priming.";
    skirt_loops.tooltip = "1-2 loops sufficient for nozzle priming";
    skirt_loops.type = ParameterType::INTEGER;
    skirt_loops.default_value = 1;
    skirt_loops.min_value = 0;
    skirt_loops.max_value = 10;
    skirt_loops.enable_condition = "bed_adhesion_type == 'skirt'";
    parameter_definitions_["skirt_loops"] = skirt_loops;
    
    // Brim width
    ParameterDef brim_width;
    brim_width.key = "brim_width";
    brim_width.display_name = "Brim Width";
    brim_width.description = "Width of the brim around the object for better bed adhesion.";
    brim_width.tooltip = "5-10mm typical, more for parts with small contact area";
    brim_width.type = ParameterType::DISTANCE;
    brim_width.default_value = 5.0;
    brim_width.min_value = 0.0;
    brim_width.max_value = 50.0;
    brim_width.unit = "mm";
    brim_width.enable_condition = "bed_adhesion_type == 'brim'";
    parameter_definitions_["brim_width"] = brim_width;
    
    // Raft layers
    ParameterDef raft_layers;
    raft_layers.key = "raft_layers";
    raft_layers.display_name = "Raft Layers";
    raft_layers.description = "Number of raft layers beneath the object.";
    raft_layers.tooltip = "2-3 layers typical for raft stability";
    raft_layers.type = ParameterType::INTEGER;
    raft_layers.default_value = 2;
    raft_layers.min_value = 1;
    raft_layers.max_value = 10;
    raft_layers.enable_condition = "bed_adhesion_type == 'raft'";
    parameter_definitions_["raft_layers"] = raft_layers;
    
    // First layer bed temperature
    ParameterDef first_layer_bed_temp;
    first_layer_bed_temp.key = "first_layer_bed_temperature";
    first_layer_bed_temp.display_name = "First Layer Bed Temperature";
    first_layer_bed_temp.description = "Bed temperature for the first layer, often higher for better adhesion.";
    first_layer_bed_temp.tooltip = "5-10°C higher than normal bed temperature";
    first_layer_bed_temp.type = ParameterType::TEMPERATURE;
    first_layer_bed_temp.default_value = 60.0;
    first_layer_bed_temp.min_value = 0.0;
    first_layer_bed_temp.max_value = 150.0;
    first_layer_bed_temp.unit = "°C";
    parameter_definitions_["first_layer_bed_temperature"] = first_layer_bed_temp;
}

void PrintParameterManager::defineSpeedParameters() {
    // Print speed - Master speed setting
    ParameterDef print_speed;
    print_speed.key = "print_speed";
    print_speed.display_name = "Print Speed";
    print_speed.description = "Default speed for most printing moves. Balance between quality and print time.";
    print_speed.tooltip = "30-60mm/s typical, higher speeds may reduce quality";
    print_speed.type = ParameterType::SPEED;
    print_speed.default_value = 50.0;
    print_speed.min_value = 5.0;
    print_speed.max_value = 300.0;
    print_speed.unit = "mm/s";
    parameter_definitions_["print_speed"] = print_speed;
    
    // First layer speed
    ParameterDef first_layer_speed;
    first_layer_speed.key = "first_layer_speed";
    first_layer_speed.display_name = "First Layer Speed";
    first_layer_speed.description = "Slower speed for first layer to ensure good bed adhesion.";
    first_layer_speed.tooltip = "50% of normal print speed typical";
    first_layer_speed.type = ParameterType::SPEED;
    first_layer_speed.default_value = 25.0;
    first_layer_speed.min_value = 5.0;
    first_layer_speed.max_value = 100.0;
    first_layer_speed.unit = "mm/s";
    parameter_definitions_["first_layer_speed"] = first_layer_speed;
    
    // Perimeter speed
    ParameterDef perimeter_speed;
    perimeter_speed.key = "perimeter_speed";
    perimeter_speed.display_name = "Perimeter Speed";
    perimeter_speed.description = "Speed for outer walls. Slower speeds improve surface quality.";
    perimeter_speed.tooltip = "80-90% of print speed for quality";
    perimeter_speed.type = ParameterType::SPEED;
    perimeter_speed.default_value = 45.0;
    perimeter_speed.min_value = 5.0;
    perimeter_speed.max_value = 200.0;
    perimeter_speed.unit = "mm/s";
    parameter_definitions_["perimeter_speed"] = perimeter_speed;
    
    // Infill speed
    ParameterDef infill_speed;
    infill_speed.key = "infill_speed";
    infill_speed.display_name = "Infill Speed";
    infill_speed.description = "Speed for infill printing. Can be faster since quality is less critical.";
    infill_speed.tooltip = "120% of print speed acceptable for infill";
    infill_speed.type = ParameterType::SPEED;
    infill_speed.default_value = 60.0;
    infill_speed.min_value = 5.0;
    infill_speed.max_value = 300.0;
    infill_speed.unit = "mm/s";
    parameter_definitions_["infill_speed"] = infill_speed;
    
    // Travel speed
    ParameterDef travel_speed;
    travel_speed.key = "travel_speed";
    travel_speed.display_name = "Travel Speed";
    travel_speed.description = "Speed for non-printing moves. Faster reduces print time.";
    travel_speed.tooltip = "120-200mm/s typical, limited by printer mechanics";
    travel_speed.type = ParameterType::SPEED;
    travel_speed.default_value = 150.0;
    travel_speed.min_value = 10.0;
    travel_speed.max_value = 500.0;
    travel_speed.unit = "mm/s";
    parameter_definitions_["travel_speed"] = travel_speed;
    
    // Bridge speed
    ParameterDef bridge_speed;
    bridge_speed.key = "bridge_speed";
    bridge_speed.display_name = "Bridge Speed";
    bridge_speed.description = "Slower speed for bridging to allow material to cool and tension.";
    bridge_speed.tooltip = "25-35mm/s for good bridge quality";
    bridge_speed.type = ParameterType::SPEED;
    bridge_speed.default_value = 25.0;
    bridge_speed.min_value = 5.0;
    bridge_speed.max_value = 100.0;
    bridge_speed.unit = "mm/s";
    parameter_definitions_["bridge_speed"] = bridge_speed;
    
    // Default acceleration
    ParameterDef default_acceleration;
    default_acceleration.key = "default_acceleration";
    default_acceleration.display_name = "Default Acceleration";
    default_acceleration.description = "How quickly the printer accelerates to target speeds.";
    default_acceleration.tooltip = "1000mm/s² typical, higher may cause ringing";
    default_acceleration.type = ParameterType::DOUBLE;
    default_acceleration.default_value = 1000.0;
    default_acceleration.min_value = 100.0;
    default_acceleration.max_value = 10000.0;
    default_acceleration.unit = "mm/s²";
    default_acceleration.is_advanced = true;
    parameter_definitions_["default_acceleration"] = default_acceleration;
}

void PrintParameterManager::defineSeamParameters() {
    // Seam position - Critical for print quality
    ParameterDef seam_position;
    seam_position.key = "seam_position";
    seam_position.display_name = "Seam Position";
    seam_position.description = "Strategy for placing layer seams to minimize visibility.";
    seam_position.tooltip = "Aligned=straight line, Random=scattered, Sharpest corner=hide on edges";
    seam_position.type = ParameterType::ENUM;
    seam_position.default_value = std::string("aligned");
    seam_position.enum_options = {"aligned", "nearest", "sharpest_corner", "random", "rear", "custom"};
    parameter_definitions_["seam_position"] = seam_position;
    
    // Seam scarf enabled - THE critical quality feature
    ParameterDef seam_scarf_enabled;
    seam_scarf_enabled.key = "seam_scarf_enabled";
    seam_scarf_enabled.display_name = "Enable Seam Scarf";
    seam_scarf_enabled.description = "Gradually transition layer height and width at seams to make them invisible.";
    seam_scarf_enabled.tooltip = "Essential for high-quality surface finish - eliminates visible seam lines";
    seam_scarf_enabled.type = ParameterType::BOOLEAN;
    seam_scarf_enabled.default_value = true;
    parameter_definitions_["seam_scarf_enabled"] = seam_scarf_enabled;
    
    // Scarf height transition
    ParameterDef scarf_height_transition;
    scarf_height_transition.key = "scarf_height_transition";
    scarf_height_transition.display_name = "Scarf Height Transition";
    scarf_height_transition.description = "Vertical distance over which layer height gradually transitions at seams.";
    scarf_height_transition.tooltip = "0.1-0.2mm typical - longer = smoother but more processing time";
    scarf_height_transition.type = ParameterType::DISTANCE;
    scarf_height_transition.default_value = 0.1;
    scarf_height_transition.min_value = 0.05;
    scarf_height_transition.max_value = 0.5;
    scarf_height_transition.unit = "mm";
    scarf_height_transition.depends_on = {"seam_scarf_enabled"};
    scarf_height_transition.enable_condition = "seam_scarf_enabled == true";
    parameter_definitions_["scarf_height_transition"] = scarf_height_transition;
    
    // Scarf width transition
    ParameterDef scarf_width_transition;
    scarf_width_transition.key = "scarf_width_transition";
    scarf_width_transition.display_name = "Scarf Width Transition";
    scarf_width_transition.description = "Horizontal distance over which line width gradually transitions at seams.";
    scarf_width_transition.tooltip = "0.1-0.3mm typical - creates smooth width blending";
    scarf_width_transition.type = ParameterType::DISTANCE;
    scarf_width_transition.default_value = 0.2;
    scarf_width_transition.min_value = 0.05;
    scarf_width_transition.max_value = 0.5;
    scarf_width_transition.unit = "mm";
    scarf_width_transition.depends_on = {"seam_scarf_enabled"};
    parameter_definitions_["scarf_width_transition"] = scarf_width_transition;
    
    // Scarf speed reduction
    ParameterDef scarf_speed_reduction;
    scarf_speed_reduction.key = "scarf_speed_reduction";
    scarf_speed_reduction.display_name = "Scarf Speed Reduction";
    scarf_speed_reduction.description = "Speed reduction during scarf transition for better quality.";
    scarf_speed_reduction.tooltip = "0.7 = 70% of normal speed - slower = smoother transition";
    scarf_speed_reduction.type = ParameterType::DOUBLE;
    scarf_speed_reduction.default_value = 0.7;
    scarf_speed_reduction.min_value = 0.3;
    scarf_speed_reduction.max_value = 1.0;
    scarf_speed_reduction.depends_on = {"seam_scarf_enabled"};
    scarf_speed_reduction.is_advanced = true;
    parameter_definitions_["scarf_speed_reduction"] = scarf_speed_reduction;
    
    // Scarf profile type
    ParameterDef scarf_profile;
    scarf_profile.key = "scarf_profile";
    scarf_profile.display_name = "Scarf Profile";
    scarf_profile.description = "Mathematical curve used for scarf transition.";
    scarf_profile.tooltip = "Smooth = S-curve, Linear = straight, Exponential = quick start/slow end";
    scarf_profile.type = ParameterType::ENUM;
    scarf_profile.default_value = std::string("smooth");
    scarf_profile.enum_options = {"linear", "smooth", "exponential"};
    scarf_profile.depends_on = {"seam_scarf_enabled"};
    scarf_profile.is_advanced = true;
    parameter_definitions_["scarf_profile"] = scarf_profile;
    
    // Seam gap control
    ParameterDef seam_gap_enabled;
    seam_gap_enabled.key = "seam_gap_enabled";
    seam_gap_enabled.display_name = "Enable Seam Gap Control";
    seam_gap_enabled.description = "Intelligently manage gaps and overlaps at seam locations.";
    seam_gap_enabled.tooltip = "Prevents gaps and blobs at layer start/end points";
    seam_gap_enabled.type = ParameterType::BOOLEAN;
    seam_gap_enabled.default_value = true;
    parameter_definitions_["seam_gap_enabled"] = seam_gap_enabled;
    
    // Seam wipe distance
    ParameterDef seam_wipe_distance;
    seam_wipe_distance.key = "seam_wipe_distance";
    seam_wipe_distance.display_name = "Seam Wipe Distance";
    seam_wipe_distance.description = "Distance to travel along perimeter after completing seam for cleanup.";
    seam_wipe_distance.tooltip = "1-3mm typical - longer = cleaner seam but slower printing";
    seam_wipe_distance.type = ParameterType::DISTANCE;
    seam_wipe_distance.default_value = 2.0;
    seam_wipe_distance.min_value = 0.0;
    seam_wipe_distance.max_value = 10.0;
    seam_wipe_distance.unit = "mm";
    seam_wipe_distance.depends_on = {"seam_gap_enabled"};
    parameter_definitions_["seam_wipe_distance"] = seam_wipe_distance;
    
    // Z-hop during seams
    ParameterDef seam_z_hop;
    seam_z_hop.key = "seam_z_hop";
    seam_z_hop.display_name = "Seam Z-hop";
    seam_z_hop.description = "Lift nozzle slightly during seam transitions to prevent dragging.";
    seam_z_hop.tooltip = "Prevents nozzle from dragging across surface during seam moves";
    seam_z_hop.type = ParameterType::BOOLEAN;
    seam_z_hop.default_value = true;
    parameter_definitions_["seam_z_hop"] = seam_z_hop;
    
    // Z-hop height
    ParameterDef seam_z_hop_height;
    seam_z_hop_height.key = "seam_z_hop_height";
    seam_z_hop_height.display_name = "Seam Z-hop Height";
    seam_z_hop_height.description = "Height to lift nozzle during seam transitions.";
    seam_z_hop_height.tooltip = "0.2mm typical - enough to clear surface without wasting time";
    seam_z_hop_height.type = ParameterType::DISTANCE;
    seam_z_hop_height.default_value = 0.2;
    seam_z_hop_height.min_value = 0.0;
    seam_z_hop_height.max_value = 2.0;
    seam_z_hop_height.unit = "mm";
    seam_z_hop_height.depends_on = {"seam_z_hop"};
    seam_z_hop_height.enable_condition = "seam_z_hop == true";
    parameter_definitions_["seam_z_hop_height"] = seam_z_hop_height;
    
    // Seam pressure control
    ParameterDef seam_pressure_advance;
    seam_pressure_advance.key = "seam_pressure_advance";
    seam_pressure_advance.display_name = "Seam Pressure Control";
    seam_pressure_advance.description = "Advanced pressure control during seam transitions.";
    seam_pressure_advance.tooltip = "Compensates for pressure buildup/release at seams";
    seam_pressure_advance.type = ParameterType::BOOLEAN;
    seam_pressure_advance.default_value = true;
    seam_pressure_advance.is_advanced = true;
    parameter_definitions_["seam_pressure_advance"] = seam_pressure_advance;
    
    // Seam painting
    ParameterDef seam_painting_enabled;
    seam_painting_enabled.key = "seam_painting_enabled";
    seam_painting_enabled.display_name = "Enable Seam Painting";
    seam_painting_enabled.description = "Allow manual control of seam placement through painting interface.";
    seam_painting_enabled.tooltip = "Paint seam locations or block areas where seams are not wanted";
    seam_painting_enabled.type = ParameterType::BOOLEAN;
    seam_painting_enabled.default_value = true;
    parameter_definitions_["seam_painting_enabled"] = seam_painting_enabled;
    
    // Corner preference
    ParameterDef seam_corner_preference;
    seam_corner_preference.key = "seam_corner_preference";
    seam_corner_preference.display_name = "Corner Preference";
    seam_corner_preference.description = "How strongly to prefer placing seams on sharp corners.";
    seam_corner_preference.tooltip = "1.0 = always corners, 0.0 = ignore corners, 0.5 = balanced";
    seam_corner_preference.type = ParameterType::DOUBLE;
    seam_corner_preference.default_value = 0.5;
    seam_corner_preference.min_value = 0.0;
    seam_corner_preference.max_value = 1.0;
    seam_corner_preference.is_advanced = true;
    parameter_definitions_["seam_corner_preference"] = seam_corner_preference;
}

void PrintParameterManager::defineCoolingParameters() {
    // Cooling enabled
    ParameterDef cooling_enabled;
    cooling_enabled.key = "cooling_enabled";
    cooling_enabled.display_name = "Enable Cooling Fan";
    cooling_enabled.description = "Use part cooling fan to solidify plastic quickly.";
    cooling_enabled.tooltip = "Essential for PLA, optional for ABS in enclosure";
    cooling_enabled.type = ParameterType::BOOLEAN;
    cooling_enabled.default_value = true;
    parameter_definitions_["cooling_enabled"] = cooling_enabled;
    
    // Maximum fan speed
    ParameterDef fan_speed_max;
    fan_speed_max.key = "fan_speed_max";
    fan_speed_max.display_name = "Maximum Fan Speed";
    fan_speed_max.description = "Maximum part cooling fan speed for most layers.";
    fan_speed_max.tooltip = "100% for PLA, 30-50% for ABS";
    fan_speed_max.type = ParameterType::PERCENTAGE;
    fan_speed_max.default_value = 100;
    fan_speed_max.min_value = 0;
    fan_speed_max.max_value = 100;
    fan_speed_max.unit = "%";
    fan_speed_max.depends_on = {"cooling_enabled"};
    fan_speed_max.enable_condition = "cooling_enabled == true";
    parameter_definitions_["fan_speed_max"] = fan_speed_max;
    
    // Minimum fan speed
    ParameterDef fan_speed_min;
    fan_speed_min.key = "fan_speed_min";
    fan_speed_min.display_name = "Minimum Fan Speed";
    fan_speed_min.description = "Minimum fan speed, used when cooling is not critical.";
    fan_speed_min.tooltip = "35% minimum for consistent airflow";
    fan_speed_min.type = ParameterType::PERCENTAGE;
    fan_speed_min.default_value = 35;
    fan_speed_min.min_value = 0;
    fan_speed_min.max_value = 100;
    fan_speed_min.unit = "%";
    fan_speed_min.depends_on = {"cooling_enabled"};
    fan_speed_min.is_advanced = true;
    parameter_definitions_["fan_speed_min"] = fan_speed_min;
    
    // Bridge fan speed
    ParameterDef bridge_fan_speed;
    bridge_fan_speed.key = "bridge_fan_speed";
    bridge_fan_speed.display_name = "Bridge Fan Speed";
    bridge_fan_speed.description = "Fan speed for bridging moves to quickly cool and tension filament.";
    bridge_fan_speed.tooltip = "100% recommended for best bridging";
    bridge_fan_speed.type = ParameterType::PERCENTAGE;
    bridge_fan_speed.default_value = 100;
    bridge_fan_speed.min_value = 0;
    bridge_fan_speed.max_value = 100;
    bridge_fan_speed.unit = "%";
    bridge_fan_speed.depends_on = {"cooling_enabled"};
    parameter_definitions_["bridge_fan_speed"] = bridge_fan_speed;
    
    // Layer time threshold
    ParameterDef slowdown_below_layer_time;
    slowdown_below_layer_time.key = "slowdown_below_layer_time";
    slowdown_below_layer_time.display_name = "Slow Down Below Layer Time";
    slowdown_below_layer_time.description = "Minimum time per layer. Print will slow down to allow cooling.";
    slowdown_below_layer_time.tooltip = "5-10 seconds prevents heat buildup on small layers";
    slowdown_below_layer_time.type = ParameterType::TIME;
    slowdown_below_layer_time.default_value = 5;
    slowdown_below_layer_time.min_value = 0;
    slowdown_below_layer_time.max_value = 60;
    slowdown_below_layer_time.unit = "s";
    slowdown_below_layer_time.is_advanced = true;
    parameter_definitions_["slowdown_below_layer_time"] = slowdown_below_layer_time;
    
    // Minimum print speed
    ParameterDef min_print_speed;
    min_print_speed.key = "min_print_speed";
    min_print_speed.display_name = "Minimum Print Speed";
    min_print_speed.description = "Lowest speed allowed when slowing down for layer cooling.";
    min_print_speed.tooltip = "10mm/s prevents extrusion issues";
    min_print_speed.type = ParameterType::SPEED;
    min_print_speed.default_value = 10;
    min_print_speed.min_value = 1;
    min_print_speed.max_value = 50;
    min_print_speed.unit = "mm/s";
    min_print_speed.is_advanced = true;
    parameter_definitions_["min_print_speed"] = min_print_speed;
}

void PrintParameterManager::defineVariableLayerParameters() {
    // Variable layer height enabled
    ParameterDef variable_layer_height_enabled;
    variable_layer_height_enabled.key = "variable_layer_height_enabled";
    variable_layer_height_enabled.display_name = "Variable Layer Height";
    variable_layer_height_enabled.description = "Enable variable layer height for optimal quality vs speed balance.";
    variable_layer_height_enabled.tooltip = "Automatically or manually vary layer height based on geometry";
    variable_layer_height_enabled.type = ParameterType::BOOLEAN;
    variable_layer_height_enabled.default_value = false;
    parameter_definitions_["variable_layer_height_enabled"] = variable_layer_height_enabled;
    
    // Smooth layer height
    ParameterDef smooth_layer_height;
    smooth_layer_height.key = "smooth_layer_height";
    smooth_layer_height.display_name = "Smooth Layer Height";
    smooth_layer_height.description = "Layer height for smooth, less detailed regions.";
    smooth_layer_height.tooltip = "Thicker layers for faster printing on flat surfaces";
    smooth_layer_height.type = ParameterType::DISTANCE;
    smooth_layer_height.default_value = 0.3;
    smooth_layer_height.min_value = 0.1;
    smooth_layer_height.max_value = 0.6;
    smooth_layer_height.unit = "mm";
    smooth_layer_height.depends_on = {"variable_layer_height_enabled"};
    parameter_definitions_["smooth_layer_height"] = smooth_layer_height;
    
    // Detailed layer height
    ParameterDef detailed_layer_height;
    detailed_layer_height.key = "detailed_layer_height";
    detailed_layer_height.display_name = "Detailed Layer Height";
    detailed_layer_height.description = "Layer height for detailed, high-quality regions.";
    detailed_layer_height.tooltip = "Thinner layers for better quality on curved surfaces";
    detailed_layer_height.type = ParameterType::DISTANCE;
    detailed_layer_height.default_value = 0.1;
    detailed_layer_height.min_value = 0.05;
    detailed_layer_height.max_value = 0.3;
    detailed_layer_height.unit = "mm";
    detailed_layer_height.depends_on = {"variable_layer_height_enabled"};
    parameter_definitions_["detailed_layer_height"] = detailed_layer_height;
}

void PrintParameterManager::defineIroningParameters() {
    // Ironing enabled
    ParameterDef ironing_enabled;
    ironing_enabled.key = "ironing_enabled";
    ironing_enabled.display_name = "Enable Ironing";
    ironing_enabled.description = "Enable ironing post-processing for mirror-finish top surfaces.";
    ironing_enabled.tooltip = "Creates ultra-smooth top surfaces by post-processing with heated nozzle";
    ironing_enabled.type = ParameterType::BOOLEAN;
    ironing_enabled.default_value = false;
    parameter_definitions_["ironing_enabled"] = ironing_enabled;
    
    // Ironing flow rate
    ParameterDef ironing_flow_rate;
    ironing_flow_rate.key = "ironing_flow_rate";
    ironing_flow_rate.display_name = "Ironing Flow Rate";
    ironing_flow_rate.description = "Material flow rate during ironing (very low for smoothing effect).";
    ironing_flow_rate.tooltip = "5-15% typical - just enough to fill micro-gaps";
    ironing_flow_rate.type = ParameterType::PERCENTAGE;
    ironing_flow_rate.default_value = 10.0;
    ironing_flow_rate.min_value = 0.0;
    ironing_flow_rate.max_value = 50.0;
    ironing_flow_rate.unit = "%";
    ironing_flow_rate.depends_on = {"ironing_enabled"};
    parameter_definitions_["ironing_flow_rate"] = ironing_flow_rate;
    
    // Ironing speed
    ParameterDef ironing_speed;
    ironing_speed.key = "ironing_speed";
    ironing_speed.display_name = "Ironing Speed";
    ironing_speed.description = "Speed for ironing passes (slow for best quality).";
    ironing_speed.tooltip = "15-25mm/s typical - slow for smooth finish";
    ironing_speed.type = ParameterType::SPEED;
    ironing_speed.default_value = 15.0;
    ironing_speed.min_value = 5.0;
    ironing_speed.max_value = 50.0;
    ironing_speed.unit = "mm/s";
    ironing_speed.depends_on = {"ironing_enabled"};
    parameter_definitions_["ironing_speed"] = ironing_speed;
    
    // Ironing line spacing
    ParameterDef ironing_line_spacing;
    ironing_line_spacing.key = "ironing_line_spacing";
    ironing_line_spacing.display_name = "Ironing Line Spacing";
    ironing_line_spacing.description = "Distance between ironing passes.";
    ironing_line_spacing.tooltip = "0.1mm typical - closer spacing = smoother finish";
    ironing_line_spacing.type = ParameterType::DISTANCE;
    ironing_line_spacing.default_value = 0.1;
    ironing_line_spacing.min_value = 0.05;
    ironing_line_spacing.max_value = 0.4;
    ironing_line_spacing.unit = "mm";
    ironing_line_spacing.depends_on = {"ironing_enabled"};
    parameter_definitions_["ironing_line_spacing"] = ironing_line_spacing;
}

void PrintParameterManager::defineModifierParameters() {
    // Modifier meshes enabled
    ParameterDef modifier_meshes_enabled;
    modifier_meshes_enabled.key = "modifier_meshes_enabled";
    modifier_meshes_enabled.display_name = "Enable Modifier Meshes";
    modifier_meshes_enabled.description = "Enable per-region setting overrides within objects.";
    modifier_meshes_enabled.tooltip = "Allows different print settings for different regions of the same object";
    modifier_meshes_enabled.type = ParameterType::BOOLEAN;
    modifier_meshes_enabled.default_value = true;
    parameter_definitions_["modifier_meshes_enabled"] = modifier_meshes_enabled;
    
    // Modifier painting enabled
    ParameterDef modifier_painting_enabled;
    modifier_painting_enabled.key = "modifier_painting_enabled";
    modifier_painting_enabled.display_name = "Enable Modifier Painting";
    modifier_painting_enabled.description = "Allow interactive painting of modifier regions.";
    modifier_painting_enabled.tooltip = "Paint different regions with different print settings";
    modifier_painting_enabled.type = ParameterType::BOOLEAN;
    modifier_painting_enabled.default_value = true;
    modifier_painting_enabled.depends_on = {"modifier_meshes_enabled"};
    parameter_definitions_["modifier_painting_enabled"] = modifier_painting_enabled;
    
    // Modifier brush size
    ParameterDef modifier_brush_size;
    modifier_brush_size.key = "modifier_brush_size";
    modifier_brush_size.display_name = "Modifier Brush Size";
    modifier_brush_size.description = "Brush size for painting modifier regions.";
    modifier_brush_size.tooltip = "Larger brush for faster painting, smaller for precision";
    modifier_brush_size.type = ParameterType::DISTANCE;
    modifier_brush_size.default_value = 5.0;
    modifier_brush_size.min_value = 1.0;
    modifier_brush_size.max_value = 20.0;
    modifier_brush_size.unit = "mm";
    modifier_brush_size.depends_on = {"modifier_painting_enabled"};
    parameter_definitions_["modifier_brush_size"] = modifier_brush_size;
}

void PrintParameterManager::defineBridgingParameters() {
    // Bridge detection enabled
    ParameterDef bridge_detection_enabled;
    bridge_detection_enabled.key = "bridge_detection_enabled";
    bridge_detection_enabled.display_name = "Enable Bridge Detection";
    bridge_detection_enabled.description = "Automatically detect and optimize bridge printing.";
    bridge_detection_enabled.tooltip = "Automatically finds bridges and applies optimal settings";
    bridge_detection_enabled.type = ParameterType::BOOLEAN;
    bridge_detection_enabled.default_value = true;
    parameter_definitions_["bridge_detection_enabled"] = bridge_detection_enabled;
    
    // Bridge flow multiplier
    ParameterDef bridge_flow_multiplier;
    bridge_flow_multiplier.key = "bridge_flow_multiplier";
    bridge_flow_multiplier.display_name = "Bridge Flow Multiplier";
    bridge_flow_multiplier.description = "Flow rate adjustment for bridge printing.";
    bridge_flow_multiplier.tooltip = "0.95 typical - slightly less flow for better bridging";
    bridge_flow_multiplier.type = ParameterType::DOUBLE;
    bridge_flow_multiplier.default_value = 0.95;
    bridge_flow_multiplier.min_value = 0.5;
    bridge_flow_multiplier.max_value = 1.5;
    bridge_flow_multiplier.depends_on = {"bridge_detection_enabled"};
    parameter_definitions_["bridge_flow_multiplier"] = bridge_flow_multiplier;
    
    // Optimize bridge direction
    ParameterDef optimize_bridge_direction;
    optimize_bridge_direction.key = "optimize_bridge_direction";
    optimize_bridge_direction.display_name = "Optimize Bridge Direction";
    optimize_bridge_direction.description = "Automatically choose optimal bridge printing direction.";
    optimize_bridge_direction.tooltip = "Chooses shortest or strongest bridge direction automatically";
    optimize_bridge_direction.type = ParameterType::BOOLEAN;
    optimize_bridge_direction.default_value = true;
    optimize_bridge_direction.depends_on = {"bridge_detection_enabled"};
    parameter_definitions_["optimize_bridge_direction"] = optimize_bridge_direction;
}

void PrintParameterManager::defineSequencingParameters() {
    // Print sequence
    ParameterDef print_sequence;
    print_sequence.key = "print_sequence";
    print_sequence.display_name = "Print Sequence";
    print_sequence.description = "Order in which multiple objects are printed.";
    print_sequence.tooltip = "All at once=fastest, One at a time=best quality for tall objects";
    print_sequence.type = ParameterType::ENUM;
    print_sequence.default_value = std::string("all_at_once");
    print_sequence.enum_options = {"all_at_once", "one_at_a_time", "by_region"};
    parameter_definitions_["print_sequence"] = print_sequence;
    
    // Collision detection
    ParameterDef collision_detection;
    collision_detection.key = "collision_detection";
    collision_detection.display_name = "Enable Collision Detection";
    collision_detection.description = "Check for potential collisions during printing.";
    collision_detection.tooltip = "Prevents crashes when printing multiple objects";
    collision_detection.type = ParameterType::BOOLEAN;
    collision_detection.default_value = true;
    parameter_definitions_["collision_detection"] = collision_detection;
    
    // Extruder clearance radius
    ParameterDef extruder_clearance_radius;
    extruder_clearance_radius.key = "extruder_clearance_radius";
    extruder_clearance_radius.display_name = "Extruder Clearance Radius";
    extruder_clearance_radius.description = "Required clearance around extruder for collision avoidance.";
    extruder_clearance_radius.tooltip = "Diameter of extruder assembly for collision checking";
    extruder_clearance_radius.type = ParameterType::DISTANCE;
    extruder_clearance_radius.default_value = 20.0;
    extruder_clearance_radius.min_value = 10.0;
    extruder_clearance_radius.max_value = 100.0;
    extruder_clearance_radius.unit = "mm";
    extruder_clearance_radius.depends_on = {"collision_detection"};
    parameter_definitions_["extruder_clearance_radius"] = extruder_clearance_radius;
}

void PrintParameterManager::defineFlowCalibrationParameters() {
    // Auto flow calibration
    ParameterDef auto_flow_calibration;
    auto_flow_calibration.key = "auto_flow_calibration";
    auto_flow_calibration.display_name = "Auto Flow Calibration";
    auto_flow_calibration.description = "Automatically calibrate flow rate for optimal extrusion.";
    auto_flow_calibration.tooltip = "Generates calibration patterns to optimize flow settings";
    auto_flow_calibration.type = ParameterType::BOOLEAN;
    auto_flow_calibration.default_value = false;
    auto_flow_calibration.is_advanced = true;
    parameter_definitions_["auto_flow_calibration"] = auto_flow_calibration;
    
    // Generate calibration tower
    ParameterDef generate_calibration_tower;
    generate_calibration_tower.key = "generate_calibration_tower";
    generate_calibration_tower.display_name = "Generate Calibration Tower";
    generate_calibration_tower.description = "Generate flow calibration tower for testing.";
    generate_calibration_tower.tooltip = "Creates tower with different flow rates for testing";
    generate_calibration_tower.type = ParameterType::BOOLEAN;
    generate_calibration_tower.default_value = false;
    generate_calibration_tower.depends_on = {"auto_flow_calibration"};
    generate_calibration_tower.is_advanced = true;
    parameter_definitions_["generate_calibration_tower"] = generate_calibration_tower;
    
    // Calibrate pressure advance
    ParameterDef calibrate_pressure_advance;
    calibrate_pressure_advance.key = "calibrate_pressure_advance";
    calibrate_pressure_advance.display_name = "Calibrate Pressure Advance";
    calibrate_pressure_advance.description = "Generate pressure advance calibration pattern.";
    calibrate_pressure_advance.tooltip = "Creates test pattern to optimize pressure advance settings";
    calibrate_pressure_advance.type = ParameterType::BOOLEAN;
    calibrate_pressure_advance.default_value = false;
    calibrate_pressure_advance.is_advanced = true;
    parameter_definitions_["calibrate_pressure_advance"] = calibrate_pressure_advance;
    
    // Calibrate temperature
    ParameterDef calibrate_temperature;
    calibrate_temperature.key = "calibrate_temperature";
    calibrate_temperature.display_name = "Generate Temperature Tower";
    calibrate_temperature.description = "Generate temperature calibration tower.";
    calibrate_temperature.tooltip = "Creates tower with different temperatures for testing";
    calibrate_temperature.type = ParameterType::BOOLEAN;
    calibrate_temperature.default_value = false;
    calibrate_temperature.is_advanced = true;
    parameter_definitions_["calibrate_temperature"] = calibrate_temperature;
}

void PrintParameterManager::definePostProcessingParameters() {
    // Post processing enabled
    ParameterDef post_processing_enabled;
    post_processing_enabled.key = "post_processing_enabled";
    post_processing_enabled.display_name = "Enable Post-Processing";
    post_processing_enabled.description = "Enable post-processing scripts and integrations.";
    post_processing_enabled.tooltip = "Run scripts after slicing or integrate with external tools";
    post_processing_enabled.type = ParameterType::BOOLEAN;
    post_processing_enabled.default_value = false;
    post_processing_enabled.is_advanced = true;
    parameter_definitions_["post_processing_enabled"] = post_processing_enabled;
    
    // Advanced time estimation
    ParameterDef advanced_time_estimation;
    advanced_time_estimation.key = "advanced_time_estimation";
    advanced_time_estimation.display_name = "Advanced Time Estimation";
    advanced_time_estimation.description = "Use advanced algorithms for more accurate print time estimation.";
    advanced_time_estimation.tooltip = "Includes acceleration, jerk, and firmware limitations";
    advanced_time_estimation.type = ParameterType::BOOLEAN;
    advanced_time_estimation.default_value = true;
    parameter_definitions_["advanced_time_estimation"] = advanced_time_estimation;
    
    // Track material usage
    ParameterDef track_material_usage;
    track_material_usage.key = "track_material_usage";
    track_material_usage.display_name = "Track Material Usage";
    track_material_usage.description = "Track and report material usage statistics.";
    track_material_usage.tooltip = "Monitor filament consumption and costs over time";
    track_material_usage.type = ParameterType::BOOLEAN;
    track_material_usage.default_value = true;
    parameter_definitions_["track_material_usage"] = track_material_usage;
    
    // Cost calculation
    ParameterDef cost_calculation;
    cost_calculation.key = "cost_calculation";
    cost_calculation.display_name = "Calculate Print Cost";
    cost_calculation.description = "Calculate estimated cost for each print job.";
    cost_calculation.tooltip = "Includes material, electricity, and time costs";
    cost_calculation.type = ParameterType::BOOLEAN;
    cost_calculation.default_value = true;
    cost_calculation.depends_on = {"track_material_usage"};
    parameter_definitions_["cost_calculation"] = cost_calculation;
}

void PrintParameterManager::defineMacroParameters() {
    // Start G-code
    ParameterDef start_gcode;
    start_gcode.key = "start_gcode";
    start_gcode.display_name = "Start G-code";
    start_gcode.description = "G-code commands executed at the beginning of each print.";
    start_gcode.tooltip = "Include homing, heating, bed leveling, and purge sequences";
    start_gcode.type = ParameterType::STRING;
    start_gcode.default_value = std::string("");
    start_gcode.is_advanced = true;
    parameter_definitions_["start_gcode"] = start_gcode;
    
    // End G-code
    ParameterDef end_gcode;
    end_gcode.key = "end_gcode";
    end_gcode.display_name = "End G-code";
    end_gcode.description = "G-code commands executed at the end of each print.";
    end_gcode.tooltip = "Include cooling, motor disabling, and final positioning";
    end_gcode.type = ParameterType::STRING;
    end_gcode.default_value = std::string("");
    end_gcode.is_advanced = true;
    parameter_definitions_["end_gcode"] = end_gcode;
    
    // Layer change G-code
    ParameterDef layer_change_gcode;
    layer_change_gcode.key = "layer_change_gcode";
    layer_change_gcode.display_name = "Layer Change G-code";
    layer_change_gcode.description = "G-code commands executed before each layer change.";
    layer_change_gcode.tooltip = "Useful for progress notifications or layer-specific settings";
    layer_change_gcode.type = ParameterType::STRING;
    layer_change_gcode.default_value = std::string("");
    layer_change_gcode.is_advanced = true;
    parameter_definitions_["layer_change_gcode"] = layer_change_gcode;
    
    // Tool change G-code
    ParameterDef tool_change_gcode;
    tool_change_gcode.key = "tool_change_gcode";
    tool_change_gcode.display_name = "Tool Change G-code";
    tool_change_gcode.description = "G-code commands for tool changes in multi-extruder printers.";
    tool_change_gcode.tooltip = "Include purging, parking, and activation sequences";
    tool_change_gcode.type = ParameterType::STRING;
    tool_change_gcode.default_value = std::string("");
    tool_change_gcode.is_advanced = true;
    tool_change_gcode.compatible_printers = {"multi_extruder"};
    parameter_definitions_["tool_change_gcode"] = tool_change_gcode;
    
    // Pause print G-code
    ParameterDef pause_print_gcode;
    pause_print_gcode.key = "pause_print_gcode";
    pause_print_gcode.display_name = "Pause Print G-code";
    pause_print_gcode.description = "G-code commands to safely pause the print.";
    pause_print_gcode.tooltip = "Should park head and maintain temperatures";
    pause_print_gcode.type = ParameterType::STRING;
    pause_print_gcode.default_value = std::string("M25");
    pause_print_gcode.is_advanced = true;
    parameter_definitions_["pause_print_gcode"] = pause_print_gcode;
}

void PrintParameterManager::setupParameterGroups() {
    // Organize parameters into logical sections
    parameter_groups_["Layers"] = {
        "layer_height", "first_layer_height", "adaptive_layers",
        "top_solid_layers", "bottom_solid_layers"
    };
    
    parameter_groups_["Infill"] = {
        "infill_density", "infill_pattern", "gradual_infill", "infill_overlap"
    };
    
    parameter_groups_["Supports"] = {
        "generate_supports", "support_angle", "support_density", "tree_supports",
        "support_interface_layers", "support_z_distance"
    };
    
    parameter_groups_["Bed Adhesion"] = {
        "bed_adhesion_type", "skirt_loops", "brim_width", "raft_layers",
        "first_layer_bed_temperature"
    };
    
    parameter_groups_["Print Speed"] = {
        "print_speed", "first_layer_speed", "perimeter_speed", "infill_speed",
        "travel_speed", "bridge_speed", "default_acceleration"
    };
    
    parameter_groups_["Cooling"] = {
        "cooling_enabled", "fan_speed_max", "fan_speed_min", "bridge_fan_speed",
        "slowdown_below_layer_time", "min_print_speed"
    };
    
    parameter_groups_["Seam Quality"] = {
        "seam_position", "seam_scarf_enabled", "scarf_height_transition", "scarf_width_transition",
        "scarf_speed_reduction", "scarf_profile", "seam_gap_enabled", "seam_wipe_distance",
        "seam_z_hop", "seam_z_hop_height", "seam_pressure_advance", "seam_painting_enabled",
        "seam_corner_preference"
    };
    
    parameter_groups_["Machine Macros"] = {
        "start_gcode", "end_gcode", "layer_change_gcode", "tool_change_gcode",
        "pause_print_gcode"
    };
}

std::vector<std::string> PrintParameterManager::getParameterSections() const {
    return {"Layers", "Infill", "Supports", "Bed Adhesion", "Print Speed", "Cooling", "Seam Quality", "Machine Macros"};
}

std::vector<std::string> PrintParameterManager::getParametersInSection(const std::string& section) const {
    auto it = parameter_groups_.find(section);
    return (it != parameter_groups_.end()) ? it->second : std::vector<std::string>();
}

const ParameterDef* PrintParameterManager::getParameterDefinition(const std::string& key) const {
    auto it = parameter_definitions_.find(key);
    return (it != parameter_definitions_.end()) ? &it->second : nullptr;
}

bool PrintParameterManager::validateParameter(const std::string& key, const ParameterValue& value) const {
    const auto* def = getParameterDefinition(key);
    if (!def) return false;
    
    // Type validation
    switch (def->type) {
        case ParameterType::DOUBLE:
        case ParameterType::DISTANCE:
        case ParameterType::SPEED:
        case ParameterType::TEMPERATURE:
        case ParameterType::ANGLE:
            if (!std::holds_alternative<double>(value)) return false;
            break;
        case ParameterType::INTEGER:
        case ParameterType::PERCENTAGE:
        case ParameterType::TIME:
            if (!std::holds_alternative<int>(value)) return false;
            break;
        case ParameterType::BOOLEAN:
            if (!std::holds_alternative<bool>(value)) return false;
            break;
        case ParameterType::STRING:
        case ParameterType::ENUM:
            if (!std::holds_alternative<std::string>(value)) return false;
            break;
    }
    
    // Range validation for numeric types
    if (std::holds_alternative<double>(value)) {
        double val = std::get<double>(value);
        if (std::holds_alternative<double>(def->min_value)) {
            if (val < std::get<double>(def->min_value)) return false;
        }
        if (std::holds_alternative<double>(def->max_value)) {
            if (val > std::get<double>(def->max_value)) return false;
        }
    }
    
    if (std::holds_alternative<int>(value)) {
        int val = std::get<int>(value);
        if (std::holds_alternative<int>(def->min_value)) {
            if (val < std::get<int>(def->min_value)) return false;
        }
        if (std::holds_alternative<int>(def->max_value)) {
            if (val > std::get<int>(def->max_value)) return false;
        }
    }
    
    // Enum validation
    if (def->type == ParameterType::ENUM && std::holds_alternative<std::string>(value)) {
        std::string val = std::get<std::string>(value);
        auto& options = def->enum_options;
        if (std::find(options.begin(), options.end(), val) == options.end()) {
            return false;
        }
    }
    
    return true;
}

bool PrintParameterManager::setParameter(const std::string& key, const ParameterValue& value) {
    if (!validateParameter(key, value)) {
        return false;
    }
    
    setParameterValueInStruct(key, value);
    return true;
}

ParameterValue PrintParameterManager::getParameter(const std::string& key) const {
    return getParameterValueFromStruct(key);
}

void PrintParameterManager::optimizeForMaterial(const std::string& material_type) {
    // Optimize parameters based on material properties
    if (material_type == "PLA") {
        setParameter("fan_speed_max", 100);
        setParameter("bridge_fan_speed", 100);
        setParameter("first_layer_bed_temperature", 60.0);
    } else if (material_type == "ABS") {
        setParameter("fan_speed_max", 30);
        setParameter("bridge_fan_speed", 50);
        setParameter("first_layer_bed_temperature", 90.0);
    } else if (material_type == "PETG") {
        setParameter("fan_speed_max", 50);
        setParameter("print_speed", 40.0);
        setParameter("first_layer_bed_temperature", 75.0);
    }
}

std::vector<std::string> PrintParameterManager::checkDependencies() const {
    std::vector<std::string> issues;
    
    // Check logical dependencies
    if (std::get<bool>(getParameter("generate_supports")) == false) {
        // If supports are disabled, support-related parameters are irrelevant
        // but this is not an error, just informational
    }
    
    if (std::get<std::string>(getParameter("bed_adhesion_type")) == "none") {
        // Bed adhesion parameters become irrelevant
    }
    
    return issues;
}

// Stub implementations for file I/O and parameter mapping
ParameterValue PrintParameterManager::getParameterValueFromStruct(const std::string& key) const {
    // Map parameter key to struct member
    if (key == "layer_height") return current_parameters_.layers.layer_height;
    if (key == "first_layer_height") return current_parameters_.layers.first_layer_height;
    if (key == "adaptive_layers") return current_parameters_.layers.adaptive_layers;
    if (key == "infill_density") return current_parameters_.infill.infill_density;
    if (key == "infill_pattern") return current_parameters_.infill.infill_pattern;
    // ... more mappings would go here
    
    return ParameterValue{};
}

void PrintParameterManager::setParameterValueInStruct(const std::string& key, const ParameterValue& value) {
    // Map parameter key to struct member assignment
    if (key == "layer_height" && std::holds_alternative<double>(value)) {
        current_parameters_.layers.layer_height = std::get<double>(value);
    } else if (key == "first_layer_height" && std::holds_alternative<double>(value)) {
        current_parameters_.layers.first_layer_height = std::get<double>(value);
    } else if (key == "adaptive_layers" && std::holds_alternative<bool>(value)) {
        current_parameters_.layers.adaptive_layers = std::get<bool>(value);
    } else if (key == "infill_density" && std::holds_alternative<double>(value)) {
        current_parameters_.infill.infill_density = std::get<double>(value);
    } else if (key == "infill_pattern" && std::holds_alternative<std::string>(value)) {
        current_parameters_.infill.infill_pattern = std::get<std::string>(value);
    }
    // ... more mappings would go here
}

bool PrintParameterManager::loadProfile(const std::string& profile_path) {
    // Implementation would load from JSON/config file
    return false;
}

bool PrintParameterManager::saveProfile(const std::string& profile_path) const {
    // Implementation would save to JSON/config file
    return false;
}

bool PrintParameterManager::importFromPrusaSlicer(const std::string& config_path) {
    // Implementation would parse PrusaSlicer .ini format
    return false;
}

std::vector<std::string> PrintParameterManager::validateAllParameters() const {
    std::vector<std::string> errors;
    
    // Validate all current parameter values
    for (const auto& [key, def] : parameter_definitions_) {
        ParameterValue value = getParameterValueFromStruct(key);
        if (!validateParameter(key, value)) {
            errors.push_back("Invalid value for parameter: " + key);
        }
    }
    
    return errors;
}

} // namespace parameters
} // namespace mako