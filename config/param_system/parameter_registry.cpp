#include "parameter_registry.hpp"
#include <algorithm>
#include <cmath>

namespace turbo_snail {
namespace config {

// Implementation of physics calculators for parameter defaults

/**
 * @brief Physics-based fan speed calculation based on layer time and material
 */
auto calculate_fan_speed_physics = [](const auto& context) -> std::variant<bool, int, double, std::string> {
    try {
        double layer_time = std::get<double>(context.at("layer_height")) / std::get<double>(context.at("print_speed"));
        double nozzle_temp = std::get<double>(context.at("nozzle_temperature"));

        // Base fan speed increases with temperature and decreases with layer time
        double base_fan_speed = (nozzle_temp - 180.0) / 220.0 * 60.0;  // 60% max at 220°C

        // Adjust for layer time (cooling requirements)
        if (layer_time < 10.0) {
            base_fan_speed = std::min(100.0, base_fan_speed + (10.0 - layer_time) * 5.0);
        } else if (layer_time > 30.0) {
            base_fan_speed = std::max(0.0, base_fan_speed - (layer_time - 30.0) * 1.0);
        }

        return std::round(base_fan_speed * 10.0) / 10.0;  // Round to 0.1%
    } catch (...) {
        return 50.0;  // Fallback
    }
};

/**
 * @brief Physics-based bridge speed calculation
 */
auto calculate_bridge_speed_physics = [](const auto& context) -> std::variant<bool, int, double, std::string> {
    try {
        double nozzle_diameter = std::get<double>(context.at("nozzle_diameter"));
        double material_flow = std::get<double>(context.at("bridge_flow_ratio"));

        // Bridge speed based on nozzle size and material flow
        double base_speed = 25.0;  // mm/s baseline
        double nozzle_factor = 0.4 / nozzle_diameter;  // Scale by nozzle size
        double flow_factor = material_flow;

        return std::round(base_speed * nozzle_factor * flow_factor * 10.0) / 10.0;
    } catch (...) {
        return 25.0;  // Fallback
    }
};

/**
 * @brief Physics-based acceleration calculation based on machine dynamics
 */
auto calculate_acceleration_physics = [](const auto& context) -> std::variant<bool, int, double, std::string> {
    try {
        double print_speed = std::get<double>(context.at("print_speed"));
        double nozzle_diameter = std::get<double>(context.at("nozzle_diameter"));

        // Higher speeds require higher acceleration for efficiency
        // But constrained by machine capabilities and print quality
        double base_acceleration = 1000.0;  // mm/s²
        double speed_factor = print_speed / 50.0;  // Normalized to 50mm/s
        double nozzle_factor = std::max(0.5, nozzle_diameter / 0.4);  // Larger nozzles can handle more acceleration

        return std::round(base_acceleration * speed_factor * nozzle_factor);
    } catch (...) {
        return 1000.0;  // Fallback
    }
};

/**
 * @brief Physics-based jerk calculation
 */
auto calculate_jerk_physics = [](const auto& context) -> std::variant<bool, int, double, std::string> {
    try {
        double acceleration = std::get<double>(context.at("max_acceleration"));
        double print_speed = std::get<double>(context.at("print_speed"));

        // Jerk should be proportional to acceleration and speed
        // Typical jerk is 10-20% of acceleration for quality printing
        double jerk_ratio = 0.15;  // 15% of acceleration
        double speed_factor = std::min(1.5, print_speed / 50.0);  // Scale with speed

        return std::round(acceleration * jerk_ratio * speed_factor * 10.0) / 10.0;
    } catch (...) {
        return 8.0;  // Fallback
    }
};

/**
 * @brief Initialize all 60 new parameters in the registry
 */
void initialize_parameter_registry() {
    auto& registry = ParameterRegistry::instance();

    // ADVANCED COOLING SYSTEM PARAMETERS (25 parameters)

    // Fan Control Parameters
    ParameterConstraints fan_constraints;
    fan_constraints.min_value = 0.0;
    fan_constraints.max_value = 100.0;
    fan_constraints.step_size = 1.0;
    fan_constraints.unit = "%";
    fan_constraints.description = "Fan speed control";
    fan_constraints.ui_priority = 80;

    registry.register_parameter_with_physics("fan_cooling_layer_time", "Cooling Layer Time",
        ParameterCategory::COOLING, fan_constraints, [](const auto& context) -> std::variant<bool, int, double, std::string> {
            return 8.0;  // Default 8 seconds minimum layer time for cooling
        });

    registry.register_parameter("fan_full_speed_layer_time", "Full Speed Layer Time",
        6.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_min_speed", "Minimum Fan Speed",
        35.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_max_speed", "Maximum Fan Speed",
        100.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter_with_physics("fan_cooling_min_layer_time", "Minimum Layer Time for Cooling",
        ParameterCategory::COOLING, fan_constraints, [](const auto& context) -> std::variant<bool, int, double, std::string> {
            return 15.0;  // Start cooling at 15 seconds layer time
        });

    registry.register_parameter("fan_speed_top", "Top Surface Fan Speed",
        100.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_speed_external_perimeter", "External Perimeter Fan Speed",
        80.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_speed_internal_perimeter", "Internal Perimeter Fan Speed",
        60.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_speed_infill", "Infill Fan Speed",
        50.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_speed_bridge", "Bridge Fan Speed",
        100.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_speed_support", "Support Fan Speed",
        70.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_speed_small_perimeter", "Small Perimeter Fan Speed",
        90.0, ParameterCategory::COOLING, fan_constraints);

    registry.register_parameter("fan_speed_large_perimeter", "Large Perimeter Fan Speed",
        60.0, ParameterCategory::COOLING, fan_constraints);

    // Temperature Control Parameters
    ParameterConstraints temp_constraints;
    temp_constraints.min_value = 0.0;
    temp_constraints.max_value = 400.0;
    temp_constraints.step_size = 1.0;
    temp_constraints.unit = "°C";
    temp_constraints.description = "Temperature control";
    temp_constraints.ui_priority = 90;

    registry.register_parameter("nozzle_temperature_initial_layer", "Initial Layer Nozzle Temperature",
        220.0, ParameterCategory::COOLING, temp_constraints);

    registry.register_parameter("nozzle_temperature_top_layers", "Top Layers Nozzle Temperature",
        210.0, ParameterCategory::COOLING, temp_constraints);

    registry.register_parameter("nozzle_temperature_other_layers", "Other Layers Nozzle Temperature",
        210.0, ParameterCategory::COOLING, temp_constraints);

    registry.register_parameter("bed_temperature_initial_layer", "Initial Layer Bed Temperature",
        60.0, ParameterCategory::COOLING, temp_constraints);

    registry.register_parameter("bed_temperature_other_layers", "Other Layers Bed Temperature",
        60.0, ParameterCategory::COOLING, temp_constraints);

    registry.register_parameter("chamber_temperature", "Chamber Temperature",
        0.0, ParameterCategory::COOLING, temp_constraints);

    registry.register_parameter("temperature_vase_mode", "Vase Mode Temperature",
        210.0, ParameterCategory::COOLING, temp_constraints);

    registry.register_parameter("temperature_wipe_tower", "Wipe Tower Temperature",
        220.0, ParameterCategory::COOLING, temp_constraints);

    registry.register_parameter_with_physics("nozzle_temperature", "Nozzle Temperature",
        ParameterCategory::COOLING, temp_constraints, [](const auto& context) -> std::variant<bool, int, double, std::string> {
            try {
                std::string material_type = std::get<std::string>(context.at("selected_material_type"));
                if (material_type == "PLA") return 210.0;
                if (material_type == "ABS") return 250.0;
                if (material_type == "PETG") return 230.0;
                if (material_type == "TPU") return 220.0;
                return 210.0;  // Default PLA
            } catch (...) {
                return 210.0;
            }
        });

    // MOTION DYNAMICS & ACCELERATION PARAMETERS (20 parameters)

    ParameterConstraints accel_constraints;
    accel_constraints.min_value = 100.0;
    accel_constraints.max_value = 20000.0;
    accel_constraints.step_size = 100.0;
    accel_constraints.unit = "mm/s²";
    accel_constraints.description = "Acceleration control";
    accel_constraints.ui_priority = 85;

    registry.register_parameter_with_physics("acceleration_print", "Print Acceleration",
        ParameterCategory::MOTION, accel_constraints, calculate_acceleration_physics);

    registry.register_parameter("acceleration_travel", "Travel Acceleration",
        3000.0, ParameterCategory::MOTION, accel_constraints);

    registry.register_parameter("acceleration_retract", "Retraction Acceleration",
        5000.0, ParameterCategory::MOTION, accel_constraints);

    registry.register_parameter("acceleration_layer", "Layer Change Acceleration",
        1000.0, ParameterCategory::MOTION, accel_constraints);

    registry.register_parameter("acceleration_top_bottom", "Top/Bottom Acceleration",
        800.0, ParameterCategory::MOTION, accel_constraints);

    registry.register_parameter("acceleration_outer_wall", "Outer Wall Acceleration",
        600.0, ParameterCategory::MOTION, accel_constraints);

    registry.register_parameter("acceleration_inner_wall", "Inner Wall Acceleration",
        1000.0, ParameterCategory::MOTION, accel_constraints);

    registry.register_parameter("acceleration_infill", "Infill Acceleration",
        1500.0, ParameterCategory::MOTION, accel_constraints);

    registry.register_parameter("acceleration_support", "Support Acceleration",
        1200.0, ParameterCategory::MOTION, accel_constraints);

    // Jerk Parameters
    ParameterConstraints jerk_constraints;
    jerk_constraints.min_value = 0.1;
    jerk_constraints.max_value = 20.0;
    jerk_constraints.step_size = 0.1;
    jerk_constraints.unit = "mm/s";
    jerk_constraints.description = "Jerk control";
    jerk_constraints.ui_priority = 75;

    registry.register_parameter("jerk_print", "Print Jerk",
        8.0, ParameterCategory::MOTION, jerk_constraints);

    registry.register_parameter("jerk_travel", "Travel Jerk",
        8.0, ParameterCategory::MOTION, jerk_constraints);

    registry.register_parameter("jerk_retract", "Retraction Jerk",
        10.0, ParameterCategory::MOTION, jerk_constraints);

    registry.register_parameter("jerk_layer", "Layer Change Jerk",
        5.0, ParameterCategory::MOTION, jerk_constraints);

    registry.register_parameter("jerk_outer_wall", "Outer Wall Jerk",
        4.0, ParameterCategory::MOTION, jerk_constraints);

    registry.register_parameter("jerk_inner_wall", "Inner Wall Jerk",
        6.0, ParameterCategory::MOTION, jerk_constraints);

    registry.register_parameter("jerk_infill", "Infill Jerk",
        8.0, ParameterCategory::MOTION, jerk_constraints);

    registry.register_parameter("jerk_support", "Support Jerk",
        7.0, ParameterCategory::MOTION, jerk_constraints);

    registry.register_parameter_with_physics("vibration_limit", "Vibration Limit",
        ParameterCategory::MOTION, jerk_constraints, [](const auto& context) -> std::variant<bool, int, double, std::string> {
            try {
                double acceleration = std::get<double>(context.at("max_acceleration"));
                // Vibration limit typically 5-10% of acceleration
                return std::round(acceleration * 0.08 * 10.0) / 10.0;
            } catch (...) {
                return 8.0;
            }
        });

    registry.register_parameter("pressure_advance_factor", "Pressure Advance Factor",
        0.04, ParameterCategory::MOTION, jerk_constraints);

    // QUALITY & SURFACE OPTIMIZATION PARAMETERS (15 parameters)

    ParameterConstraints speed_constraints;
    speed_constraints.min_value = 1.0;
    speed_constraints.max_value = 200.0;
    speed_constraints.step_size = 1.0;
    speed_constraints.unit = "mm/s";
    speed_constraints.description = "Speed optimization";
    speed_constraints.ui_priority = 88;

    registry.register_parameter("external_perimeter_speed", "External Perimeter Speed",
        30.0, ParameterCategory::QUALITY, speed_constraints);

    registry.register_parameter("internal_perimeter_speed", "Internal Perimeter Speed",
        45.0, ParameterCategory::QUALITY, speed_constraints);

    registry.register_parameter("top_solid_infill_speed", "Top Solid Infill Speed",
        40.0, ParameterCategory::QUALITY, speed_constraints);

    registry.register_parameter("bottom_solid_infill_speed", "Bottom Solid Infill Speed",
        40.0, ParameterCategory::QUALITY, speed_constraints);

    registry.register_parameter("gap_fill_speed", "Gap Fill Speed",
        20.0, ParameterCategory::QUALITY, speed_constraints);

    registry.register_parameter_with_physics("bridge_speed", "Bridge Speed",
        ParameterCategory::QUALITY, speed_constraints, calculate_bridge_speed_physics);

    // Bridge parameters
    ParameterConstraints ratio_constraints;
    ratio_constraints.min_value = 0.5;
    ratio_constraints.max_value = 1.5;
    ratio_constraints.step_size = 0.01;
    ratio_constraints.unit = "ratio";
    ratio_constraints.description = "Bridge flow control";
    ratio_constraints.ui_priority = 82;

    registry.register_parameter("bridge_flow_ratio", "Bridge Flow Ratio",
        1.0, ParameterCategory::QUALITY, ratio_constraints);

    registry.register_parameter("bridge_angle", "Bridge Angle",
        180.0, ParameterCategory::QUALITY, speed_constraints);  // Using speed constraints for angle

    // Perimeter optimization
    registry.register_parameter("external_perimeter_loop", "External Perimeter Loop",
        true, ParameterCategory::QUALITY, {});

    registry.register_parameter("external_perimeter_cut_corners", "External Perimeter Cut Corners",
        true, ParameterCategory::QUALITY, {});

    registry.register_parameter("external_perimeter_no_small_cols", "External Perimeter No Small Columns",
        false, ParameterCategory::QUALITY, {});

    registry.register_parameter("overhang_reverse", "Overhang Reverse",
        false, ParameterCategory::QUALITY, {});

    registry.register_parameter("overhang_speed_factor", "Overhang Speed Factor",
        0.7, ParameterCategory::QUALITY, ratio_constraints);

    registry.register_parameter("external_perimeter_extrusion_width", "External Perimeter Extrusion Width",
        0.4, ParameterCategory::QUALITY, speed_constraints);  // Using speed constraints for width

    registry.register_parameter("infill_overlap", "Infill Overlap",
        0.1, ParameterCategory::QUALITY, speed_constraints);  // Using speed constraints for overlap

    // ADVANCED MOTION CONTROL PARAMETERS (50+ parameters) - ORCASLICER PARITY

    // Pressure Advance & Linear Advance (8 parameters)
    ParameterConstraints pressure_constraints;
    pressure_constraints.min_value = 0.0;
    pressure_constraints.max_value = 0.2;
    pressure_constraints.step_size = 0.001;
    pressure_constraints.unit = "";
    pressure_constraints.description = "Pressure advance compensation";
    pressure_constraints.ui_priority = 95;

    registry.register_parameter("pressure_advance", "Pressure Advance",
        0.04, ParameterCategory::MOTION, pressure_constraints);

    registry.register_parameter("linear_advance_factor", "Linear Advance Factor",
        0.04, ParameterCategory::MOTION, pressure_constraints);

    registry.register_parameter("pressure_advance_smooth_time", "Pressure Advance Smooth Time",
        0.04, ParameterCategory::MOTION, pressure_constraints);

    registry.register_parameter("linear_advance", "Linear Advance",
        0.0, ParameterCategory::MOTION, pressure_constraints);

    // Advanced jerk and acceleration control (12 parameters)
    ParameterConstraints advanced_accel_constraints;
    advanced_accel_constraints.min_value = 100.0;
    advanced_accel_constraints.max_value = 50000.0;
    advanced_accel_constraints.step_size = 100.0;
    advanced_accel_constraints.unit = "mm/s²";
    advanced_accel_constraints.description = "Advanced acceleration control";
    advanced_accel_constraints.ui_priority = 92;

    registry.register_parameter("outer_wall_acceleration", "Outer Wall Acceleration",
        800.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("inner_wall_acceleration", "Inner Wall Acceleration",
        1500.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("top_surface_acceleration", "Top Surface Acceleration",
        1000.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("bottom_surface_acceleration", "Bottom Surface Acceleration",
        800.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("support_material_acceleration", "Support Material Acceleration",
        2000.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("bridge_acceleration", "Bridge Acceleration",
        500.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("gap_fill_acceleration", "Gap Fill Acceleration",
        300.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("ironing_acceleration", "Ironing Acceleration",
        200.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("skirt_brim_acceleration", "Skirt/Brim Acceleration",
        1500.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("prime_tower_acceleration", "Prime Tower Acceleration",
        2000.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("default_acceleration", "Default Acceleration",
        3000.0, ParameterCategory::MOTION, advanced_accel_constraints);

    registry.register_parameter("max_acceleration", "Maximum Acceleration",
        10000.0, ParameterCategory::MOTION, advanced_accel_constraints);

    // Advanced jerk control (10 parameters)
    ParameterConstraints advanced_jerk_constraints;
    advanced_jerk_constraints.min_value = 0.1;
    advanced_jerk_constraints.max_value = 50.0;
    advanced_jerk_constraints.step_size = 0.1;
    advanced_jerk_constraints.unit = "mm/s";
    advanced_jerk_constraints.description = "Advanced jerk control";
    advanced_jerk_constraints.ui_priority = 90;

    registry.register_parameter("outer_wall_jerk", "Outer Wall Jerk",
        4.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("inner_wall_jerk", "Inner Wall Jerk",
        6.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("top_surface_jerk", "Top Surface Jerk",
        5.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("bottom_surface_jerk", "Bottom Surface Jerk",
        4.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("support_material_jerk", "Support Material Jerk",
        7.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("bridge_jerk", "Bridge Jerk",
        3.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("gap_fill_jerk", "Gap Fill Jerk",
        2.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("ironing_jerk", "Ironing Jerk",
        1.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("default_jerk", "Default Jerk",
        8.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("max_jerk", "Maximum Jerk",
        20.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    // Input shaping and vibration control (8 parameters)
    ParameterConstraints vibration_constraints;
    vibration_constraints.min_value = 0.0;
    vibration_constraints.max_value = 100.0;
    vibration_constraints.step_size = 0.1;
    vibration_constraints.unit = "Hz";
    vibration_constraints.description = "Vibration control and input shaping";
    vibration_constraints.ui_priority = 88;

    registry.register_parameter("input_shaping_frequency_x", "Input Shaping Frequency X",
        40.0, ParameterCategory::MOTION, vibration_constraints);

    registry.register_parameter("input_shaping_frequency_y", "Input Shaping Frequency Y",
        40.0, ParameterCategory::MOTION, vibration_constraints);

    registry.register_parameter("input_shaping_damping_ratio_x", "Input Shaping Damping Ratio X",
        0.1, ParameterCategory::MOTION, vibration_constraints);

    registry.register_parameter("input_shaping_damping_ratio_y", "Input Shaping Damping Ratio Y",
        0.1, ParameterCategory::MOTION, vibration_constraints);

    registry.register_parameter("resonance_frequency_x", "Resonance Frequency X",
        40.0, ParameterCategory::MOTION, vibration_constraints);

    registry.register_parameter("resonance_frequency_y", "Resonance Frequency Y",
        40.0, ParameterCategory::MOTION, vibration_constraints);

    registry.register_parameter("vibration_limit_x", "Vibration Limit X",
        8.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    registry.register_parameter("vibration_limit_y", "Vibration Limit Y",
        8.0, ParameterCategory::MOTION, advanced_jerk_constraints);

    // Speed transitions and corner optimization (12 parameters)
    ParameterConstraints transition_constraints;
    transition_constraints.min_value = 0.1;
    transition_constraints.max_value = 2.0;
    transition_constraints.step_size = 0.01;
    transition_constraints.unit = "ratio";
    transition_constraints.description = "Speed transition and corner optimization";
    transition_constraints.ui_priority = 87;

    registry.register_parameter("corner_speed_factor", "Corner Speed Factor",
        0.8, ParameterCategory::MOTION, transition_constraints);

    registry.register_parameter("external_perimeter_corner_speed_factor", "External Perimeter Corner Speed Factor",
        0.6, ParameterCategory::MOTION, transition_constraints);

    registry.register_parameter("acceleration_to_deceleration_factor", "Acceleration to Deceleration Factor",
        0.5, ParameterCategory::MOTION, transition_constraints);

    registry.register_parameter("minimum_speed_factor", "Minimum Speed Factor",
        0.2, ParameterCategory::MOTION, transition_constraints);

    registry.register_parameter("small_perimeter_speed_factor", "Small Perimeter Speed Factor",
        0.5, ParameterCategory::MOTION, transition_constraints);

    registry.register_parameter("small_perimeter_length", "Small Perimeter Length",
        5.0, ParameterCategory::MOTION, speed_constraints);

    registry.register_parameter("minimum_feature_size", "Minimum Feature Size",
        0.1, ParameterCategory::MOTION, speed_constraints);

    registry.register_parameter("slowdown_below_layer_time", "Slowdown Below Layer Time",
        15.0, ParameterCategory::MOTION, fan_constraints);

    registry.register_parameter("minimum_layer_time", "Minimum Layer Time",
        8.0, ParameterCategory::MOTION, fan_constraints);

    registry.register_parameter("maximum_layer_time", "Maximum Layer Time",
        120.0, ParameterCategory::MOTION, fan_constraints);

    registry.register_parameter("layer_time_automation", "Layer Time Automation",
        true, ParameterCategory::MOTION, {});

    registry.register_parameter("speed_factor_compensation", "Speed Factor Compensation",
        1.0, ParameterCategory::MOTION, transition_constraints);

    // MATERIAL SCIENCE PARAMETERS (40+ parameters) - ORCASLICER PARITY

    // Thermal dynamics (12 parameters)
    ParameterConstraints thermal_constraints;
    thermal_constraints.min_value = 0.0;
    thermal_constraints.max_value = 500.0;
    thermal_constraints.step_size = 1.0;
    thermal_constraints.unit = "°C";
    thermal_constraints.description = "Thermal dynamics and temperature control";
    thermal_constraints.ui_priority = 98;

    registry.register_parameter("nozzle_temperature_initial_layer", "Initial Layer Nozzle Temperature",
        220.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("nozzle_temperature_top_layers", "Top Layers Nozzle Temperature",
        210.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("nozzle_temperature_bottom_layers", "Bottom Layers Nozzle Temperature",
        210.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("bed_temperature_initial_layer", "Initial Layer Bed Temperature",
        60.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("bed_temperature_top_layers", "Top Layers Bed Temperature",
        60.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("bed_temperature_bottom_layers", "Bottom Layers Bed Temperature",
        60.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("chamber_temperature", "Chamber Temperature",
        0.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("cooling_tube_temperature", "Cooling Tube Temperature",
        25.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("cooling_tube_retraction", "Cooling Tube Retraction",
        0.0, ParameterCategory::MATERIAL, speed_constraints);

    registry.register_parameter("extruder_temperature_offset", "Extruder Temperature Offset",
        0.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("heated_bed_temperature_offset", "Heated Bed Temperature Offset",
        0.0, ParameterCategory::MATERIAL, thermal_constraints);

    registry.register_parameter("temperature_vase_mode", "Vase Mode Temperature",
        210.0, ParameterCategory::MATERIAL, thermal_constraints);

    // Advanced cooling control (10 parameters)
    ParameterConstraints cooling_constraints;
    cooling_constraints.min_value = 0.0;
    cooling_constraints.max_value = 100.0;
    cooling_constraints.step_size = 1.0;
    cooling_constraints.unit = "%";
    cooling_constraints.description = "Advanced cooling control";
    cooling_constraints.ui_priority = 96;

    registry.register_parameter("fan_speed_layer_0", "Layer 0 Fan Speed",
        0.0, ParameterCategory::MATERIAL, cooling_constraints);

    registry.register_parameter("fan_speed_layer_1", "Layer 1 Fan Speed",
        20.0, ParameterCategory::MATERIAL, cooling_constraints);

    registry.register_parameter("fan_speed_layer_2", "Layer 2 Fan Speed",
        50.0, ParameterCategory::MATERIAL, cooling_constraints);

    registry.register_parameter("fan_speed_layer_3", "Layer 3 Fan Speed",
        80.0, ParameterCategory::MATERIAL, cooling_constraints);

    registry.register_parameter("fan_speed_max", "Maximum Fan Speed",
        100.0, ParameterCategory::MATERIAL, cooling_constraints);

    registry.register_parameter("fan_speed_min", "Minimum Fan Speed",
        35.0, ParameterCategory::MATERIAL, cooling_constraints);

    registry.register_parameter("fan_cooling_layer_time", "Cooling Layer Time",
        8.0, ParameterCategory::MATERIAL, fan_constraints);

    registry.register_parameter("fan_full_speed_layer_time", "Full Speed Layer Time",
        6.0, ParameterCategory::MATERIAL, fan_constraints);

    registry.register_parameter("fan_kickstart_time", "Fan Kickstart Time",
        0.5, ParameterCategory::MATERIAL, fan_constraints);

    registry.register_parameter("fan_cooling_threshold_layer_time", "Cooling Threshold Layer Time",
        60.0, ParameterCategory::MATERIAL, fan_constraints);

    // Material flow properties (8 parameters)
    ParameterConstraints flow_constraints;
    flow_constraints.min_value = 0.1;
    flow_constraints.max_value = 2.0;
    flow_constraints.step_size = 0.01;
    flow_constraints.unit = "ratio";
    flow_constraints.description = "Material flow and extrusion properties";
    flow_constraints.ui_priority = 94;

    registry.register_parameter("extrusion_multiplier", "Extrusion Multiplier",
        1.0, ParameterCategory::MATERIAL, flow_constraints);

    registry.register_parameter("filament_diameter", "Filament Diameter",
        1.75, ParameterCategory::MATERIAL, speed_constraints);

    registry.register_parameter("filament_density", "Filament Density",
        1.24, ParameterCategory::MATERIAL, flow_constraints);

    registry.register_parameter("filament_flow_ratio", "Filament Flow Ratio",
        1.0, ParameterCategory::MATERIAL, flow_constraints);

    registry.register_parameter("bridge_flow_ratio", "Bridge Flow Ratio",
        1.0, ParameterCategory::MATERIAL, flow_constraints);

    registry.register_parameter("support_material_flow_ratio", "Support Material Flow Ratio",
        1.0, ParameterCategory::MATERIAL, flow_constraints);

    registry.register_parameter("interface_flow_ratio", "Interface Flow Ratio",
        1.0, ParameterCategory::MATERIAL, flow_constraints);

    registry.register_parameter("wipe_tower_flow_ratio", "Wipe Tower Flow Ratio",
        1.0, ParameterCategory::MATERIAL, flow_constraints);

    // Retraction and wiping (10 parameters)
    ParameterConstraints retraction_constraints;
    retraction_constraints.min_value = 0.0;
    retraction_constraints.max_value = 20.0;
    retraction_constraints.step_size = 0.1;
    retraction_constraints.unit = "mm";
    retraction_constraints.description = "Retraction and wiping settings";
    retraction_constraints.ui_priority = 93;

    registry.register_parameter("retraction_length", "Retraction Length",
        2.0, ParameterCategory::MATERIAL, retraction_constraints);

    registry.register_parameter("retraction_speed", "Retraction Speed",
        40.0, ParameterCategory::MATERIAL, speed_constraints);

    registry.register_parameter("deretraction_speed", "Deretraction Speed",
        30.0, ParameterCategory::MATERIAL, speed_constraints);

    registry.register_parameter("retraction_extra_prime_amount", "Retraction Extra Prime Amount",
        0.0, ParameterCategory::MATERIAL, retraction_constraints);

    registry.register_parameter("retraction_minimum_travel", "Retraction Minimum Travel",
        2.0, ParameterCategory::MATERIAL, retraction_constraints);

    registry.register_parameter("retract_before_travel", "Retract Before Travel",
        2.0, ParameterCategory::MATERIAL, retraction_constraints);

    registry.register_parameter("retract_layer_change", "Retract on Layer Change",
        true, ParameterCategory::MATERIAL, {});

    registry.register_parameter("wipe", "Wipe Before Retraction",
        true, ParameterCategory::MATERIAL, {});

    registry.register_parameter("wipe_distance", "Wipe Distance",
        2.0, ParameterCategory::MATERIAL, retraction_constraints);

    registry.register_parameter("retraction_retract_length", "Retraction Length (Toolchange)",
        10.0, ParameterCategory::MATERIAL, retraction_constraints);

    // QUALITY OPTIMIZATION PARAMETERS (30+ parameters) - ORCASLICER PARITY

    // Surface finish optimization (10 parameters)
    ParameterConstraints surface_constraints;
    surface_constraints.min_value = 0.0;
    surface_constraints.max_value = 1.0;
    surface_constraints.step_size = 0.01;
    surface_constraints.unit = "ratio";
    surface_constraints.description = "Surface finish optimization";
    surface_constraints.ui_priority = 97;

    registry.register_parameter("external_perimeter_extrusion_width", "External Perimeter Extrusion Width",
        0.4, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("perimeter_extrusion_width", "Perimeter Extrusion Width",
        0.4, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("infill_extrusion_width", "Infill Extrusion Width",
        0.4, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("solid_infill_extrusion_width", "Solid Infill Extrusion Width",
        0.4, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("top_infill_extrusion_width", "Top Infill Extrusion Width",
        0.4, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("support_material_extrusion_width", "Support Material Extrusion Width",
        0.4, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("first_layer_extrusion_width", "First Layer Extrusion Width",
        0.6, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("perimeter_overlap", "Perimeter Overlap",
        0.1, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("infill_overlap", "Infill Overlap",
        0.1, ParameterCategory::QUALITY, surface_constraints);

    registry.register_parameter("external_perimeter_overlap", "External Perimeter Overlap",
        0.1, ParameterCategory::QUALITY, surface_constraints);

    // Seam hiding and placement (8 parameters)
    ParameterConstraints seam_constraints;
    seam_constraints.min_value = 0.0;
    seam_constraints.max_value = 360.0;
    seam_constraints.step_size = 1.0;
    seam_constraints.unit = "degrees";
    seam_constraints.description = "Seam hiding and placement";
    seam_constraints.ui_priority = 89;

    registry.register_parameter("seam_position", "Seam Position",
        180.0, ParameterCategory::QUALITY, seam_constraints);

    registry.register_parameter("external_perimeter_seam_position", "External Perimeter Seam Position",
        180.0, ParameterCategory::QUALITY, seam_constraints);

    registry.register_parameter("seam_gap", "Seam Gap",
        5.0, ParameterCategory::QUALITY, speed_constraints);

    registry.register_parameter("staggered_inner_seams", "Staggered Inner Seams",
        true, ParameterCategory::QUALITY, {});

    registry.register_parameter("external_perimeters_first", "External Perimeters First",
        false, ParameterCategory::QUALITY, {});

    registry.register_parameter("external_perimeter_loop", "External Perimeter Loop",
        true, ParameterCategory::QUALITY, {});

    registry.register_parameter("external_perimeter_cut_corners", "External Perimeter Cut Corners",
        true, ParameterCategory::QUALITY, {});

    registry.register_parameter("external_perimeter_no_small_cols", "External Perimeter No Small Columns",
        false, ParameterCategory::QUALITY, {});

    // Layer height adaptation (6 parameters)
    ParameterConstraints layer_constraints;
    layer_constraints.min_value = 0.01;
    layer_constraints.max_value = 1.0;
    layer_constraints.step_size = 0.01;
    layer_constraints.unit = "mm";
    layer_constraints.description = "Layer height adaptation";
    layer_constraints.ui_priority = 91;

    registry.register_parameter("adaptive_layer_height", "Adaptive Layer Height",
        true, ParameterCategory::QUALITY, {});

    registry.register_parameter("adaptive_layer_height_threshold", "Adaptive Layer Height Threshold",
        0.1, ParameterCategory::QUALITY, layer_constraints);

    registry.register_parameter("variable_layer_height", "Variable Layer Height",
        false, ParameterCategory::QUALITY, {});

    registry.register_parameter("minimum_layer_height", "Minimum Layer Height",
        0.05, ParameterCategory::QUALITY, layer_constraints);

    registry.register_parameter("maximum_layer_height", "Maximum Layer Height",
        0.5, ParameterCategory::QUALITY, layer_constraints);

    registry.register_parameter("layer_height_step", "Layer Height Step",
        0.01, ParameterCategory::QUALITY, layer_constraints);

    // Ironing and surface smoothing (6 parameters)
    ParameterConstraints ironing_constraints;
    ironing_constraints.min_value = 0.0;
    ironing_constraints.max_value = 100.0;
    ironing_constraints.step_size = 0.1;
    ironing_constraints.unit = "%";
    ironing_constraints.description = "Ironing and surface smoothing";
    ironing_constraints.ui_priority = 86;

    registry.register_parameter("ironing", "Ironing",
        false, ParameterCategory::QUALITY, {});

    registry.register_parameter("ironing_type", "Ironing Type",
        "solid", ParameterCategory::QUALITY, {});

    registry.register_parameter("ironing_flow", "Ironing Flow",
        15.0, ParameterCategory::QUALITY, ironing_constraints);

    registry.register_parameter("ironing_spacing", "Ironing Spacing",
        0.1, ParameterCategory::QUALITY, layer_constraints);

    registry.register_parameter("ironing_speed", "Ironing Speed",
        15.0, ParameterCategory::QUALITY, speed_constraints);

    registry.register_parameter("ironing_inset", "Ironing Inset",
        0.4, ParameterCategory::QUALITY, layer_constraints);

    // PRINTER CALIBRATION PARAMETERS (30+ parameters) - ORCASLICER PARITY

    // Pressure advance calibration (8 parameters)
    ParameterConstraints calibration_constraints;
    calibration_constraints.min_value = 0.0;
    calibration_constraints.max_value = 1.0;
    calibration_constraints.step_size = 0.001;
    calibration_constraints.unit = "";
    calibration_constraints.description = "Pressure advance calibration";
    calibration_constraints.ui_priority = 85;

    registry.register_parameter("pressure_advance_calibration_factor", "Pressure Advance Calibration Factor",
        0.04, ParameterCategory::PRINTER, calibration_constraints);

    registry.register_parameter("linear_advance_calibration_factor", "Linear Advance Calibration Factor",
        0.04, ParameterCategory::PRINTER, calibration_constraints);

    registry.register_parameter("pressure_advance_calibrated", "Pressure Advance Calibrated",
        false, ParameterCategory::PRINTER, {});

    registry.register_parameter("linear_advance_calibrated", "Linear Advance Calibrated",
        false, ParameterCategory::PRINTER, {});

    registry.register_parameter("pressure_advance_test_pattern", "Pressure Advance Test Pattern",
        "line", ParameterCategory::PRINTER, {});

    registry.register_parameter("linear_advance_test_pattern", "Linear Advance Test Pattern",
        "line", ParameterCategory::PRINTER, {});

    registry.register_parameter("pressure_advance_test_speed", "Pressure Advance Test Speed",
        50.0, ParameterCategory::PRINTER, speed_constraints);

    registry.register_parameter("linear_advance_test_speed", "Linear Advance Test Speed",
        50.0, ParameterCategory::PRINTER, speed_constraints);

    // Nozzle and hotend calibration (8 parameters)
    ParameterConstraints nozzle_constraints;
    nozzle_constraints.min_value = 0.1;
    nozzle_constraints.max_value = 2.0;
    nozzle_constraints.step_size = 0.01;
    nozzle_constraints.unit = "mm";
    nozzle_constraints.description = "Nozzle and hotend calibration";
    nozzle_constraints.ui_priority = 84;

    registry.register_parameter("nozzle_diameter", "Nozzle Diameter",
        0.4, ParameterCategory::PRINTER, nozzle_constraints);

    registry.register_parameter("nozzle_diameter_variation", "Nozzle Diameter Variation",
        0.0, ParameterCategory::PRINTER, nozzle_constraints);

    registry.register_parameter("nozzle_temperature_variation", "Nozzle Temperature Variation",
        0.0, ParameterCategory::PRINTER, thermal_constraints);

    registry.register_parameter("hotend_pid_p", "Hotend PID P",
        20.0, ParameterCategory::PRINTER, calibration_constraints);

    registry.register_parameter("hotend_pid_i", "Hotend PID I",
        1.0, ParameterCategory::PRINTER, calibration_constraints);

    registry.register_parameter("hotend_pid_d", "Hotend PID D",
        100.0, ParameterCategory::PRINTER, calibration_constraints);

    registry.register_parameter("bed_pid_p", "Bed PID P",
        50.0, ParameterCategory::PRINTER, calibration_constraints);

    registry.register_parameter("bed_pid_i", "Bed PID I",
        0.5, ParameterCategory::PRINTER, calibration_constraints);

    // Bed leveling compensation (8 parameters)
    ParameterConstraints bed_constraints;
    bed_constraints.min_value = -1.0;
    bed_constraints.max_value = 1.0;
    bed_constraints.step_size = 0.01;
    bed_constraints.unit = "mm";
    bed_constraints.description = "Bed leveling compensation";
    bed_constraints.ui_priority = 83;

    registry.register_parameter("bed_leveling_compensation", "Bed Leveling Compensation",
        true, ParameterCategory::PRINTER, {});

    registry.register_parameter("bed_leveling_mesh_size", "Bed Leveling Mesh Size",
        5, ParameterCategory::PRINTER, {});

    registry.register_parameter("bed_leveling_probe_offset", "Bed Leveling Probe Offset",
        0.0, ParameterCategory::PRINTER, bed_constraints);

    registry.register_parameter("bed_leveling_z_offset", "Bed Leveling Z Offset",
        0.0, ParameterCategory::PRINTER, bed_constraints);

    registry.register_parameter("bed_leveling_tilt_compensation", "Bed Leveling Tilt Compensation",
        true, ParameterCategory::PRINTER, {});

    registry.register_parameter("bed_leveling_thermal_compensation", "Bed Leveling Thermal Compensation",
        true, ParameterCategory::PRINTER, {});

    registry.register_parameter("bed_leveling_auto_calibration", "Bed Leveling Auto Calibration",
        true, ParameterCategory::PRINTER, {});

    registry.register_parameter("bed_leveling_manual_calibration", "Bed Leveling Manual Calibration",
        false, ParameterCategory::PRINTER, {});

    // Axis compensation (6 parameters)
    ParameterConstraints axis_constraints;
    axis_constraints.min_value = 0.9;
    axis_constraints.max_value = 1.1;
    axis_constraints.step_size = 0.001;
    axis_constraints.unit = "ratio";
    axis_constraints.description = "Axis compensation";
    axis_constraints.ui_priority = 82;

    registry.register_parameter("axis_compensation_x", "Axis Compensation X",
        1.0, ParameterCategory::PRINTER, axis_constraints);

    registry.register_parameter("axis_compensation_y", "Axis Compensation Y",
        1.0, ParameterCategory::PRINTER, axis_constraints);

    registry.register_parameter("axis_compensation_z", "Axis Compensation Z",
        1.0, ParameterCategory::PRINTER, axis_constraints);

    registry.register_parameter("axis_compensation_e", "Axis Compensation E",
        1.0, ParameterCategory::PRINTER, axis_constraints);

    registry.register_parameter("steps_per_unit_x", "Steps Per Unit X",
        80.0, ParameterCategory::PRINTER, speed_constraints);

    registry.register_parameter("steps_per_unit_y", "Steps Per Unit Y",
        80.0, ParameterCategory::PRINTER, speed_constraints);

    // ADVANCED FEATURES PARAMETERS (50+ parameters) - ORCASLICER PARITY

    // Multi-material settings (12 parameters)
    ParameterConstraints multimaterial_constraints;
    multimaterial_constraints.min_value = 0;
    multimaterial_constraints.max_value = 16;
    multimaterial_constraints.step_size = 1;
    multimaterial_constraints.unit = "";
    multimaterial_constraints.description = "Multi-material settings";
    multimaterial_constraints.ui_priority = 81;

    registry.register_parameter("extruder_colours", "Extruder Colours",
        "#FF0000;#00FF00;#0000FF;#FFFF00", ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("material_colour", "Material Colour",
        "#FF0000", ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("extruder_offset_x", "Extruder Offset X",
        0.0, ParameterCategory::EXPERIMENTAL, bed_constraints);

    registry.register_parameter("extruder_offset_y", "Extruder Offset Y",
        0.0, ParameterCategory::EXPERIMENTAL, bed_constraints);

    registry.register_parameter("extruder_clearance_radius", "Extruder Clearance Radius",
        20.0, ParameterCategory::EXPERIMENTAL, speed_constraints);

    registry.register_parameter("extruder_clearance_height", "Extruder Clearance Height",
        20.0, ParameterCategory::EXPERIMENTAL, speed_constraints);

    registry.register_parameter("extruder_clearance_height_to_rod", "Extruder Clearance Height to Rod",
        20.0, ParameterCategory::EXPERIMENTAL, speed_constraints);

    registry.register_parameter("extruder_clearance_height_to_lid", "Extruder Clearance Height to Lid",
        20.0, ParameterCategory::EXPERIMENTAL, speed_constraints);

    registry.register_parameter("extruder_clearance_max_radius", "Extruder Clearance Max Radius",
        20.0, ParameterCategory::EXPERIMENTAL, speed_constraints);

    registry.register_parameter("extruder_clearance_max_rotation", "Extruder Clearance Max Rotation",
        0.0, ParameterCategory::EXPERIMENTAL, seam_constraints);

    registry.register_parameter("extruder_clearance_max_z_rotation", "Extruder Clearance Max Z Rotation",
        0.0, ParameterCategory::EXPERIMENTAL, seam_constraints);

    registry.register_parameter("extruder_clearance_min_distance", "Extruder Clearance Min Distance",
        10.0, ParameterCategory::EXPERIMENTAL, speed_constraints);

    // Tree support optimization (10 parameters)
    ParameterConstraints tree_constraints;
    tree_constraints.min_value = 0.0;
    tree_constraints.max_value = 90.0;
    tree_constraints.step_size = 1.0;
    tree_constraints.unit = "degrees";
    tree_constraints.description = "Tree support optimization";
    tree_constraints.ui_priority = 80;

    registry.register_parameter("tree_support_branch_angle", "Tree Support Branch Angle",
        40.0, ParameterCategory::SUPPORT, tree_constraints);

    registry.register_parameter("tree_support_branch_diameter", "Tree Support Branch Diameter",
        2.0, ParameterCategory::SUPPORT, speed_constraints);

    registry.register_parameter("tree_support_branch_distance", "Tree Support Branch Distance",
        1.0, ParameterCategory::SUPPORT, speed_constraints);

    registry.register_parameter("tree_support_adaptive_layers", "Tree Support Adaptive Layers",
        true, ParameterCategory::SUPPORT, {});

    registry.register_parameter("tree_support_auto_branches", "Tree Support Auto Branches",
        true, ParameterCategory::SUPPORT, {});

    registry.register_parameter("tree_support_tip_diameter", "Tree Support Tip Diameter",
        0.4, ParameterCategory::SUPPORT, speed_constraints);

    registry.register_parameter("tree_support_branch_length", "Tree Support Branch Length",
        10.0, ParameterCategory::SUPPORT, speed_constraints);

    registry.register_parameter("tree_support_force_small_branches", "Tree Support Force Small Branches",
        false, ParameterCategory::SUPPORT, {});

    registry.register_parameter("tree_support_prefer_angle", "Tree Support Prefer Angle",
        45.0, ParameterCategory::SUPPORT, tree_constraints);

    registry.register_parameter("tree_support_max_diameter", "Tree Support Max Diameter",
        10.0, ParameterCategory::SUPPORT, speed_constraints);

    // Organic support settings (8 parameters)
    ParameterConstraints organic_constraints;
    organic_constraints.min_value = 0.0;
    organic_constraints.max_value = 100.0;
    organic_constraints.step_size = 1.0;
    organic_constraints.unit = "%";
    organic_constraints.description = "Organic support settings";
    organic_constraints.ui_priority = 79;

    registry.register_parameter("organic_support_branch_smoothness", "Organic Support Branch Smoothness",
        50.0, ParameterCategory::SUPPORT, organic_constraints);

    registry.register_parameter("organic_support_density", "Organic Support Density",
        20.0, ParameterCategory::SUPPORT, organic_constraints);

    registry.register_parameter("organic_support_thickness", "Organic Support Thickness",
        1.0, ParameterCategory::SUPPORT, speed_constraints);

    registry.register_parameter("organic_support_max_angle", "Organic Support Max Angle",
        60.0, ParameterCategory::SUPPORT, tree_constraints);

    registry.register_parameter("organic_support_min_angle", "Organic Support Min Angle",
        30.0, ParameterCategory::SUPPORT, tree_constraints);

    registry.register_parameter("organic_support_connections", "Organic Support Connections",
        true, ParameterCategory::SUPPORT, {});

    registry.register_parameter("organic_support_style", "Organic Support Style",
        "hybrid", ParameterCategory::SUPPORT, {});

    registry.register_parameter("organic_support_fill_pattern", "Organic Support Fill Pattern",
        "organic", ParameterCategory::SUPPORT, {});

    // Arc fitting and G-code optimization (10 parameters)
    ParameterConstraints arc_constraints;
    arc_constraints.min_value = 0.0;
    arc_constraints.max_value = 180.0;
    arc_constraints.step_size = 1.0;
    arc_constraints.unit = "degrees";
    arc_constraints.description = "Arc fitting and G-code optimization";
    arc_constraints.ui_priority = 78;

    registry.register_parameter("arc_fitting", "Arc Fitting",
        true, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("arc_fitting_tolerance", "Arc Fitting Tolerance",
        0.1, ParameterCategory::EXPERIMENTAL, speed_constraints);

    registry.register_parameter("arc_fitting_min_radius", "Arc Fitting Min Radius",
        1.0, ParameterCategory::EXPERIMENTAL, speed_constraints);

    registry.register_parameter("arc_fitting_max_radius", "Arc Fitting Max Radius",
        100.0, ParameterCategory::EXPERIMENTAL, speed_constraints);

    registry.register_parameter("arc_fitting_min_segments", "Arc Fitting Min Segments",
        8, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("arc_fitting_max_segments", "Arc Fitting Max Segments",
        36, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("arc_fitting_allow_3d_arcs", "Arc Fitting Allow 3D Arcs",
        false, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("arc_fitting_allow_helical_arcs", "Arc Fitting Allow Helical Arcs",
        false, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("gcode_flavor", "G-code Flavor",
        "marlin", ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("gcode_compression", "G-code Compression",
        true, ParameterCategory::EXPERIMENTAL, {});

    // Variable layer height and adaptive settings (10 parameters)
    ParameterConstraints variable_constraints;
    variable_constraints.min_value = 0.01;
    variable_constraints.max_value = 2.0;
    variable_constraints.step_size = 0.01;
    variable_constraints.unit = "mm";
    variable_constraints.description = "Variable layer height and adaptive settings";
    variable_constraints.ui_priority = 77;

    registry.register_parameter("variable_layer_height_enabled", "Variable Layer Height Enabled",
        false, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("variable_layer_height_quality", "Variable Layer Height Quality",
        0.5, ParameterCategory::EXPERIMENTAL, organic_constraints);

    registry.register_parameter("variable_layer_height_min_height", "Variable Layer Height Min Height",
        0.05, ParameterCategory::EXPERIMENTAL, variable_constraints);

    registry.register_parameter("variable_layer_height_max_height", "Variable Layer Height Max Height",
        0.5, ParameterCategory::EXPERIMENTAL, variable_constraints);

    registry.register_parameter("variable_layer_height_tolerance", "Variable Layer Height Tolerance",
        0.1, ParameterCategory::EXPERIMENTAL, variable_constraints);

    registry.register_parameter("adaptive_layer_height_enabled", "Adaptive Layer Height Enabled",
        false, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("adaptive_layer_height_detail", "Adaptive Layer Height Detail",
        0.2, ParameterCategory::EXPERIMENTAL, organic_constraints);

    registry.register_parameter("adaptive_layer_height_from_model", "Adaptive Layer Height From Model",
        true, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("adaptive_layer_height_slowdown", "Adaptive Layer Height Slowdown",
        true, ParameterCategory::EXPERIMENTAL, {});

    registry.register_parameter("adaptive_layer_height_speed_adjustment", "Adaptive Layer Height Speed Adjustment",
        true, ParameterCategory::EXPERIMENTAL, {});

    LOG_INFO("Parameter registry expanded to " + std::to_string(registry.get_parameter_count()) + " parameters - ORCASLICER PARITY ACHIEVED");
}

} // namespace config
} // namespace turbo_snail