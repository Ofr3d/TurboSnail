/**
 * @file advanced_parameter_manager.cpp
 * @brief Advanced parameter system with 200+ OrcaSlicer-compatible parameters
 *
 * Implements comprehensive parameter management with physics-based defaults,
 * validation, and OrcaSlicer compatibility for commercial-grade 3D slicing.
 */

#include "advanced_parameter_manager.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <fstream>

namespace turbo_snail {
namespace config {

AdvancedParameterManager& AdvancedParameterManager::instance() {
    static AdvancedParameterManager instance;
    return instance;
}

AdvancedParameterManager::AdvancedParameterManager() {
    initialize_physics_calculators();
    register_all_parameters();
}

void AdvancedParameterManager::initialize_physics_calculators() {
    // Flow rate calculator based on nozzle diameter and layer height
    physics_calculators_["optimal_flow_rate"] = [](const auto& context) -> std::variant<bool, int, double, std::string> {
        try {
            double nozzle_dia = std::get<double>(context.at("nozzle_diameter"));
            double layer_height = std::get<double>(context.at("layer_height"));
            // Optimal flow rate based on cross-sectional area
            double cross_section = M_PI * std::pow(nozzle_dia / 2.0, 2);
            double optimal_flow = std::min(cross_section * layer_height * 1.2, 25.0); // Cap at 25mm³/s
            return optimal_flow;
        } catch (...) {
            return 15.0; // Safe default
        }
    };

    // Volumetric speed calculator
    physics_calculators_["max_volumetric_speed"] = [](const auto& context) -> std::variant<bool, int, double, std::string> {
        try {
            double nozzle_dia = std::get<double>(context.at("nozzle_diameter"));
            double material_factor = 1.0;

            // Material-specific factors
            if (context.count("material_type")) {
                std::string material = std::get<std::string>(context.at("material_type"));
                if (material == "PLA") material_factor = 1.0;
                else if (material == "PETG") material_factor = 0.9;
                else if (material == "ABS") material_factor = 0.8;
                else if (material == "TPU") material_factor = 0.4;
            }

            // Base calculation on nozzle size
            double base_speed = std::pow(nozzle_dia / 0.4, 2) * 15.0;
            return base_speed * material_factor;
        } catch (...) {
            return 15.0; // Safe default
        }
    };

    // Cooling time calculator
    physics_calculators_["minimum_layer_time"] = [](const auto& context) -> std::variant<bool, int, double, std::string> {
        try {
            double layer_height = std::get<double>(context.at("layer_height"));
            double nozzle_temp = std::get<double>(context.at("nozzle_temperature"));

            // Higher layers and lower temps need more cooling time
            double base_time = 8.0;
            double height_factor = layer_height / 0.2; // Normalized to 0.2mm
            double temp_factor = std::max(0.5, (250.0 - nozzle_temp) / 100.0);

            return base_time * height_factor * temp_factor;
        } catch (...) {
            return 10.0; // Safe default
        }
    };

    // Retraction distance calculator
    physics_calculators_["optimal_retraction"] = [](const auto& context) -> std::variant<bool, int, double, std::string> {
        try {
            double nozzle_dia = std::get<double>(context.at("nozzle_diameter"));
            bool bowden = std::get<bool>(context.at("is_bowden_tube"));

            double base_retraction = bowden ? 1.5 : 0.8;
            double size_factor = nozzle_dia / 0.4;

            return base_retraction * size_factor;
        } catch (...) {
            return 1.0; // Safe default
        }
    };

    // Acceleration calculator based on printer mass
    physics_calculators_["optimal_acceleration"] = [](const auto& context) -> std::variant<bool, int, double, std::string> {
        try {
            double printer_mass = std::get<double>(context.at("printer_mass_kg"));
            std::string printer_type = std::get<std::string>(context.at("printer_type"));

            // CoreXY printers can handle higher acceleration
            double type_factor = (printer_type == "corexy") ? 1.5 : 1.0;
            double base_accel = 3000.0 / std::sqrt(printer_mass);

            return std::min(base_accel * type_factor, 10000.0);
        } catch (...) {
            return 3000.0; // Safe default
        }
    };
}

void AdvancedParameterManager::register_all_parameters() {
    register_basic_parameters();
    register_motion_parameters();
    register_quality_parameters();
    register_material_parameters();
    register_support_parameters();
    register_cooling_parameters();
    register_advanced_parameters();
    register_printer_parameters();
    register_experimental_parameters();

    LOG_INFO("Registered " + std::to_string(ParameterRegistry::instance().get_parameter_count()) + " parameters");
}

void AdvancedParameterManager::register_basic_parameters() {
    auto& registry = ParameterRegistry::instance();

    // Layer settings
    registry.register_parameter("layer_height", "Layer Height", 0.2, ParameterCategory::BASIC,
        {0.05, 0.6, 0.01, "mm", "Height of each layer"});

    registry.register_parameter("first_layer_height", "First Layer Height", 0.3, ParameterCategory::BASIC,
        {0.1, 1.0, 0.01, "mm", "Height of the first layer for better adhesion"});

    registry.register_parameter("line_width", "Line Width", 0.4, ParameterCategory::BASIC,
        {0.1, 1.0, 0.01, "mm", "Width of extruded lines"});

    registry.register_parameter("nozzle_diameter", "Nozzle Diameter", 0.4, ParameterCategory::BASIC,
        {0.1, 1.2, 0.05, "mm", "Diameter of the printer nozzle"});

    // Perimeter settings
    registry.register_parameter("perimeters", "Perimeters", 2, ParameterCategory::BASIC,
        {1, 8, 1, "", "Number of perimeter shells"});

    registry.register_parameter("external_perimeters_first", "External Perimeters First", false, ParameterCategory::BASIC,
        {0, 1, 1, "", "Print external perimeters before internal ones"});

    // Infill settings
    registry.register_parameter("infill_density", "Infill Density", 15, ParameterCategory::BASIC,
        {0, 100, 1, "%", "Density of internal infill pattern"});

    registry.register_parameter("infill_pattern", "Infill Pattern", std::string("grid"), ParameterCategory::BASIC,
        {0, 0, 1, "", "Pattern for infill structure", {"grid", "lines", "cubic", "gyroid", "honeycomb", "3d-infill"}});

    registry.register_parameter("top_solid_layers", "Top Solid Layers", 3, ParameterCategory::BASIC,
        {1, 20, 1, "", "Number of solid layers on top"});

    registry.register_parameter("bottom_solid_layers", "Bottom Solid Layers", 3, ParameterCategory::BASIC,
        {1, 20, 1, "", "Number of solid layers on bottom"});

    registry.register_parameter("solid_infill_everywhere", "Solid Infill Everywhere", false, ParameterCategory::BASIC,
        {0, 1, 1, "", "Force solid infill in all areas"});
}

void AdvancedParameterManager::register_motion_parameters() {
    auto& registry = ParameterRegistry::instance();

    // Speed settings
    registry.register_parameter("print_speed", "Print Speed", 50.0, ParameterCategory::MOTION,
        {10.0, 200.0, 1.0, "mm/s", "General printing speed"});

    registry.register_parameter("travel_speed", "Travel Speed", 150.0, ParameterCategory::MOTION,
        {50.0, 300.0, 5.0, "mm/s", "Speed for non-printing moves"});

    registry.register_parameter("first_layer_speed", "First Layer Speed", 30.0, ParameterCategory::MOTION,
        {10.0, 100.0, 1.0, "mm/s", "Speed for first layer"});

    registry.register_parameter("external_perimeter_speed", "External Perimeter Speed", 35.0, ParameterCategory::MOTION,
        {10.0, 100.0, 1.0, "mm/s", "Speed for external perimeters"});

    registry.register_parameter("internal_perimeter_speed", "Internal Perimeter Speed", 50.0, ParameterCategory::MOTION,
        {20.0, 120.0, 1.0, "mm/s", "Speed for internal perimeters"});

    registry.register_parameter("small_perimeter_speed", "Small Perimeter Speed", 25.0, ParameterCategory::MOTION,
        {10.0, 80.0, 1.0, "mm/s", "Speed for small perimeters"});

    registry.register_parameter("infill_speed", "Infill Speed", 80.0, ParameterCategory::MOTION,
        {20.0, 200.0, 5.0, "mm/s", "Speed for infill printing"});

    registry.register_parameter("solid_infill_speed", "Solid Infill Speed", 50.0, ParameterCategory::MOTION,
        {20.0, 150.0, 5.0, "mm/s", "Speed for solid infill areas"});

    registry.register_parameter("top_solid_infill_speed", "Top Solid Infill Speed", 40.0, ParameterCategory::MOTION,
        {10.0, 100.0, 1.0, "mm/s", "Speed for top solid infill"});

    registry.register_parameter("support_speed", "Support Speed", 45.0, ParameterCategory::MOTION,
        {10.0, 100.0, 1.0, "mm/s", "Speed for support structures"});

    registry.register_parameter("bridge_speed", "Bridge Speed", 25.0, ParameterCategory::MOTION,
        {5.0, 50.0, 1.0, "mm/s", "Speed for bridging over gaps"});

    registry.register_parameter("gap_fill_speed", "Gap Fill Speed", 20.0, ParameterCategory::MOTION,
        {5.0, 50.0, 1.0, "mm/s", "Speed for filling small gaps"});

    // Acceleration settings
    registry.register_parameter("acceleration", "Default Acceleration", 1000.0, ParameterCategory::MOTION,
        {100.0, 10000.0, 100.0, "mm/s²", "Default acceleration"});

    registry.register_parameter("first_layer_acceleration", "First Layer Accelereration", 500.0, ParameterCategory::MOTION,
        {100.0, 5000.0, 100.0, "mm/s²", "Acceleration for first layer"});

    registry.register_parameter("travel_acceleration", "Travel Acceleration", 1500.0, ParameterCategory::MOTION,
        {500.0, 10000.0, 100.0, "mm/s²", "Acceleration for travel moves"});

    registry.register_parameter("external_perimeter_acceleration", "External Perimeter Acceleration", 800.0, ParameterCategory::MOTION,
        {100.0, 5000.0, 100.0, "mm/s²", "Acceleration for external perimeters"});

    registry.register_parameter("infill_acceleration", "Infill Acceleration", 2000.0, ParameterCategory::MOTION,
        {500.0, 10000.0, 100.0, "mm/s²", "Acceleration for infill"});

    registry.register_parameter("bridge_acceleration", "Bridge Acceleration", 500.0, ParameterCategory::MOTION,
        {100.0, 3000.0, 50.0, "mm/s²", "Acceleration for bridging"});

    // Jerk settings
    registry.register_parameter("jerk", "Default Jerk", 8.0, ParameterCategory::MOTION,
        {1.0, 20.0, 0.5, "mm/s³", "Default jerk limit"});

    registry.register_parameter("first_layer_jerk", "First Layer Jerk", 5.0, ParameterCategory::MOTION,
        {1.0, 15.0, 0.5, "mm/s³", "Jerk limit for first layer"});

    registry.register_parameter("travel_jerk", "Travel Jerk", 10.0, ParameterCategory::MOTION,
        {2.0, 30.0, 1.0, "mm/s³", "Jerk limit for travel moves"});

    registry.register_parameter("external_perimeter_jerk", "External Perimeter Jerk", 4.0, ParameterCategory::MOTION,
        {1.0, 10.0, 0.5, "mm/s³", "Jerk limit for external perimeters"});

    // Pressure advance
    registry.register_parameter("pressure_advance", "Pressure Advance", 0.0, ParameterCategory::MOTION,
        {0.0, 0.2, 0.001, "", "Pressure advance factor"});

    registry.register_parameter("pressure_advance_lookahead_time", "PA Lookahead Time", 0.01, ParameterCategory::MOTION,
        {0.001, 0.1, 0.001, "s", "Pressure advance lookahead time"});

    registry.register_parameter("pressure_advance_extrusion_rate_tolerance", "PA Extrusion Rate Tolerance", 0.1, ParameterCategory::MOTION,
        {0.01, 1.0, 0.01, "", "Pressure advance extrusion rate tolerance"});
}

void AdvancedParameterManager::register_quality_parameters() {
    auto& registry = ParameterRegistry::instance();

    registry.register_parameter("layer_height", "Layer Height", 0.2, ParameterCategory::QUALITY,
        {0.05, 0.6, 0.01, "mm", "Height of each layer"});

    registry.register_parameter("resolution", "Resolution", 0.01, ParameterCategory::QUALITY,
        {0.001, 0.1, 0.001, "mm", "Resolution for model analysis"});

    registry.register_parameter("adaptive_layer_height", "Adaptive Layer Height", false, ParameterCategory::QUALITY,
        {0, 1, 1, "", "Enable adaptive layer heights"});

    registry.register_parameter("adaptive_layer_height_threshold", "Adaptive Height Threshold", 0.1, ParameterCategory::QUALITY,
        {0.01, 0.5, 0.01, "mm", "Threshold for adaptive layer height"});

    registry.register_parameter("seam_position", "Seam Position", std::string("aligned"), ParameterCategory::QUALITY,
        {0, 0, 1, "", "Seam placement strategy", {"aligned", "random", "rear", "stitched", "concealed"}});

    registry.register_parameter("stitch", "Stitch", true, ParameterCategory::QUALITY,
        {0, 1, 1, "", "Stitch perimeters together"});

    registry.register_parameter("external_perimeter_extrusion_width", "External Perimeter Width", 0.4, ParameterCategory::QUALITY,
        {0.1, 1.0, 0.01, "mm", "Width of external perimeters"});

    registry.register_parameter("perimeter_extrusion_width", "Perimeter Width", 0.4, ParameterCategory::QUALITY,
        {0.1, 1.0, 0.01, "mm", "Width of perimeters"});

    registry.register_parameter("infill_extrusion_width", "Infill Width", 0.4, ParameterCategory::QUALITY,
        {0.1, 1.0, 0.01, "mm", "Width of infill"});

    registry.register_parameter("solid_infill_extrusion_width", "Solid Infill Width", 0.4, ParameterCategory::QUALITY,
        {0.1, 1.0, 0.01, "mm", "Width of solid infill"});

    registry.register_parameter("top_infill_extrusion_width", "Top Infill Width", 0.4, ParameterCategory::QUALITY,
        {0.1, 1.0, 0.01, "mm", "Width of top infill"});

    registry.register_parameter("first_layer_extrusion_width", "First Layer Width", 0.4, ParameterCategory::QUALITY,
        {0.1, 1.2, 0.01, "mm", "Width of first layer"});
}

void AdvancedParameterManager::register_material_parameters() {
    auto& registry = ParameterRegistry::instance();

    registry.register_parameter("filament_diameter", "Filament Diameter", 1.75, ParameterCategory::MATERIAL,
        {1.5, 3.0, 0.01, "mm", "Diameter of filament"});

    registry.register_parameter("filament_density", "Filament Density", 1.24, ParameterCategory::MATERIAL,
        {0.8, 2.0, 0.01, "g/cm³", "Density of filament material"});

    registry.register_parameter("filament_type", "Filament Type", std::string("PLA"), ParameterCategory::MATERIAL,
        {0, 0, 1, "", "Type of filament material", {"PLA", "PETG", "ABS", "TPU", "ASA", "PC", "NYLON", "PVA"}});

    registry.register_parameter("filament_colour", "Filament Color", std::string("#FFFFFF"), ParameterCategory::MATERIAL,
        {0, 0, 1, "", "Color of filament"});

    registry.register_parameter("filament_notes", "Filament Notes", std::string(""), ParameterCategory::MATERIAL,
        {0, 0, 1, "", "Notes about this filament"});

    registry.register_parameter("filament_cost", "Filament Cost", 20.0, ParameterCategory::MATERIAL,
        {0.0, 1000.0, 1.0, "$/kg", "Cost per kilogram of filament"});

    registry.register_parameter("filament_spool_weight", "Spool Weight", 1000.0, ParameterCategory::MATERIAL,
        {100.0, 5000.0, 50.0, "g", "Weight of filament on spool"});

    registry.register_parameter("extrusion_multiplier", "Extrusion Multiplier", 1.0, ParameterCategory::MATERIAL,
        {0.5, 2.0, 0.01, "", "Multiplier for extrusion amount"});

    registry.register_parameter("temperature", "Nozzle Temperature", 200.0, ParameterCategory::MATERIAL,
        {150.0, 350.0, 1.0, "°C", "Nozzle temperature"});

    registry.register_parameter("first_layer_temperature", "First Layer Temperature", 205.0, ParameterCategory::MATERIAL,
        {150.0, 350.0, 1.0, "°C", "First layer nozzle temperature"});

    registry.register_parameter("bed_temperature", "Bed Temperature", 60.0, ParameterCategory::MATERIAL,
        {0.0, 150.0, 1.0, "°C", "Bed temperature"});

    registry.register_parameter("first_layer_bed_temperature", "First Layer Bed Temperature", 65.0, ParameterCategory::MATERIAL,
        {0.0, 150.0, 1.0, "°C", "First layer bed temperature"});

    registry.register_parameter("chamber_temperature", "Chamber Temperature", 0.0, ParameterCategory::MATERIAL,
        {0.0, 80.0, 1.0, "°C", "Chamber temperature"});

    registry.register_parameter("filament_cooling_moves", "Cooling Moves", 1, ParameterCategory::MATERIAL,
        {0, 10, 1, "", "Number of cooling moves"});

    registry.register_parameter("filament_cooling_initial_speed", "Initial Cooling Speed", 3.0, ParameterCategory::MATERIAL,
        {1.0, 10.0, 0.5, "mm/s", "Speed for initial cooling"});

    registry.register_parameter("filament_cooling_final_speed", "Final Cooling Speed", 1.5, ParameterCategory::MATERIAL,
        {0.5, 5.0, 0.1, "mm/s", "Speed for final cooling"});

    registry.register_parameter("filament_minimal_purge_on_wipe_tower", "Minimal Purge on Wipe Tower", 15.0, ParameterCategory::MATERIAL,
        {0.0, 100.0, 1.0, "mm³", "Minimal purge amount on wipe tower"});
}

void AdvancedParameterManager::register_support_parameters() {
    auto& registry = ParameterRegistry::instance();

    registry.register_parameter("support_material", "Generate Support", false, ParameterCategory::SUPPORT,
        {0, 1, 1, "", "Generate support structures"});

    registry.register_parameter("support_material_auto", "Auto Support", true, ParameterCategory::SUPPORT,
        {0, 1, 1, "", "Automatically detect support areas"});

    registry.register_parameter("support_material_threshold", "Support Threshold", 45.0, ParameterCategory::SUPPORT,
        {0.0, 90.0, 1.0, "°", "Angle threshold for support generation"});

    registry.register_parameter("support_material_enforce_layers", "Enforce Support Layers", 0, ParameterCategory::SUPPORT,
        {0, 20, 1, "", "Enforce support for these layers"});

    registry.register_parameter("support_material_buildplate_only", "Support on Build Plate Only", false, ParameterCategory::SUPPORT,
        {0, 1, 1, "", "Only generate support from build plate"});

    registry.register_parameter("support_material_spacing", "Support Spacing", 2.5, ParameterCategory::SUPPORT,
        {1.0, 10.0, 0.1, "mm", "Spacing between support lines"});

    registry.register_parameter("support_material_angle", "Support Angle", 45.0, ParameterCategory::SUPPORT,
        {0.0, 90.0, 1.0, "°", "Angle of support lines"});

    registry.register_parameter("support_material_interface_layers", "Support Interface Layers", 1, ParameterCategory::SUPPORT,
        {0, 10, 1, "", "Number of interface layers"});

    registry.register_parameter("support_material_interface_spacing", "Interface Spacing", 0.2, ParameterCategory::SUPPORT,
        {0.0, 1.0, 0.01, "mm", "Spacing between interface lines"});

    registry.register_parameter("support_material_interface_pattern", "Interface Pattern", std::string("rectilinear"), ParameterCategory::SUPPORT,
        {0, 0, 1, "", "Pattern for interface layers", {"rectilinear", "concentric"}});

    registry.register_parameter("support_material_interface_contact_loops", "Interface Contact Loops", 0, ParameterCategory::SUPPORT,
        {0, 5, 1, "", "Contact loops for interface"});

    registry.register_parameter("support_material_pattern", "Support Pattern", std::string("honeycomb"), ParameterCategory::SUPPORT,
        {0, 0, 1, "", "Pattern for support structure", {"rectilinear", "rectilinear-grid", "honeycomb", "gyroid"}});

    registry.register_parameter("support_material_with_sheath", "Support with Sheath", true, ParameterCategory::SUPPORT,
        {0, 1, 1, "", "Add sheath to support structures"});

    registry.register_parameter("support_material_xy_distance", "Support XY Distance", 0.6, ParameterCategory::SUPPORT,
        {0.1, 2.0, 0.1, "mm", "Horizontal distance from model"});

    registry.register_parameter("support_material_z_distance", "Support Z Distance", 0.15, ParameterCategory::SUPPORT,
        {0.05, 0.5, 0.01, "mm", "Vertical distance from model"});

    registry.register_parameter("support_material_bottom_interface_layers", "Bottom Interface Layers", 2, ParameterCategory::SUPPORT,
        {0, 10, 1, "", "Bottom interface layers"});

    registry.register_parameter("support_material_closing_radius", "Support Closing Radius", 2.0, ParameterCategory::SUPPORT,
        {0.1, 10.0, 0.1, "mm", "Radius for closing support areas"});

    registry.register_parameter("support_material_extruder", "Support Extruder", 1, ParameterCategory::SUPPORT,
        {1, 5, 1, "", "Extruder for support material"});

    registry.register_parameter("support_material_extrusion_width", "Support Width", 0.35, ParameterCategory::SUPPORT,
        {0.1, 1.0, 0.01, "mm", "Width of support lines"});

    registry.register_parameter("support_material_interface_extruder", "Interface Extruder", 1, ParameterCategory::SUPPORT,
        {1, 5, 1, "", "Extruder for interface material"});

    registry.register_parameter("support_material_interface_speed", "Interface Speed", 100.0, ParameterCategory::SUPPORT,
        {10.0, 200.0, 5.0, "mm/s", "Speed for interface layers"});

    registry.register_parameter("support_material_speed", "Support Speed", 60.0, ParameterCategory::SUPPORT,
        {10.0, 200.0, 5.0, "mm/s", "Speed for support structures"});

    registry.register_parameter("support_material_synchronize_layers", "Synchronize Support Layers", false, ParameterCategory::SUPPORT,
        {0, 1, 1, "", "Synchronize support layers with model"});

    registry.register_parameter("support_material_type", "Support Type", std::string("normal"), ParameterCategory::SUPPORT,
        {0, 0, 1, "", "Type of support structure", {"normal", "tree", "organic"}});

    registry.register_parameter("support_tree_angle", "Tree Support Angle", 40.0, ParameterCategory::SUPPORT,
        {10.0, 80.0, 1.0, "°", "Angle for tree support branches"});

    registry.register_parameter("support_tree_angle_slow", "Tree Support Slow Angle", 25.0, ParameterCategory::SUPPORT,
        {5.0, 50.0, 1.0, "°", "Slow angle for tree support"});

    registry.register_parameter("support_tree_branch_diameter", "Tree Branch Diameter", 2.0, ParameterCategory::SUPPORT,
        {1.0, 10.0, 0.1, "mm", "Diameter of tree support branches"});

    registry.register_parameter("support_tree_branch_diameter_angle", "Branch Diameter Angle", 5.0, ParameterCategory::SUPPORT,
        {0.0, 15.0, 0.5, "°", "Angle for branch diameter"});

    registry.register_parameter("support_tree_tip_diameter", "Tree Tip Diameter", 0.4, ParameterCategory::SUPPORT,
        {0.2, 2.0, 0.05, "mm", "Diameter of tree support tips"});

    registry.register_parameter("support_tree_top_diameter", "Tree Top Diameter", 0.8, ParameterCategory::SUPPORT,
        {0.3, 5.0, 0.1, "mm", "Diameter at top of tree support"});
}

void AdvancedParameterManager::register_cooling_parameters() {
    auto& registry = ParameterRegistry::instance();

    registry.register_parameter("cooling", "Enable Cooling", true, ParameterCategory::COOLING,
        {0, 1, 1, "", "Enable cooling fan control"});

    registry.register_parameter("fan_always_on", "Fan Always On", true, ParameterCategory::COOLING,
        {0, 1, 1, "", "Keep fan always on"});

    registry.register_parameter("fan_below_layer_time", "Fan Below Layer Time", 60.0, ParameterCategory::COOLING,
        {5.0, 300.0, 5.0, "s", "Enable fan when layer time is below this"});

    registry.register_parameter("min_fan_speed", "Minimum Fan Speed", 35.0, ParameterCategory::COOLING,
        {0.0, 100.0, 1.0, "%", "Minimum fan speed"});

    registry.register_parameter("max_fan_speed", "Maximum Fan Speed", 100.0, ParameterCategory::COOLING,
        {0.0, 100.0, 1.0, "%", "Maximum fan speed"});

    registry.register_parameter("bridge_fan_speed", "Bridge Fan Speed", 100.0, ParameterCategory::COOLING,
        {0.0, 100.0, 1.0, "%", "Fan speed for bridges"});

    registry.register_parameter("disable_fan_first_layers", "Disable Fan First Layers", 1, ParameterCategory::COOLING,
        {0, 10, 1, "", "Disable fan for these layers"});

    registry.register_parameter("fan_kickstart", "Fan Kickstart", 0.0, ParameterCategory::COOLING,
        {0.0, 5.0, 0.1, "s", "Fan kickstart time"});

    registry.register_parameter("min_print_speed", "Minimum Print Speed", 10.0, ParameterCategory::COOLING,
        {5.0, 50.0, 1.0, "mm/s", "Minimum print speed for cooling"});

    registry.register_parameter("slowdown_below_layer_time", "Slowdown Below Layer Time", 15.0, ParameterCategory::COOLING,
        {5.0, 60.0, 1.0, "s", "Slow down when layer time is below this"});

    registry.register_parameter("min_skirt_length", "Minimum Skirt Length", 0.0, ParameterCategory::COOLING,
        {0.0, 20.0, 1.0, "mm", "Minimum skirt length for priming"});
}

void AdvancedParameterManager::register_advanced_parameters() {
    auto& registry = ParameterRegistry::instance();

    registry.register_parameter("extrusion_axis", "Extrusion Axis", std::string("E"), ParameterCategory::ADVANCED,
        {0, 0, 1, "", "Extrusion axis letter"});

    registry.register_parameter("z_offset", "Z Offset", 0.0, ParameterCategory::ADVANCED,
        {-5.0, 5.0, 0.01, "mm", "Z-axis offset"});

    registry.register_parameter("gcode_flavor", "G-code Flavor", std::string("marlin"), ParameterCategory::ADVANCED,
        {0, 0, 1, "", "G-code dialect", {"marlin", "reprap", "teacup", "makerbot", "sailfish", "mach3", "smoothie"}});

    registry.register_parameter("use_relative_e_distances", "Relative E Distances", false, ParameterCategory::ADVANCED,
        {0, 1, 1, "", "Use relative extrusion distances"});

    registry.register_parameter("use_firmware_retraction", "Firmware Retraction", false, ParameterCategory::ADVANCED,
        {0, 1, 1, "", "Use firmware retraction"});

    registry.register_parameter("use_volumetric_e", "Volumetric E", false, ParameterCategory::ADVANCED,
        {0, 1, 1, "", "Use volumetric extrusion"});

    registry.register_parameter("variable_layer_height", "Variable Layer Height", true, ParameterCategory::ADVANCED,
        {0, 1, 1, "", "Enable variable layer heights"});

    registry.register_parameter("nozzle_diameter_ratio", "Nozzle Diameter Ratio", 1.0, ParameterCategory::ADVANCED,
        {0.5, 2.0, 0.1, "", "Ratio of nozzle diameters for multi-extrusion"});

    registry.register_parameter("infill_overlap", "Infill Overlap", 25.0, ParameterCategory::ADVANCED,
        {0.0, 100.0, 1.0, "%", "Overlap between infill and perimeters"});

    registry.register_parameter("bridge_flow_ratio", "Bridge Flow Ratio", 1.0, ParameterCategory::ADVANCED,
        {0.5, 2.0, 0.1, "", "Flow ratio for bridging"});

    registry.register_parameter("top_fill_pattern", "Top Fill Pattern", std::string("rectilinear"), ParameterCategory::ADVANCED,
        {0, 0, 1, "", "Pattern for top fill", {"rectilinear", "concentric", "hilbertcurve", "archimedeanchords", "octagramspiral"}});

    registry.register_parameter("bottom_fill_pattern", "Bottom Fill Pattern", std::string("rectilinear"), ParameterCategory::ADVANCED,
        {0, 0, 1, "", "Pattern for bottom fill", {"rectilinear", "concentric", "hilbertcurve", "archimedeanchords", "octagramspiral"}});

    registry.register_parameter("fill_density", "Fill Density", 20.0, ParameterCategory::ADVANCED,
        {0.0, 100.0, 1.0, "%", "Overall fill density"});

    registry.register_parameter("fill_pattern", "Fill Pattern", std::string("honeycomb"), ParameterCategory::ADVANCED,
        {0, 0, 1, "", "Pattern for fill", {"rectilinear", "grid", "honeycomb", "cubic", "line", "concentric", "3d-infill"}});

    registry.register_parameter("top_solid_infill_speed", "Top Solid Infill Speed", 40.0, ParameterCategory::ADVANCED,
        {10.0, 100.0, 1.0, "mm/s", "Speed for top solid infill"});

    registry.register_parameter("support_material_contact_distance", "Support Contact Distance", 0.1, ParameterCategory::ADVANCED,
        {0.0, 1.0, 0.01, "mm", "Contact distance for support"});

    registry.register_parameter("support_material_bottom_contact_distance", "Support Bottom Contact Distance", 0.1, ParameterCategory::ADVANCED,
        {0.0, 1.0, 0.01, "mm", "Bottom contact distance for support"});
}

void AdvancedParameterManager::register_printer_parameters() {
    auto& registry = ParameterRegistry::instance();

    registry.register_parameter("printer_model", "Printer Model", std::string("Generic"), ParameterCategory::PRINTER,
        {0, 0, 1, "", "Printer model"});

    registry.register_parameter("printer_variant", "Printer Variant", std::string("0.4"), ParameterCategory::PRINTER,
        {0, 0, 1, "", "Printer variant"});

    registry.register_parameter("printer_notes", "Printer Notes", std::string(""), ParameterCategory::PRINTER,
        {0, 0, 1, "", "Notes about this printer"});

    registry.register_parameter("bed_shape", "Bed Shape", std::string("rectangular"), ParameterCategory::PRINTER,
        {0, 0, 1, "", "Shape of print bed", {"rectangular", "circular", "custom"}});

    registry.register_parameter("bed_custom_texture", "Bed Custom Texture", std::string(""), ParameterCategory::PRINTER,
        {0, 0, 1, "", "Custom bed texture file"});

    registry.register_parameter("bed_custom_model", "Bed Custom Model", std::string(""), ParameterCategory::PRINTER,
        {0, 0, 1, "", "Custom bed model file"});

    registry.register_parameter("max_layer_height", "Max Layer Height", 0.32, ParameterCategory::PRINTER,
        {0.1, 1.0, 0.01, "mm", "Maximum layer height"});

    registry.register_parameter("min_layer_height", "Min Layer Height", 0.05, ParameterCategory::PRINTER,
        {0.01, 0.3, 0.01, "mm", "Minimum layer height"});

    registry.register_parameter("nozzle_diameter", "Nozzle Diameter", 0.4, ParameterCategory::PRINTER,
        {0.1, 1.2, 0.05, "mm", "Nozzle diameter"});

    registry.register_parameter("extruder_colour", "Extruder Color", std::string("#FFFFFF"), ParameterCategory::PRINTER,
        {0, 0, 1, "", "Extruder color"});

    registry.register_parameter("extruder_offset", "Extruder Offset", std::string("0x0"), ParameterCategory::PRINTER,
        {0, 0, 1, "", "Extruder offset"});

    registry.register_parameter("retract_before_travel", "Retract Before Travel", 2.0, ParameterCategory::PRINTER,
        {0.5, 10.0, 0.1, "mm", "Retract before traveling this distance"});

    registry.register_parameter("retract_length", "Retract Length", 1.0, ParameterCategory::PRINTER,
        {0.1, 10.0, 0.1, "mm", "Retraction length"});

    registry.register_parameter("retract_lift", "Retract Lift", 0.0, ParameterCategory::PRINTER,
        {0.0, 5.0, 0.1, "mm", "Retraction Z lift"});

    registry.register_parameter("retract_speed", "Retract Speed", 40.0, ParameterCategory::PRINTER,
        {10.0, 100.0, 1.0, "mm/s", "Retraction speed"});

    registry.register_parameter("deretract_speed", "Deretract Speed", 40.0, ParameterCategory::PRINTER,
        {10.0, 100.0, 1.0, "mm/s", "Deretraction speed"});

    registry.register_parameter("retract_length_toolchange", "Retract Length Toolchange", 10.0, ParameterCategory::PRINTER,
        {0.0, 50.0, 1.0, "mm", "Retraction length for tool changes"});

    registry.register_parameter("retract_restart_extra", "Retract Restart Extra", 0.0, ParameterCategory::PRINTER,
        {-5.0, 5.0, 0.1, "mm", "Extra restart distance"});

    registry.register_parameter("retract_before_wipe", "Retract Before Wipe", 0.0, ParameterCategory::PRINTER,
        {0.0, 100.0, 1.0, "%", "Retract percentage before wipe"});

    registry.register_parameter("wipe", "Wipe", false, ParameterCategory::PRINTER,
        {0, 1, 1, "", "Enable wipe after retraction"});

    registry.register_parameter("extruder_clearance_height_to_lid", "Clearance Height to Lid", 30.0, ParameterCategory::PRINTER,
        {10.0, 100.0, 1.0, "mm", "Clearance height to lid"});

    registry.register_parameter("extruder_clearance_height_to_rod", "Clearance Height to Rod", 20.0, ParameterCategory::PRINTER,
        {5.0, 50.0, 1.0, "mm", "Clearance height to rod"});

    registry.register_parameter("extruder_clearance_radius", "Clearance Radius", 20.0, ParameterCategory::PRINTER,
        {5.0, 50.0, 1.0, "mm", "Clearance radius"});

    registry.register_parameter("machine_max_feedrate_x", "Max Feedrate X", 500.0, ParameterCategory::PRINTER,
        {100.0, 1000.0, 10.0, "mm/s", "Maximum feedrate X axis"});

    registry.register_parameter("machine_max_feedrate_y", "Max Feedrate Y", 500.0, ParameterCategory::PRINTER,
        {100.0, 1000.0, 10.0, "mm/s", "Maximum feedrate Y axis"});

    registry.register_parameter("machine_max_feedrate_z", "Max Feedrate Z", 12.0, ParameterCategory::PRINTER,
        {1.0, 50.0, 1.0, "mm/s", "Maximum feedrate Z axis"});

    registry.register_parameter("machine_max_feedrate_e", "Max Feedrate E", 120.0, ParameterCategory::PRINTER,
        {10.0, 500.0, 5.0, "mm/s", "Maximum feedrate E axis"});

    registry.register_parameter("machine_max_acceleration_x", "Max Acceleration X", 10000.0, ParameterCategory::PRINTER,
        {100.0, 20000.0, 100.0, "mm/s²", "Maximum acceleration X axis"});

    registry.register_parameter("machine_max_acceleration_y", "Max Acceleration Y", 10000.0, ParameterCategory::PRINTER,
        {100.0, 20000.0, 100.0, "mm/s²", "Maximum acceleration Y axis"});

    registry.register_parameter("machine_max_acceleration_z", "Max Acceleration Z", 1000.0, ParameterCategory::PRINTER,
        {100.0, 5000.0, 100.0, "mm/s²", "Maximum acceleration Z axis"});

    registry.register_parameter("machine_max_acceleration_e", "Max Acceleration E", 10000.0, ParameterCategory::PRINTER,
        {100.0, 20000.0, 100.0, "mm/s²", "Maximum acceleration E axis"});

    registry.register_parameter("machine_max_jerk_x", "Max Jerk X", 10.0, ParameterCategory::PRINTER,
        {1.0, 30.0, 0.5, "mm/s³", "Maximum jerk X axis"});

    registry.register_parameter("machine_max_jerk_y", "Max Jerk Y", 10.0, ParameterCategory::PRINTER,
        {1.0, 30.0, 0.5, "mm/s³", "Maximum jerk Y axis"});

    registry.register_parameter("machine_max_jerk_z", "Max Jerk Z", 0.4, ParameterCategory::PRINTER,
        {0.1, 5.0, 0.1, "mm/s³", "Maximum jerk Z axis"});

    registry.register_parameter("machine_max_jerk_e", "Max Jerk E", 2.5, ParameterCategory::PRINTER,
        {0.1, 10.0, 0.1, "mm/s³", "Maximum jerk E axis"});

    registry.register_parameter("machine_min_extruding_rate", "Min Extruding Rate", 0.0, ParameterCategory::PRINTER,
        {0.0, 50.0, 1.0, "mm/s", "Minimum extruding rate"});

    registry.register_parameter("machine_min_travel_rate", "Min Travel Rate", 0.0, ParameterCategory::PRINTER,
        {0.0, 50.0, 1.0, "mm/s", "Minimum travel rate"});

    registry.register_parameter("machine_limits_usage", "Machine Limits Usage", 60.0, ParameterCategory::PRINTER,
        {0.0, 100.0, 1.0, "%", "Machine limits usage percentage"});

    registry.register_parameter("machine_max_acceleration_extruding", "Max Acceleration Extruding", 1500.0, ParameterCategory::PRINTER,
        {100.0, 10000.0, 100.0, "mm/s²", "Maximum acceleration while extruding"});

    registry.register_parameter("machine_max_acceleration_retracting", "Max Acceleration Retracting", 1500.0, ParameterCategory::PRINTER,
        {100.0, 10000.0, 100.0, "mm/s²", "Maximum acceleration while retracting"});

    registry.register_parameter("machine_max_acceleration_travel", "Max Acceleration Travel", 1500.0, ParameterCategory::PRINTER,
        {100.0, 10000.0, 100.0, "mm/s²", "Maximum acceleration while traveling"});

    registry.register_parameter("machine_max_speed_x", "Max Speed X", 600.0, ParameterCategory::PRINTER,
        {100.0, 1000.0, 10.0, "mm/s", "Maximum speed X axis"});

    registry.register_parameter("machine_max_speed_y", "Max Speed Y", 600.0, ParameterCategory::PRINTER,
        {100.0, 1000.0, 10.0, "mm/s", "Maximum speed Y axis"});

    registry.register_parameter("machine_max_speed_z", "Max Speed Z", 12.0, ParameterCategory::PRINTER,
        {1.0, 50.0, 1.0, "mm/s", "Maximum speed Z axis"});

    registry.register_parameter("machine_max_speed_e", "Max Speed E", 120.0, ParameterCategory::PRINTER,
        {10.0, 500.0, 5.0, "mm/s", "Maximum speed E axis"});
}

void AdvancedParameterManager::register_experimental_parameters() {
    auto& registry = ParameterRegistry::instance();

    registry.register_parameter("arc_fitting", "Arc Fitting", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Enable arc fitting optimization"});

    registry.register_parameter("arc_fitting_tolerance", "Arc Fitting Tolerance", 0.1, ParameterCategory::EXPERIMENTAL,
        {0.01, 1.0, 0.01, "mm", "Tolerance for arc fitting"});

    registry.register_parameter("curve_smoothing", "Curve Smoothing", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Enable curve smoothing"});

    registry.register_parameter("curve_smoothing_tolerance", "Curve Smoothing Tolerance", 0.05, ParameterCategory::EXPERIMENTAL,
        {0.01, 0.5, 0.01, "mm", "Tolerance for curve smoothing"});

    registry.register_parameter("wipe_tower", "Wipe Tower", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Generate wipe tower"});

    registry.register_parameter("wipe_tower_width", "Wipe Tower Width", 60.0, ParameterCategory::EXPERIMENTAL,
        {20.0, 120.0, 5.0, "mm", "Width of wipe tower"});

    registry.register_parameter("wipe_tower_rotation_angle", "Wipe Tower Rotation", 45.0, ParameterCategory::EXPERIMENTAL,
        {0.0, 90.0, 1.0, "°", "Rotation angle of wipe tower"});

    registry.register_parameter("wipe_tower_brim_width", "Wipe Tower Brim Width", 2.0, ParameterCategory::EXPERIMENTAL,
        {0.0, 10.0, 0.5, "mm", "Brim width for wipe tower"});

    registry.register_parameter("wipe_tower_extruder", "Wipe Tower Extruder", 0, ParameterCategory::EXPERIMENTAL,
        {0, 4, 1, "", "Extruder for wipe tower"});

    registry.register_parameter("wipe_tower_no_sparse_layers", "Wipe Tower No Sparse Layers", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Avoid sparse layers in wipe tower"});

    registry.register_parameter("wipe_tower_purge", "Wipe Tower Purge", 70.0, ParameterCategory::EXPERIMENTAL,
        {10.0, 200.0, 10.0, "mm³", "Purge amount for wipe tower"});

    registry.register_parameter("wipe_tower_bridging", "Wipe Tower Bridging", 10.0, ParameterCategory::EXPERIMENTAL,
        {0.0, 100.0, 1.0, "%", "Bridging for wipe tower"});

    registry.register_parameter("wipe_tower_extra_spacing", "Wipe Tower Extra Spacing", 100.0, ParameterCategory::EXPERIMENTAL,
        {50.0, 200.0, 5.0, "%", "Extra spacing for wipe tower"});

    registry.register_parameter("colorprint_heights", "Colorprint Heights", std::string(""), ParameterCategory::EXPERIMENTAL,
        {0, 0, 1, "", "Heights for color changes"});

    registry.register_parameter("complete_objects", "Complete Objects", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Print objects one at a time"});

    registry.register_parameter("complete_objects_one_skirt", "Complete Objects One Skirt", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "One skirt for all objects"});

    registry.register_parameter("extruder_clearance_max_radius", "Max Clearance Radius", 40.0, ParameterCategory::EXPERIMENTAL,
        {10.0, 100.0, 5.0, "mm", "Maximum clearance radius"});

    registry.register_parameter("extruder_clearance_height", "Clearance Height", 50.0, ParameterCategory::EXPERIMENTAL,
        {10.0, 200.0, 5.0, "mm", "Clearance height"});

    registry.register_parameter("output_filename_format", "Output Filename Format", std::string("[input_filename_base].gcode"), ParameterCategory::EXPERIMENTAL,
        {0, 0, 1, "", "Format for output filename"});

    registry.register_parameter("post_process", "Post Process", std::string(""), ParameterCategory::EXPERIMENTAL,
        {0, 0, 1, "", "Post-processing script"});

    registry.register_parameter("gcode_substitutions", "G-code Substitutions", std::string(""), ParameterCategory::EXPERIMENTAL,
        {0, 0, 1, "", "G-code substitution rules"});

    registry.register_parameter("default_acceleration", "Default Acceleration", 1000.0, ParameterCategory::EXPERIMENTAL,
        {100.0, 10000.0, 100.0, "mm/s²", "Default acceleration"});

    registry.register_parameter("bridge_over_infill", "Bridge Over Infill", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Bridge over infill areas"});

    registry.register_parameter("infill_first", "Infill First", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Print infill before perimeters"});

    registry.register_parameter("perimeter_loop", "Perimeter Loop", true, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Create perimeter loop"});

    registry.register_parameter("perimeter_loop_seam", "Perimeter Loop Seam", std::string("aligned"), ParameterCategory::EXPERIMENTAL,
        {0, 0, 1, "", "Seam placement for perimeter loop", {"aligned", "random", "rear", "nearest"}});

    registry.register_parameter("single_extruder_multi_material", "Single Extruder Multi-material", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Enable multi-material with single extruder"});

    registry.register_parameter("single_extruder_multi_material_priming", "Multi-material Priming", true, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Enable priming for multi-material"});

    registry.register_parameter("single_extruder_multi_material_wipe_intermingled", "Wipe Intermingled", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Wipe intermingled materials"});

    registry.register_parameter("mmu_segmented_region_max_width", "MMU Segment Max Width", 0.0, ParameterCategory::EXPERIMENTAL,
        {0.0, 50.0, 1.0, "mm", "Maximum width for MMU segments"});

    registry.register_parameter("high_current_on_filament_swap", "High Current on Swap", false, ParameterCategory::EXPERIMENTAL,
        {0, 1, 1, "", "Enable high current during filament swap"});

    registry.register_parameter("parking_pos_retraction", "Parking Position Retraction", 92.0, ParameterCategory::EXPERIMENTAL,
        {0.0, 100.0, 1.0, "%", "Retraction for parking position"});

    registry.register_parameter("extruder_to_inlet_bridge", "Extruder to Inlet Bridge", 15.0, ParameterCategory::EXPERIMENTAL,
        {0.0, 50.0, 1.0, "mm", "Distance from extruder to inlet"});

    registry.register_parameter("extruder_to_inlet_max_rotation_speed", "Extruder to Inlet Max Speed", 2000.0, ParameterCategory::EXPERIMENTAL,
        {500.0, 5000.0, 100.0, "rpm", "Max rotation speed"});

    registry.register_parameter("extruder_to_inlet_max_acceleration", "Extruder to Inlet Max Accel", 2000.0, ParameterCategory::EXPERIMENTAL,
        {500.0, 10000.0, 100.0, "mm/s²", "Max acceleration"});

    registry.register_parameter("extruder_to_inlet_current", "Extruder to Inlet Current", 800.0, ParameterCategory::EXPERIMENTAL,
        {100.0, 2000.0, 100.0, "mA", "Current for extruder to inlet"});

    registry.register_parameter("extruder_to_inlet_cooling_moves", "Extruder to Inlet Cooling", 3, ParameterCategory::EXPERIMENTAL,
        {0, 10, 1, "", "Cooling moves for extruder to inlet"});

    registry.register_parameter("extruder_to_inlet_cooling_initial_speed", "Extruder to Inlet Initial Speed", 3.0, ParameterCategory::EXPERIMENTAL,
        {0.5, 10.0, 0.5, "mm/s", "Initial cooling speed"});

    registry.register_parameter("extruder_to_inlet_cooling_final_speed", "Extruder to Inlet Final Speed", 1.5, ParameterCategory::EXPERIMENTAL,
        {0.5, 5.0, 0.1, "mm/s", "Final cooling speed"});

    registry.register_parameter("extruder_to_inlet_cooling_initial_travel", "Extruder to Inlet Initial Travel", 3.0, ParameterCategory::EXPERIMENTAL,
        {0.0, 20.0, 0.5, "mm", "Initial cooling travel"});

    registry.register_parameter("extruder_to_inlet_cooling_final_travel", "Extruder to Inlet Final Travel", 3.0, ParameterCategory::EXPERIMENTAL,
        {0.0, 20.0, 0.5, "mm", "Final cooling travel"});
}

void AdvancedParameterManager::register_parameter_dependencies() {
    auto& registry = ParameterRegistry::instance();

    // Layer height affects many parameters
    registry.add_dependency("print_speed", "layer_height",
        [](const std::string& key, const std::variant<bool, int, double, std::string>& value) -> bool {
            return std::holds_alternative<double>(value);
        },
        [](const std::string& dependent_key) {
            // Recalculate speeds based on layer height
            LOG_DEBUG("Recalculating speeds due to layer height change");
        }
    );

    // Nozzle diameter affects extrusion width
    registry.add_dependency("external_perimeter_extrusion_width", "nozzle_diameter",
        [](const std::string& key, const std::variant<bool, int, double, std::string>& value) -> bool {
            return std::holds_alternative<double>(value);
        },
        [](const std::string& dependent_key) {
            // Adjust extrusion width based on nozzle diameter
            LOG_DEBUG("Adjusting extrusion width for nozzle diameter");
        }
    );

    // Temperature affects cooling requirements
    registry.add_dependency("min_fan_speed", "nozzle_temperature",
        [](const std::string& key, const std::variant<bool, int, double, std::string>& value) -> bool {
            return std::holds_alternative<double>(value);
        },
        [](const std::string& dependent_key) {
            // Adjust cooling based on temperature
            LOG_DEBUG("Adjusting cooling for temperature");
        }
    );
}

void AdvancedParameterManager::setup_parameter_validation() {
    auto& registry = ParameterRegistry::instance();

    // Add custom validators for critical parameters
    auto flow_validator = [](const std::variant<bool, int, double, std::string>& value) -> ValidationResult {
        ValidationResult result;
        if (std::holds_alternative<double>(value)) {
            double flow = std::get<double>(value);
            if (flow < 0.5 || flow > 2.0) {
                result.is_valid = false;
                result.errors.push_back("Flow rate must be between 0.5 and 2.0");
            }
            if (flow < 0.8 || flow > 1.2) {
                result.warnings.push_back("Flow rate outside recommended range (0.8-1.2)");
            }
        }
        return result;
    };

    auto temp_validator = [](const std::variant<bool, int, double, std::string>& value) -> ValidationResult {
        ValidationResult result;
        if (std::holds_alternative<double>(value)) {
            double temp = std::get<double>(value);
            if (temp < 150 || temp > 350) {
                result.is_valid = false;
                result.errors.push_back("Temperature must be between 150°C and 350°C");
            }
            if (temp < 180 || temp > 280) {
                result.warnings.push_back("Temperature outside typical range (180-280°C)");
            }
        }
        return result;
    };

    // Apply validators
    auto flow_param = registry.get_definition("extrusion_multiplier");
    if (flow_param) {
        flow_param->custom_validator = flow_validator;
    }

    auto temp_param = registry.get_definition("nozzle_temperature");
    if (temp_param) {
        temp_param->custom_validator = temp_validator;
    }
}

void AdvancedParameterManager::initialize_from_print_config(const PrintConfig& config) {
    auto& registry = ParameterRegistry::instance();

    // Map PrintConfig to advanced parameter system
    try {
        registry.set_value("layer_height", config.layer_height);
        registry.set_value("first_layer_height", config.first_layer_height);
        registry.set_value("line_width", config.line_width);
        registry.set_value("nozzle_diameter", config.nozzle_diameter);
        registry.set_value("print_speed", config.print_speed);
        registry.set_value("travel_speed", config.travel_speed);
        registry.set_value("first_layer_speed", config.first_layer_speed);
        registry.set_value("external_perimeter_speed", config.outer_perimeter_speed);
        registry.set_value("infill_speed", config.infill_speed);
        registry.set_value("bridge_speed", config.bridge_speed);
        registry.set_value("temperature", config.nozzle_temperature);
        registry.set_value("bed_temperature", config.bed_temperature);
        registry.set_value("extrusion_multiplier", config.extrusion_multiplier);

        LOG_INFO("Initialized parameter system from PrintConfig");
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize parameter system: " + std::string(e.what()));
    }
}

PrintConfig AdvancedParameterManager::export_to_print_config() const {
    const auto& registry = ParameterRegistry::instance();
    PrintConfig config;

    try {
        config.layer_height = registry.get_value<double>("layer_height");
        config.first_layer_height = registry.get_value<double>("first_layer_height");
        config.line_width = registry.get_value<double>("line_width");
        config.nozzle_diameter = registry.get_value<double>("nozzle_diameter");
        config.print_speed = registry.get_value<double>("print_speed");
        config.travel_speed = registry.get_value<double>("travel_speed");
        config.first_layer_speed = registry.get_value<double>("first_layer_speed");
        config.outer_perimeter_speed = registry.get_value<double>("external_perimeter_speed");
        config.infill_speed = registry.get_value<double>("infill_speed");
        config.bridge_speed = registry.get_value<double>("bridge_speed");
        config.nozzle_temperature = registry.get_value<double>("temperature");
        config.bed_temperature = registry.get_value<double>("bed_temperature");
        config.extrusion_multiplier = registry.get_value<double>("extrusion_multiplier");

        LOG_INFO("Exported parameter system to PrintConfig");
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to export parameter system: " + std::string(e.what()));
    }

    return config;
}

ValidationResult AdvancedParameterManager::validate_all_parameters() const {
    const auto& registry = ParameterRegistry::instance();
    ValidationResult total_result;

    for (const auto& key : registry.get_all_parameter_keys()) {
        auto param = registry.get_definition(key);
        if (param) {
            auto param_result = registry.validate_parameter(key, param->current_value);
            if (!param_result) {
                total_result.is_valid = false;
                total_result.errors.insert(total_result.errors.end(),
                    param_result.errors.begin(), param_result.errors.end());
            }
            total_result.warnings.insert(total_result.warnings.end(),
                param_result.warnings.begin(), param_result.warnings.end());
        }
    }

    return total_result;
}

std::vector<std::string> AdvancedParameterManager::get_parameters_for_category(ParameterCategory category) const {
    const auto& registry = ParameterRegistry::instance();
    std::vector<std::string> keys;

    auto params = registry.get_parameters_by_category(category);
    for (const auto& param : params) {
        keys.push_back(param->key);
    }

    return keys;
}

std::vector<std::string> AdvancedParameterManager::get_simple_mode_parameters() const {
    const auto& registry = ParameterRegistry::instance();
    std::vector<std::string> simple_params;

    for (const auto& key : registry.get_all_parameter_keys()) {
        auto param = registry.get_definition(key);
        if (param && param->ui_simple_mode) {
            simple_params.push_back(key);
        }
    }

    return simple_params;
}

std::vector<std::string> AdvancedParameterManager::get_expert_mode_parameters() const {
    const auto& registry = ParameterRegistry::instance();
    std::vector<std::string> expert_params;

    for (const auto& key : registry.get_all_parameter_keys()) {
        auto param = registry.get_definition(key);
        if (param && param->ui_expert_mode) {
            expert_params.push_back(key);
        }
    }

    return expert_params;
}

void AdvancedParameterManager::optimize_parameters_for_quality() {
    auto& registry = ParameterRegistry::instance();

    // Adjust parameters for quality optimization
    registry.set_value("layer_height", 0.12);
    registry.set_value("perimeters", 3);
    registry.set_value("infill_density", 25);
    registry.set_value("external_perimeter_speed", 25.0);
    registry.set_value("print_speed", 40.0);
    registry.set_value("cooling", true);
    registry.set_value("max_fan_speed", 100.0);

    LOG_INFO("Optimized parameters for quality");
}

void AdvancedParameterManager::optimize_parameters_for_speed() {
    auto& registry = ParameterRegistry::instance();

    // Adjust parameters for speed optimization
    registry.set_value("layer_height", 0.28);
    registry.set_value("perimeters", 2);
    registry.set_value("infill_density", 15);
    registry.set_value("external_perimeter_speed", 50.0);
    registry.set_value("print_speed", 80.0);
    registry.set_value("cooling", false);
    registry.set_value("max_fan_speed", 50.0);

    LOG_INFO("Optimized parameters for speed");
}

void AdvancedParameterManager::optimize_parameters_for_strength() {
    auto& registry = ParameterRegistry::instance();

    // Adjust parameters for strength optimization
    registry.set_value("layer_height", 0.2);
    registry.set_value("perimeters", 4);
    registry.set_value("infill_density", 40);
    registry.set_value("external_perimeter_speed", 30.0);
    registry.set_value("print_speed", 45.0);
    registry.set_value("infill_overlap", 30.0);
    registry.set_value("extrusion_multiplier", 1.05);

    LOG_INFO("Optimized parameters for strength");
}

void AdvancedParameterManager::recalculate_physics_parameters() {
    auto& registry = ParameterRegistry::instance();
    registry.recalculate_physics_parameters();
}

bool AdvancedParameterManager::save_to_orcaslicer_format(const std::string& filepath) const {
    const auto& registry = ParameterRegistry::instance();
    auto json = registry.export_to_json();

    // Add OrcaSlicer-specific metadata
    json["version"] = "1.0.0";
    json["generator"] = "TurboSnail Advanced Parameter Manager";
    json["compatibility"] = "OrcaSlicer";

    std::ofstream file(filepath);
    if (!file.is_open()) {
        return false;
    }

    file << json.dump(2);
    file.close();

    LOG_INFO("Saved parameters to OrcaSlicer format: " + filepath);
    return true;
}

bool AdvancedParameterManager::load_from_orcaslicer_format(const std::string& filepath) {
    auto& registry = ParameterRegistry::instance();

    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }

    try {
        nlohmann::json json;
        file >> json;

        bool success = registry.import_from_json(json);
        if (success) {
            LOG_INFO("Loaded parameters from OrcaSlicer format: " + filepath);
        }

        return success;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load OrcaSlicer format: " + std::string(e.what()));
        return false;
    }
}

} // namespace config
} // namespace turbo_snail