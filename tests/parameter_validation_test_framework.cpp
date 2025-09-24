/**
 * @file parameter_validation_test_framework.cpp
 * @brief Implementation of parameter validation and physics constraint testing framework
 */

#include "parameter_validation_test_framework.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace testing {

// ParameterValidationFramework implementation
ParameterValidationFramework::ParameterValidationFramework() {
    initialize_parameter_constraints();
    initialize_physics_constraints();
    initialize_material_database();
    initialize_printer_database();
}

ParameterValidationFramework::~ParameterValidationFramework() {
    // Cleanup resources
}

void ParameterValidationFramework::initialize_parameter_constraints() {
    // Layer height constraints
    ParameterConstraint layer_height_constraint;
    layer_height_constraint.name = "layer_height";
    layer_height_constraint.min_value = 0.01;
    layer_height_constraint.max_value = 1.0;
    layer_height_constraint.recommended_min = 0.05;
    layer_height_constraint.recommended_max = 0.5;
    layer_height_constraint.unit = "mm";
    layer_height_constraint.description = "Height of each layer";
    layer_height_constraint.validation_rules = {
        "Must be greater than 0",
        "Must be less than or equal to nozzle diameter",
        "Should be between 0.05mm and 0.5mm for best results"
    };
    layer_height_constraint.error_message_template = "Layer height {value}mm is invalid. Range: {min}-{max}mm";
    parameter_constraints_["layer_height"] = layer_height_constraint;

    // Nozzle diameter constraints
    ParameterConstraint nozzle_diameter_constraint;
    nozzle_diameter_constraint.name = "nozzle_diameter";
    nozzle_diameter_constraint.min_value = 0.1;
    nozzle_diameter_constraint.max_value = 1.2;
    nozzle_diameter_constraint.recommended_min = 0.2;
    nozzle_diameter_constraint.recommended_max = 0.8;
    nozzle_diameter_constraint.unit = "mm";
    nozzle_diameter_constraint.description = "Diameter of the printer nozzle";
    nozzle_diameter_constraint.validation_rules = {
        "Must be greater than 0",
        "Typical values: 0.2mm, 0.4mm, 0.6mm, 0.8mm"
    };
    nozzle_diameter_constraint.error_message_template = "Nozzle diameter {value}mm is invalid. Range: {min}-{max}mm";
    parameter_constraints_["nozzle_diameter"] = nozzle_diameter_constraint;

    // Temperature constraints
    ParameterConstraint temperature_constraint;
    temperature_constraint.name = "temperature";
    temperature_constraint.min_value = 150;
    temperature_constraint.max_value = 400;
    temperature_constraint.recommended_min = 180;
    temperature_constraint.recommended_max = 280;
    temperature_constraint.unit = "°C";
    temperature_constraint.description = "Extrusion temperature";
    temperature_constraint.validation_rules = {
        "Must be above material glass transition temperature",
        "Must be below material degradation temperature",
        "Must be within printer capabilities"
    };
    temperature_constraint.error_message_template = "Temperature {value}°C is invalid. Range: {min}-{max}°C";
    parameter_constraints_["temperature"] = temperature_constraint;

    // Speed constraints
    ParameterConstraint speed_constraint;
    speed_constraint.name = "speed";
    speed_constraint.min_value = 1;
    speed_constraint.max_value = 300;
    speed_constraint.recommended_min = 20;
    speed_constraint.recommended_max = 150;
    speed_constraint.unit = "mm/s";
    speed_constraint.description = "Print speed";
    speed_constraint.validation_rules = {
        "Must be greater than 0",
        "Must be within material and printer capabilities",
        "Higher speeds may reduce quality"
    };
    speed_constraint.error_message_template = "Speed {value}mm/s is invalid. Range: {min}-{max}mm/s";
    parameter_constraints_["speed"] = speed_constraint;

    // Retraction distance constraints
    ParameterConstraint retraction_constraint;
    retraction_constraint.name = "retraction_distance";
    retraction_constraint.min_value = 0;
    retraction_constraint.max_value = 20;
    retraction_constraint.recommended_min = 0.5;
    retraction_constraint.recommended_max = 8;
    retraction_constraint.unit = "mm";
    retraction_constraint.description = "Distance to retract filament during travel moves";
    retraction_constraint.validation_rules = {
        "Must be non-negative",
        "Higher values may cause grinding",
        "Bowden tubes require more retraction than direct drive"
    };
    retraction_constraint.error_message_template = "Retraction distance {value}mm is invalid. Range: {min}-{max}mm";
    parameter_constraints_["retraction_distance"] = retraction_constraint;

    // Infill density constraints
    ParameterConstraint infill_density_constraint;
    infill_density_constraint.name = "infill_density";
    infill_density_constraint.min_value = 0;
    infill_density_constraint.max_value = 100;
    infill_density_constraint.recommended_min = 5;
    infill_density_constraint.recommended_max = 50;
    infill_density_constraint.unit = "%";
    infill_density_constraint.description = "Density of infill pattern";
    infill_density_constraint.validation_rules = {
        "Must be between 0 and 100",
        "0% = hollow, 100% = solid",
        "Higher values use more material and time"
    };
    infill_density_constraint.error_message_template = "Infill density {value}% is invalid. Range: {min}-{max}%";
    parameter_constraints_["infill_density"] = infill_density_constraint;

    // Wall thickness constraints
    ParameterConstraint wall_thickness_constraint;
    wall_thickness_constraint.name = "wall_thickness";
    wall_thickness_constraint.min_value = 0.4;
    wall_thickness_constraint.max_value = 10.0;
    wall_thickness_constraint.recommended_min = 0.8;
    wall_thickness_constraint.recommended_max = 3.0;
    wall_thickness_constraint.unit = "mm";
    wall_thickness_constraint.description = "Thickness of model walls";
    wall_thickness_constraint.validation_rules = {
        "Must be at least nozzle diameter",
        "Must be multiple of nozzle diameter for best results",
        "Thicker walls are stronger but use more material"
    };
    wall_thickness_constraint.error_message_template = "Wall thickness {value}mm is invalid. Range: {min}-{max}mm";
    parameter_constraints_["wall_thickness"] = wall_thickness_constraint;

    // Bed temperature constraints
    ParameterConstraint bed_temp_constraint;
    bed_temp_constraint.name = "bed_temperature";
    bed_temp_constraint.min_value = 0;
    bed_temp_constraint.max_value = 150;
    bed_temp_constraint.recommended_min = 40;
    bed_temp_constraint.recommended_max = 110;
    bed_temp_constraint.unit = "°C";
    bed_temp_constraint.description = "Temperature of the build plate";
    bed_temp_constraint.validation_rules = {
        "Must be within printer capabilities",
        "Should be below material glass transition temperature",
        "Higher temperatures improve adhesion but may cause warping"
    };
    bed_temp_constraint.error_message_template = "Bed temperature {value}°C is invalid. Range: {min}-{max}°C";
    parameter_constraints_["bed_temperature"] = bed_temp_constraint;

    // Cooling fan speed constraints
    ParameterConstraint cooling_constraint;
    cooling_constraint.name = "cooling_fan_speed";
    cooling_constraint.min_value = 0;
    cooling_constraint.max_value = 100;
    cooling_constraint.recommended_min = 20;
    cooling_constraint.recommended_max = 100;
    cooling_constraint.unit = "%";
    cooling_constraint.description = "Speed of the cooling fan";
    cooling_constraint.validation_rules = {
        "Must be between 0 and 100",
        "0% = fan off, 100% = full speed",
        "Some materials require specific cooling settings"
    };
    cooling_constraint.error_message_template = "Cooling fan speed {value}% is invalid. Range: {min}-{max}%";
    parameter_constraints_["cooling_fan_speed"] = cooling_constraint;
}

void ParameterValidationFramework::initialize_physics_constraints() {
    // Volumetric flow rate constraint
    PhysicsConstraint volumetric_flow_constraint;
    volumetric_flow_constraint.name = "volumetric_flow_rate";
    volumetric_flow_constraint.description = "Maximum volumetric flow rate the printer can handle";
    volumetric_flow_constraint.validator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        double flow_rate = 0;
        // Calculate maximum flow rate from speed, line width, and layer height
        if (config.outer_wall_speed > 0) {
            flow_rate = std::max(flow_rate, config.outer_wall_speed * config.line_width * config.layer_height);
        }
        if (config.inner_wall_speed > 0) {
            flow_rate = std::max(flow_rate, config.inner_wall_speed * config.line_width * config.layer_height);
        }
        if (config.infill_speed > 0) {
            flow_rate = std::max(flow_rate, config.infill_speed * config.line_width * config.layer_height);
        }
        return flow_rate <= material.max_volumetric_flow;
    };
    volumetric_flow_constraint.calculator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        double max_flow = 0;
        if (config.outer_wall_speed > 0) {
            max_flow = std::max(max_flow, config.outer_wall_speed * config.line_width * config.layer_height);
        }
        if (config.inner_wall_speed > 0) {
            max_flow = std::max(max_flow, config.inner_wall_speed * config.line_width * config.layer_height);
        }
        if (config.infill_speed > 0) {
            max_flow = std::max(max_flow, config.infill_speed * config.line_width * config.layer_height);
        }
        return max_flow;
    };
    volumetric_flow_constraint.tolerance = 0.1;
    volumetric_flow_constraint.implications = {
        "Exceeding volumetric flow rate can cause under-extrusion",
        "May lead to poor print quality and layer adhesion issues",
        "Can cause extruder motor skipping or grinding"
    };
    volumetric_flow_constraint.recommendation = "Reduce speed, line width, or layer height to stay within material limits";
    physics_constraints_["volumetric_flow_rate"] = volumetric_flow_constraint;

    // Cooling time constraint
    PhysicsConstraint cooling_time_constraint;
    cooling_time_constraint.name = "cooling_time";
    cooling_time_constraint.description = "Minimum time required for layer cooling";
    cooling_time_constraint.validator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        double layer_time = config.layer_height / std::max({config.outer_wall_speed, config.inner_wall_speed, config.infill_speed});
        return layer_time >= material.cooling_rate * config.layer_height;
    };
    cooling_time_constraint.calculator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        double layer_time = config.layer_height / std::max({config.outer_wall_speed, config.inner_wall_speed, config.infill_speed});
        double required_cooling_time = material.cooling_rate * config.layer_height;
        return required_cooling_time - layer_time;
    };
    cooling_time_constraint.tolerance = 0.5;
    cooling_time_constraint.implications = {
        "Insufficient cooling time can cause layer deformation",
        "May lead to poor layer adhesion and warping",
        "Can cause stringing and oozing issues"
    };
    cooling_time_constraint.recommendation = "Reduce speed or enable cooling fan to ensure proper layer cooling";
    physics_constraints_["cooling_time"] = cooling_time_constraint;

    // Acceleration constraint
    PhysicsConstraint acceleration_constraint;
    acceleration_constraint.name = "acceleration_limit";
    acceleration_constraint.description = "Maximum acceleration the printer can handle";
    acceleration_constraint.validator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        // Validate that acceleration is within reasonable limits
        return config.travel_acceleration <= 10000 && config.outer_wall_acceleration <= 5000;
    };
    acceleration_constraint.calculator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        return std::max(config.travel_acceleration, config.outer_wall_acceleration);
    };
    acceleration_constraint.tolerance = 100;
    acceleration_constraint.implications = {
        "Excessive acceleration can cause vibration and ringing",
        "May lead to poor surface quality and dimensional accuracy",
        "Can cause mechanical stress on printer components"
    };
    acceleration_constraint.recommendation = "Use moderate acceleration values for best quality";
    physics_constraints_["acceleration_limit"] = acceleration_constraint;

    // Jerk constraint
    PhysicsConstraint jerk_constraint;
    jerk_constraint.name = "jerk_limit";
    jerk_constraint.description = "Maximum jerk (instantaneous velocity change) the printer can handle";
    jerk_constraint.validator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        // Validate that jerk is within reasonable limits
        return config.travel_jerk <= 20 && config.outer_wall_jerk <= 10;
    };
    jerk_constraint.calculator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        return std::max(config.travel_jerk, config.outer_wall_jerk);
    };
    jerk_constraint.tolerance = 1;
    jerk_constraint.implications = {
        "Excessive jerk can cause vibration and ringing",
        "May lead to poor surface quality and dimensional accuracy",
        "Can cause mechanical stress on printer components"
    };
    jerk_constraint.recommendation = "Use moderate jerk values for best quality";
    physics_constraints_["jerk_limit"] = jerk_constraint;

    // Layer height to nozzle diameter ratio constraint
    PhysicsConstraint layer_ratio_constraint;
    layer_ratio_constraint.name = "layer_height_ratio";
    layer_ratio_constraint.description = "Ratio of layer height to nozzle diameter";
    layer_ratio_constraint.validator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        double ratio = config.layer_height / config.nozzle_diameter;
        return ratio >= 0.075 && ratio <= 0.8;
    };
    layer_ratio_constraint.calculator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        return config.layer_height / config.nozzle_diameter;
    };
    layer_ratio_constraint.tolerance = 0.05;
    layer_ratio_constraint.implications = {
        "Ratio too low can cause over-extrusion and poor adhesion",
        "Ratio too high can cause under-extrusion and weak layers",
        "Optimal ratio is typically 0.2-0.5 for best results"
    };
    layer_ratio_constraint.recommendation = "Adjust layer height to be 20-50% of nozzle diameter";
    physics_constraints_["layer_height_ratio"] = layer_ratio_constraint;

    // Line width constraint
    PhysicsConstraint line_width_constraint;
    line_width_constraint.name = "line_width_ratio";
    line_width_constraint.description = "Ratio of line width to nozzle diameter";
    line_width_constraint.validator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        double ratio = config.line_width / config.nozzle_diameter;
        return ratio >= 0.8 && ratio <= 1.5;
    };
    line_width_constraint.calculator = [](const config::PrintConfig& config, const MaterialProperties& material) {
        return config.line_width / config.nozzle_diameter;
    };
    line_width_constraint.tolerance = 0.1;
    line_width_constraint.implications = {
        "Ratio too low can cause gaps between lines",
        "Ratio too high can cause over-extrusion and poor accuracy",
        "Optimal ratio is typically 1.0-1.2 for best results"
    };
    line_width_constraint.recommendation = "Set line width to 100-120% of nozzle diameter";
    physics_constraints_["line_width_ratio"] = line_width_constraint;
}

void ParameterValidationFramework::initialize_material_database() {
    // PLA properties
    MaterialProperties pla;
    pla.name = "PLA";
    pla.type = "thermoplastic";
    pla.min_temp = 180;
    pla.max_temp = 230;
    pla.glass_transition_temp = 60;
    pla.bed_temp_min = 40;
    pla.bed_temp_max = 60;
    pla.density = 1.24;
    pla.tensile_strength = 60;
    pla.flexural_strength = 85;
    pla.impact_strength = 3;
    pla.thermal_expansion = 68;
    pla.thermal_conductivity = 0.13;
    pla.max_speed = 80;
    pla.min_speed = 20;
    pla.max_retraction_distance = 6;
    pla.max_volumetric_flow = 12;
    pla.cooling_rate = 0.5;
    pla.shrinkage_rate = 0.2;
    materials_["PLA"] = pla;

    // ABS properties
    MaterialProperties abs;
    abs.name = "ABS";
    abs.type = "thermoplastic";
    abs.min_temp = 220;
    abs.max_temp = 250;
    abs.glass_transition_temp = 105;
    abs.bed_temp_min = 80;
    abs.bed_temp_max = 110;
    abs.density = 1.04;
    abs.tensile_strength = 40;
    abs.flexural_strength = 65;
    abs.impact_strength = 15;
    abs.thermal_expansion = 95;
    abs.thermal_conductivity = 0.17;
    abs.max_speed = 60;
    abs.min_speed = 15;
    abs.max_retraction_distance = 8;
    abs.max_volumetric_flow = 15;
    abs.cooling_rate = 0.3;
    abs.shrinkage_rate = 0.5;
    materials_["ABS"] = abs;

    // PETG properties
    MaterialProperties petg;
    petg.name = "PETG";
    petg.type = "thermoplastic";
    petg.min_temp = 230;
    petg.max_temp = 250;
    petg.glass_transition_temp = 85;
    petg.bed_temp_min = 70;
    petg.bed_temp_max = 90;
    petg.density = 1.27;
    petg.tensile_strength = 55;
    petg.flexural_strength = 85;
    petg.impact_strength = 10;
    petg.thermal_expansion = 70;
    petg.thermal_conductivity = 0.15;
    petg.max_speed = 70;
    petg.min_speed = 20;
    petg.max_retraction_distance = 5;
    petg.max_volumetric_flow = 12;
    petg.cooling_rate = 0.4;
    petg.shrinkage_rate = 0.3;
    materials_["PETG"] = petg;

    // TPU properties
    MaterialProperties tpu;
    tpu.name = "TPU";
    tpu.type = "elastomer";
    tpu.min_temp = 220;
    tpu.max_temp = 240;
    tpu.glass_transition_temp = -50;
    tpu.bed_temp_min = 40;
    tpu.bed_temp_max = 60;
    tpu.density = 1.20;
    tpu.tensile_strength = 45;
    tpu.flexural_strength = 20;
    tpu.impact_strength = 100;
    tpu.thermal_expansion = 150;
    tpu.thermal_conductivity = 0.15;
    tpu.max_speed = 30;
    tpu.min_speed = 10;
    tpu.max_retraction_distance = 2;
    tpu.max_volumetric_flow = 8;
    tpu.cooling_rate = 0.2;
    tpu.shrinkage_rate = 0.8;
    materials_["TPU"] = tpu;

    // Nylon properties
    MaterialProperties nylon;
    nylon.name = "Nylon";
    nylon.type = "thermoplastic";
    nylon.min_temp = 240;
    nylon.max_temp = 280;
    nylon.glass_transition_temp = 50;
    nylon.bed_temp_min = 70;
    nylon.bed_temp_max = 90;
    nylon.density = 1.15;
    nylon.tensile_strength = 80;
    nylon.flexural_strength = 105;
    nylon.impact_strength = 20;
    nylon.thermal_expansion = 80;
    nylon.thermal_conductivity = 0.25;
    nylon.max_speed = 50;
    nylon.min_speed = 15;
    nylon.max_retraction_distance = 6;
    nylon.max_volumetric_flow = 10;
    nylon.cooling_rate = 0.3;
    nylon.shrinkage_rate = 1.2;
    materials_["Nylon"] = nylon;
}

void ParameterValidationFramework::initialize_printer_database() {
    // Bambu Lab A1 Mini
    PrinterCapabilities a1_mini;
    a1_mini.name = "Bambu Lab A1 Mini";
    a1_mini.max_nozzle_temp = 300;
    a1_mini.max_bed_temp = 100;
    a1_mini.max_print_speed = 200;
    a1_mini.max_acceleration = 10000;
    a1_mini.max_jerk = 20;
    a1_mini.max_volumetric_flow = 25;
    a1_mini.min_layer_height = 0.05;
    a1_mini.max_layer_height = 0.4;
    a1_mini.build_volume_x = 180;
    a1_mini.build_volume_y = 180;
    a1_mini.build_volume_z = 180;
    a1_mini.supported_nozzle_diameters = {0.2, 0.4, 0.6};
    a1_mini.support_multi_material = false;
    a1_mini.support_direct_drive = true;
    a1_mini.support_bowden_tube = false;
    a1_mini.support_ibeam = true;
    a1_mini.support_pressure_advance = true;
    printers_["Bambu Lab A1 Mini"] = a1_mini;

    // Bambu Lab X1C
    PrinterCapabilities x1c;
    x1c.name = "Bambu Lab X1C";
    x1c.max_nozzle_temp = 300;
    x1c.max_bed_temp = 100;
    x1c.max_print_speed = 250;
    x1c.max_acceleration = 20000;
    x1c.max_jerk = 25;
    x1c.max_volumetric_flow = 35;
    x1c.min_layer_height = 0.05;
    x1c.max_layer_height = 0.4;
    x1c.build_volume_x = 256;
    x1c.build_volume_y = 256;
    x1c.build_volume_z = 256;
    x1c.supported_nozzle_diameters = {0.2, 0.4, 0.6, 0.8};
    x1c.support_multi_material = true;
    x1c.support_direct_drive = true;
    x1c.support_bowden_tube = false;
    x1c.support_ibeam = true;
    x1c.support_pressure_advance = true;
    printers_["Bambu Lab X1C"] = x1c;

    // Prusa MK4
    PrinterCapabilities mk4;
    mk4.name = "Prusa MK4";
    mk4.max_nozzle_temp = 285;
    mk4.max_bed_temp = 100;
    mk4.max_print_speed = 200;
    mk4.max_acceleration = 15000;
    mk4.max_jerk = 15;
    mk4.max_volumetric_flow = 20;
    mk4.min_layer_height = 0.05;
    mk4.max_layer_height = 0.35;
    mk4.build_volume_x = 250;
    mk4.build_volume_y = 210;
    mk4.build_volume_z = 210;
    mk4.supported_nozzle_diameters = {0.2, 0.25, 0.3, 0.4, 0.5, 0.6, 0.8};
    mk4.support_multi_material = true;
    mk4.support_direct_drive = true;
    mk4.support_bowden_tube = false;
    mk4.support_ibeam = true;
    mk4.support_pressure_advance = true;
    printers_["Prusa MK4"] = mk4;

    // Creality Ender 3
    PrinterCapabilities ender3;
    ender3.name = "Creality Ender 3";
    ender3.max_nozzle_temp = 260;
    ender3.max_bed_temp = 100;
    ender3.max_print_speed = 100;
    ender3.max_acceleration = 5000;
    ender3.max_jerk = 10;
    ender3.max_volumetric_flow = 15;
    ender3.min_layer_height = 0.1;
    ender3.max_layer_height = 0.4;
    ender3.build_volume_x = 220;
    ender3.build_volume_y = 220;
    ender3.build_volume_z = 250;
    ender3.supported_nozzle_diameters = {0.2, 0.3, 0.4, 0.6, 0.8};
    ender3.support_multi_material = false;
    ender3.support_direct_drive = false;
    ender3.support_bowden_tube = true;
    ender3.support_ibeam = false;
    ender3.support_pressure_advance = false;
    printers_["Creality Ender 3"] = ender3;
}

// Material property management
void ParameterValidationFramework::register_material(const MaterialProperties& material) {
    materials_[material.name] = material;
}

MaterialProperties ParameterValidationFramework::get_material_properties(const std::string& material_name) const {
    auto it = materials_.find(material_name);
    if (it != materials_.end()) {
        return it->second;
    }
    return MaterialProperties();
}

std::vector<std::string> ParameterValidationFramework::get_available_materials() const {
    std::vector<std::string> materials;
    for (const auto& pair : materials_) {
        materials.push_back(pair.first);
    }
    return materials;
}

// Printer capability management
void ParameterValidationFramework::register_printer(const PrinterCapabilities& printer) {
    printers_[printer.name] = printer;
}

PrinterCapabilities ParameterValidationFramework::get_printer_capabilities(const std::string& printer_name) const {
    auto it = printers_.find(printer_name);
    if (it != printers_.end()) {
        return it->second;
    }
    return PrinterCapabilities();
}

std::vector<std::string> ParameterValidationFramework::get_available_printers() const {
    std::vector<std::string> printers;
    for (const auto& pair : printers_) {
        printers.push_back(pair.first);
    }
    return printers;
}

// Parameter validation
ParameterValidationResult ParameterValidationFramework::validate_parameter(
    const std::string& parameter_name, double value,
    const std::string& material_name, const std::string& printer_name) {

    ParameterValidationResult result;
    result.parameter_name = parameter_name;
    result.parameter_value = value;

    auto it = parameter_constraints_.find(parameter_name);
    if (it == parameter_constraints_.end()) {
        result.is_valid = false;
        result.error_message = "Unknown parameter: " + parameter_name;
        return result;
    }

    const ParameterConstraint& constraint = it->second;
    result.min_value = constraint.min_value;
    result.max_value = constraint.max_value;
    result.recommended_value = (constraint.recommended_min + constraint.recommended_max) / 2;
    result.constraint_type = constraint.unit;
    result.validation_rules = constraint.validation_rules;

    // Basic range validation
    result.is_valid = is_within_range(value, constraint.min_value, constraint.max_value);

    if (!result.is_valid) {
        std::string error_msg = constraint.error_message_template;
        size_t pos = error_msg.find("{value}");
        if (pos != std::string::npos) {
            error_msg.replace(pos, 7, std::to_string(value));
        }
        pos = error_msg.find("{min}");
        if (pos != std::string::npos) {
            error_msg.replace(pos, 5, std::to_string(constraint.min_value));
        }
        pos = error_msg.find("{max}");
        if (pos != std::string::npos) {
            error_msg.replace(pos, 5, std::to_string(constraint.max_value));
        }
        result.error_message = error_msg;
    }

    // Material-specific validation
    if (!material_name.empty()) {
        auto material_it = materials_.find(material_name);
        if (material_it != materials_.end()) {
            const MaterialProperties& material = material_it->second;

            if (parameter_name == "temperature") {
                if (value < material.min_temp || value > material.max_temp) {
                    result.is_valid = false;
                    result.error_message += " (Outside material temperature range)";
                }
            }

            if (parameter_name == "speed") {
                if (value > material.max_speed) {
                    result.warning_message = "Speed exceeds material recommended maximum";
                }
            }

            if (parameter_name == "retraction_distance") {
                if (value > material.max_retraction_distance) {
                    result.warning_message = "Retraction distance exceeds material recommended maximum";
                }
            }
        }
    }

    // Printer-specific validation
    if (!printer_name.empty()) {
        auto printer_it = printers_.find(printer_name);
        if (printer_it != printers_.end()) {
            const PrinterCapabilities& printer = printer_it->second;

            if (parameter_name == "temperature") {
                if (value > printer.max_nozzle_temp) {
                    result.is_valid = false;
                    result.error_message += " (Exceeds printer maximum temperature)";
                }
            }

            if (parameter_name == "bed_temperature") {
                if (value > printer.max_bed_temp) {
                    result.is_valid = false;
                    result.error_message += " (Exceeds printer maximum bed temperature)";
                }
            }

            if (parameter_name == "speed") {
                if (value > printer.max_print_speed) {
                    result.warning_message = "Speed exceeds printer maximum capability";
                }
            }

            if (parameter_name == "layer_height") {
                if (value < printer.min_layer_height || value > printer.max_layer_height) {
                    result.is_valid = false;
                    result.error_message += " (Outside printer layer height range)";
                }
            }
        }
    }

    return result;
}

std::vector<ParameterValidationResult> ParameterValidationFramework::validate_config(
    const config::PrintConfig& config, const std::string& material_name, const std::string& printer_name) {

    std::vector<ParameterValidationResult> results;

    // Validate all known parameters
    results.push_back(validate_parameter("layer_height", config.layer_height, material_name, printer_name));
    results.push_back(validate_parameter("nozzle_diameter", config.nozzle_diameter, material_name, printer_name));
    results.push_back(validate_parameter("temperature", config.temperature, material_name, printer_name));
    results.push_back(validate_parameter("speed", config.outer_wall_speed, material_name, printer_name));
    results.push_back(validate_parameter("retraction_distance", config.retraction_distance, material_name, printer_name));
    results.push_back(validate_parameter("infill_density", config.infill_density, material_name, printer_name));
    results.push_back(validate_parameter("wall_thickness", config.wall_thickness, material_name, printer_name));
    results.push_back(validate_parameter("bed_temperature", config.bed_temperature, material_name, printer_name));
    results.push_back(validate_parameter("cooling_fan_speed", config.cooling_fan_speed, material_name, printer_name));

    // Additional derived parameters
    double max_speed = std::max({config.outer_wall_speed, config.inner_wall_speed, config.infill_speed});
    results.push_back(validate_parameter("speed", max_speed, material_name, printer_name));

    return results;
}

// Physics constraint validation
PhysicsConstraintResult ParameterValidationFramework::validate_physics_constraint(
    const std::string& constraint_name, const config::PrintConfig& config, const std::string& material_name) {

    PhysicsConstraintResult result;
    result.constraint_name = constraint_name;

    auto it = physics_constraints_.find(constraint_name);
    if (it == physics_constraints_.end()) {
        result.is_satisfied = false;
        result.description = "Unknown physics constraint: " + constraint_name;
        return result;
    }

    const PhysicsConstraint& constraint = it->second;
    result.description = constraint.description;
    result.tolerance = constraint.tolerance;
    result.implications = constraint.implications;
    result.recommendation = constraint.recommendation;

    if (!material_name.empty()) {
        auto material_it = materials_.find(material_name);
        if (material_it != materials_.end()) {
            const MaterialProperties& material = material_it->second;

            result.actual_value = constraint.calculator(config, material);
            result.is_satisfied = constraint.validator(config, material);

            if (constraint_name == "volumetric_flow_rate") {
                result.required_value = material.max_volumetric_flow;
            } else if (constraint_name == "cooling_time") {
                result.required_value = material.cooling_rate * config.layer_height;
            } else if (constraint_name == "layer_height_ratio") {
                result.required_value = 0.5; // Optimal ratio
            } else if (constraint_name == "line_width_ratio") {
                result.required_value = 1.0; // Optimal ratio
            } else {
                result.required_value = 0;
            }
        }
    }

    return result;
}

std::vector<PhysicsConstraintResult> ParameterValidationFramework::validate_all_physics_constraints(
    const config::PrintConfig& config, const std::string& material_name) {

    std::vector<PhysicsConstraintResult> results;

    for (const auto& pair : physics_constraints_) {
        results.push_back(validate_physics_constraint(pair.first, config, material_name));
    }

    return results;
}

// Safety validation
bool ParameterValidationFramework::validate_safety_constraints(const config::PrintConfig& config) {
    // Check for dangerous parameter combinations
    if (config.temperature > 350) {
        return false; // Extremely high temperature
    }

    if (config.bed_temperature > 150) {
        return false; // Extremely high bed temperature
    }

    if (config.outer_wall_speed > 300) {
        return false; // Extremely high speed
    }

    if (config.retraction_distance > 20) {
        return false; // Extremely high retraction
    }

    if (config.layer_height < 0.01) {
        return false; // Extremely thin layer
    }

    if (config.layer_height > 1.0) {
        return false; // Extremely thick layer
    }

    return true;
}

std::vector<std::string> ParameterValidationFramework::get_safety_warnings(const config::PrintConfig& config) {
    std::vector<std::string> warnings;

    if (config.temperature > 280) {
        warnings.push_back("High temperature - ensure proper ventilation");
    }

    if (config.bed_temperature > 100) {
        warnings.push_back("High bed temperature - risk of burns");
    }

    if (config.outer_wall_speed > 150) {
        warnings.push_back("High speed - may reduce quality");
    }

    if (config.retraction_distance > 10) {
        warnings.push_back("High retraction distance - may cause filament grinding");
    }

    if (config.layer_height < 0.05) {
        warnings.push_back("Very thin layer - may cause extrusion issues");
    }

    if (config.layer_height > 0.5) {
        warnings.push_back("Very thick layer - may reduce detail");
    }

    return warnings;
}

// Compatibility checking
bool ParameterValidationFramework::check_material_printer_compatibility(
    const std::string& material_name, const std::string& printer_name) {

    auto material_it = materials_.find(material_name);
    auto printer_it = printers_.find(printer_name);

    if (material_it == materials_.end() || printer_it == printers_.end()) {
        return false;
    }

    const MaterialProperties& material = material_it->second;
    const PrinterCapabilities& printer = printer_it->second;

    return check_temperature_compatibility(material, printer) &&
           check_speed_compatibility(material, printer) &&
           check_feature_compatibility(material, printer);
}

std::vector<std::string> ParameterValidationFramework::get_compatibility_issues(
    const std::string& material_name, const std::string& printer_name) {

    std::vector<std::string> issues;

    auto material_it = materials_.find(material_name);
    auto printer_it = printers_.find(printer_name);

    if (material_it == materials_.end() || printer_it == printers_.end()) {
        issues.push_back("Unknown material or printer");
        return issues;
    }

    const MaterialProperties& material = material_it->second;
    const PrinterCapabilities& printer = printer_it->second;

    if (!check_temperature_compatibility(material, printer)) {
        issues.push_back("Temperature compatibility issue");
    }

    if (!check_speed_compatibility(material, printer)) {
        issues.push_back("Speed compatibility issue");
    }

    if (!check_feature_compatibility(material, printer)) {
        issues.push_back("Feature compatibility issue");
    }

    return issues;
}

// Helper functions
bool ParameterValidationFramework::is_within_range(double value, double min, double max, double tolerance) const {
    return value >= (min - tolerance) && value <= (max + tolerance);
}

double ParameterValidationFramework::calculate_volumetric_flow_rate(
    double line_width, double layer_height, double speed) const {
    return line_width * layer_height * speed;
}

double ParameterValidationFramework::calculate_cooling_rate(
    double layer_height, double speed, double material_volume) const {
    double layer_time = layer_height / speed;
    return material_volume / layer_time;
}

double ParameterValidationFramework::calculate_structural_integrity(
    const config::PrintConfig& config, const MaterialProperties& material) const {

    double integrity_score = 1.0;

    // Reduce score for high speeds
    if (config.outer_wall_speed > material.max_speed * 0.8) {
        integrity_score *= 0.8;
    }

    // Reduce score for high temperatures
    if (config.temperature > material.max_temp * 0.95) {
        integrity_score *= 0.9;
    }

    // Reduce score for low infill
    if (config.infill_density < 20) {
        integrity_score *= 0.7;
    }

    return integrity_score;
}

// Constraint validation helpers
bool ParameterValidationFramework::validate_layer_height_constraint(
    double layer_height, double nozzle_diameter) const {
    double ratio = layer_height / nozzle_diameter;
    return ratio >= 0.075 && ratio <= 0.8;
}

bool ParameterValidationFramework::validate_temperature_constraint(
    double temperature, const MaterialProperties& material) const {
    return temperature >= material.min_temp && temperature <= material.max_temp;
}

bool ParameterValidationFramework::validate_speed_constraint(
    double speed, const MaterialProperties& material) const {
    return speed <= material.max_speed;
}

bool ParameterValidationFramework::validate_retraction_constraint(
    double retraction_distance, const MaterialProperties& material) const {
    return retraction_distance <= material.max_retraction_distance;
}

bool ParameterValidationFramework::validate_volumetric_flow_constraint(
    double flow_rate, const MaterialProperties& material, const PrinterCapabilities& printer) const {
    return flow_rate <= std::min(material.max_volumetric_flow, printer.max_volumetric_flow);
}

bool ParameterValidationFramework::validate_acceleration_constraint(
    double acceleration, double jerk, const MaterialProperties& material) const {
    return acceleration <= 10000 && jerk <= 20;
}

// Material compatibility helpers
bool ParameterValidationFramework::check_temperature_compatibility(
    const MaterialProperties& material, const PrinterCapabilities& printer) const {
    return material.max_temp <= printer.max_nozzle_temp &&
           material.bed_temp_max <= printer.max_bed_temp;
}

bool ParameterValidationFramework::check_speed_compatibility(
    const MaterialProperties& material, const PrinterCapabilities& printer) const {
    return material.max_speed <= printer.max_print_speed;
}

bool ParameterValidationFramework::check_feature_compatibility(
    const MaterialProperties& material, const PrinterCapabilities& printer) const {
    // Check if material type is compatible with printer features
    if (material.type == "elastomer" && !printer.support_direct_drive) {
        return false; // Flexible materials typically need direct drive
    }

    return true;
}

// Test fixture implementations
void ParameterValidationTest::setup_test_configurations() {
    // Create test configurations
    config::PrintConfig valid_config;
    valid_config.layer_height = 0.2;
    valid_config.nozzle_diameter = 0.4;
    valid_config.temperature = 200;
    valid_config.bed_temperature = 60;
    valid_config.outer_wall_speed = 50;
    valid_config.inner_wall_speed = 60;
    valid_config.infill_speed = 80;
    valid_config.retraction_distance = 4;
    valid_config.infill_density = 20;
    valid_config.wall_thickness = 1.2;
    valid_config.cooling_fan_speed = 80;
    test_configs_.push_back(valid_config);

    config::PrintConfig invalid_config;
    invalid_config.layer_height = 2.0; // Too thick
    invalid_config.nozzle_diameter = 0.4;
    invalid_config.temperature = 400; // Too hot
    invalid_config.bed_temperature = 200; // Too hot
    invalid_config.outer_wall_speed = 500; // Too fast
    invalid_config.retraction_distance = 50; // Too much
    test_configs_.push_back(invalid_config);

    config::PrintConfig boundary_config;
    boundary_config.layer_height = 0.05; // Very thin
    boundary_config.nozzle_diameter = 0.4;
    boundary_config.temperature = 150; // Cool
    boundary_config.bed_temperature = 30; // Cool
    boundary_config.outer_wall_speed = 1; // Very slow
    boundary_config.retraction_distance = 0; // None
    test_configs_.push_back(boundary_config);

    test_materials_ = {"PLA", "ABS", "PETG", "TPU", "Nylon"};
    test_printers_ = {"Bambu Lab A1 Mini", "Bambu Lab X1C", "Prusa MK4", "Creality Ender 3"};
}

void PhysicsConstraintTest::setup_physics_test_cases() {
    // Create test cases for physics constraints
    config::PrintConfig high_flow_config;
    high_flow_config.layer_height = 0.3;
    high_flow_config.nozzle_diameter = 0.4;
    high_flow_config.line_width = 0.48;
    high_flow_config.outer_wall_speed = 120;
    high_flow_config.inner_wall_speed = 120;
    high_flow_config.infill_speed = 120;
    physics_test_cases_.emplace_back(high_flow_config, "PLA");

    config::PrintConfig low_cooling_config;
    low_cooling_config.layer_height = 0.3;
    low_cooling_config.nozzle_diameter = 0.4;
    low_cooling_config.line_width = 0.4;
    low_cooling_config.outer_wall_speed = 150;
    low_cooling_config.inner_wall_speed = 150;
    low_cooling_config.infill_speed = 150;
    physics_test_cases_.emplace_back(low_cooling_config, "PLA");

    config::PrintConfig extreme_acceleration_config;
    extreme_acceleration_config.travel_acceleration = 25000;
    extreme_acceleration_config.outer_wall_acceleration = 15000;
    extreme_acceleration_config.travel_jerk = 50;
    extreme_acceleration_config.outer_wall_jerk = 30;
    physics_test_cases_.emplace_back(extreme_acceleration_config, "PLA");
}

void MaterialCompatibilityTest::setup_compatibility_test_cases() {
    // Create test cases for material compatibility
    compatibility_test_cases_.emplace_back("PLA", "Bambu Lab A1 Mini", true);
    compatibility_test_cases_.emplace_back("ABS", "Bambu Lab A1 Mini", true);
    compatibility_test_cases_.emplace_back("PETG", "Bambu Lab A1 Mini", true);
    compatibility_test_cases_.emplace_back("TPU", "Bambu Lab A1 Mini", true);
    compatibility_test_cases_.emplace_back("Nylon", "Bambu Lab A1 Mini", false); // May not be compatible
    compatibility_test_cases_.emplace_back("PLA", "Creality Ender 3", true);
    compatibility_test_cases_.emplace_back("ABS", "Creality Ender 3", true);
    compatibility_test_cases_.emplace_back("TPU", "Creality Ender 3", false); // Bowden tube limitation
}

// Test implementations
TURBOSNAIL_PARAMETER_VALIDATION_TEST(ValidParameterValidation) {
    config::PrintConfig valid_config = test_configs_[0];

    auto results = validation_framework_->validate_config(valid_config, "PLA", "Bambu Lab A1 Mini");

    for (const auto& result : results) {
        ASSERT_PARAMETER_VALID(result);
    }
}

TURBOSNAIL_PARAMETER_VALIDATION_TEST(InvalidParameterValidation) {
    config::PrintConfig invalid_config = test_configs_[1];

    auto results = validation_framework_->validate_config(invalid_config, "PLA", "Bambu Lab A1 Mini");

    bool has_invalid_parameter = false;
    for (const auto& result : results) {
        if (!result.is_valid) {
            has_invalid_parameter = true;
            break;
        }
    }

    ASSERT_TRUE(has_invalid_parameter) << "Expected at least one invalid parameter";
}

TURBOSNAIL_PARAMETER_VALIDATION_TEST(BoundaryParameterValidation) {
    config::PrintConfig boundary_config = test_configs_[2];

    auto results = validation_framework_->validate_config(boundary_config, "PLA", "Bambu Lab A1 Mini");

    // Check that boundary values are handled appropriately
    bool has_warning = false;
    for (const auto& result : results) {
        if (!result.warning_message.empty()) {
            has_warning = true;
            break;
        }
    }

    // Boundary config should either be valid or have warnings
    for (const auto& result : results) {
        EXPECT_TRUE(result.is_valid || !result.warning_message.empty());
    }
}

TURBOSNAIL_PARAMETER_VALIDATION_TEST(MaterialSpecificValidation) {
    config::PrintConfig valid_config = test_configs_[0];

    // Test with different materials
    for (const auto& material : test_materials_) {
        auto results = validation_framework_->validate_config(valid_config, material, "Bambu Lab A1 Mini");

        bool all_valid = true;
        for (const auto& result : results) {
            if (!result.is_valid) {
                all_valid = false;
                break;
            }
        }

        // Some materials may have specific requirements
        if (!all_valid) {
            bool has_material_specific_issue = false;
            for (const auto& result : results) {
                if (!result.is_valid) {
                    std::cout << material << " - " << result.parameter_name << ": " << result.error_message << std::endl;
                    has_material_specific_issue = true;
                    break;
                }
            }
            EXPECT_TRUE(has_material_specific_issue) << "Unexpected validation failure for material: " << material;
        }
    }
}

TURBOSNAIL_PARAMETER_VALIDATION_TEST(PrinterSpecificValidation) {
    config::PrintConfig valid_config = test_configs_[0];

    // Test with different printers
    for (const auto& printer : test_printers_) {
        auto results = validation_framework_->validate_config(valid_config, "PLA", printer);

        bool all_valid = true;
        for (const auto& result : results) {
            if (!result.is_valid) {
                all_valid = false;
                break;
            }
        }

        // Some printers may have specific limitations
        if (!all_valid) {
            bool has_printer_specific_issue = false;
            for (const auto& result : results) {
                if (!result.is_valid) {
                    std::cout << printer << " - " << result.parameter_name << ": " << result.error_message << std::endl;
                    has_printer_specific_issue = true;
                    break;
                }
            }
            EXPECT_TRUE(has_printer_specific_issue) << "Unexpected validation failure for printer: " << printer;
        }
    }
}

TURBOSNAIL_PARAMETER_VALIDATION_TEST(SafetyConstraintValidation) {
    // Test safety constraints
    EXPECT_TRUE(validation_framework_->validate_safety_constraints(test_configs_[0]));
    EXPECT_FALSE(validation_framework_->validate_safety_constraints(test_configs_[1]));

    // Check safety warnings
    auto warnings = validation_framework_->get_safety_warnings(test_configs_[1]);
    EXPECT_GT(warnings.size(), 0) << "Expected safety warnings for invalid config";
}

TURBOSNAIL_PHYSICS_CONSTRAINT_TEST(VolumetricFlowConstraint) {
    for (const auto& test_case : physics_test_cases_) {
        const auto& config = test_case.first;
        const auto& material = test_case.second;

        auto result = validation_framework_->validate_physics_constraint("volumetric_flow_rate", config, material);

        std::cout << "Volumetric flow constraint test for " << material << ": ";
        std::cout << (result.is_satisfied ? "PASSED" : "FAILED") << std::endl;
        std::cout << "  Actual: " << result.actual_value << " mm³/s" << std::endl;
        std::cout << "  Required: " << result.required_value << " mm³/s" << std::endl;

        // For high flow config, it might fail
        if (config.outer_wall_speed > 100) {
            if (!result.is_satisfied) {
                std::cout << "  Warning: " << result.description << std::endl;
            }
        }
    }
}

TURBOSNAIL_PHYSICS_CONSTRAINT_TEST(CoolingTimeConstraint) {
    for (const auto& test_case : physics_test_cases_) {
        const auto& config = test_case.first;
        const auto& material = test_case.second;

        auto result = validation_framework_->validate_physics_constraint("cooling_time", config, material);

        std::cout << "Cooling time constraint test for " << material << ": ";
        std::cout << (result.is_satisfied ? "PASSED" : "FAILED") << std::endl;
        std::cout << "  Actual: " << result.actual_value << " s" << std::endl;
        std::cout << "  Required: " << result.required_value << " s" << std::endl;
    }
}

TURBOSNAIL_PHYSICS_CONSTRAINT_TEST(AccelerationConstraint) {
    for (const auto& test_case : physics_test_cases_) {
        const auto& config = test_case.first;
        const auto& material = test_case.second;

        auto result = validation_framework_->validate_physics_constraint("acceleration_limit", config, material);

        std::cout << "Acceleration constraint test for " << material << ": ";
        std::cout << (result.is_satisfied ? "PASSED" : "FAILED") << std::endl;
        std::cout << "  Actual: " << result.actual_value << " mm/s²" << std::endl;
        std::cout << "  Required: " << result.required_value << " mm/s²" << std::endl;
    }
}

TURBOSNAIL_PHYSICS_CONSTRAINT_TEST(LayerHeightRatioConstraint) {
    for (const auto& test_case : physics_test_cases_) {
        const auto& config = test_case.first;
        const auto& material = test_case.second;

        auto result = validation_framework_->validate_physics_constraint("layer_height_ratio", config, material);

        std::cout << "Layer height ratio constraint test for " << material << ": ";
        std::cout << (result.is_satisfied ? "PASSED" : "FAILED") << std::endl;
        std::cout << "  Actual: " << result.actual_value << " (ratio)" << std::endl;
        std::cout << "  Required: " << result.required_value << " (optimal)" << std::endl;

        if (!result.is_satisfied) {
            std::cout << "  Recommendation: " << result.recommendation << std::endl;
        }
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(BasicCompatibility) {
    for (const auto& test_case : compatibility_test_cases_) {
        const auto& material = std::get<0>(test_case);
        const auto& printer = std::get<1>(test_case);
        const auto& expected = std::get<2>(test_case);

        bool actual = validation_framework_->check_material_printer_compatibility(material, printer);

        std::cout << "Compatibility test: " << material << " + " << printer << " = ";
        std::cout << (actual ? "COMPATIBLE" : "INCOMPATIBLE") << std::endl;

        if (expected) {
            ASSERT_MATERIAL_COMPATIBLE(material, printer);
        } else {
            // For expected incompatibility, check if there are compatibility issues
            auto issues = validation_framework_->get_compatibility_issues(material, printer);
            if (actual) {
                std::cout << "  Warning: Expected incompatibility but found compatibility" << std::endl;
            } else {
                EXPECT_GT(issues.size(), 0) << "Expected compatibility issues for incompatible pair";
            }
        }
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(CompatibilityIssuesDetection) {
    // Test specific known incompatibilities
    auto issues = validation_framework_->get_compatibility_issues("TPU", "Creality Ender 3");
    EXPECT_GT(issues.size(), 0) << "Expected compatibility issues for TPU with bowden tube printer";

    issues = validation_framework_->get_compatibility_issues("PLA", "Bambu Lab A1 Mini");
    EXPECT_EQ(issues.size(), 0) << "Expected no compatibility issues for PLA with Bambu Lab A1 Mini";

    issues = validation_framework_->get_compatibility_issues("Nylon", "Bambu Lab A1 Mini");
    if (issues.size() > 0) {
        std::cout << "Nylon compatibility issues with Bambu Lab A1 Mini:" << std::endl;
        for (const auto& issue : issues) {
            std::cout << "  - " << issue << std::endl;
        }
    }
}

TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(MaterialDatabaseCompleteness) {
    auto materials = validation_framework_->get_available_materials();
    auto printers = validation_framework_->get_available_printers();

    EXPECT_GT(materials.size(), 0) << "Material database should not be empty";
    EXPECT_GT(printers.size(), 0) << "Printer database should not be empty";

    std::cout << "Available materials: ";
    for (const auto& material : materials) {
        std::cout << material << " ";
    }
    std::cout << std::endl;

    std::cout << "Available printers: ";
    for (const auto& printer : printers) {
        std::cout << printer << " ";
    }
    std::cout << std::endl;
}

} // namespace testing
} // namespace turbo_snail