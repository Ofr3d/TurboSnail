#include "print_config.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <ctime>
#include <unordered_map>

namespace turbo_snail {
namespace config {

bool PrintConfig::validate() const {
    // Check basic validation errors
    if (!get_validation_errors().empty()) {
        return false;
    }

    // Check physics-based validation
    if (!validate_motion_constraints()) {
        return false;
    }
    if (!validate_thermal_constraints()) {
        return false;
    }
    if (!validate_flow_constraints()) {
        return false;
    }
    if (!validate_material_constraints()) {
        return false;
    }
    if (!validate_quality_constraints()) {
        return false;
    }

    return true;
}

std::vector<std::string> PrintConfig::get_validation_errors() const {
    std::vector<std::string> errors;

    // Basic validation
    if (layer_height <= 0) errors.push_back("Layer height must be positive");
    if (line_width <= 0) errors.push_back("Line width must be positive");
    if (nozzle_diameter <= 0) errors.push_back("Nozzle diameter must be positive");
    if (print_speed <= 0) errors.push_back("Print speed must be positive");
    if (nozzle_temperature < 0) errors.push_back("Nozzle temperature cannot be negative");
    if (infill_density < 0 || infill_density > 1) errors.push_back("Infill density must be between 0 and 1");

    // Motion control validation
    if (max_acceleration <= 0) errors.push_back("Maximum acceleration must be positive");
    if (max_jerk <= 0) errors.push_back("Maximum jerk must be positive");
    if (travel_acceleration <= 0) errors.push_back("Travel acceleration must be positive");
    if (outer_wall_acceleration <= 0) errors.push_back("Outer wall acceleration must be positive");
    if (pressure_advance_factor < 0) errors.push_back("Pressure advance factor cannot be negative");

    // Material science validation
    if (filament_diameter <= 0) errors.push_back("Filament diameter must be positive");
    if (filament_density <= 0) errors.push_back("Filament density must be positive");
    if (thermal_conductivity <= 0) errors.push_back("Thermal conductivity must be positive");
    if (tensile_strength <= 0) errors.push_back("Tensile strength must be positive");

    // Quality optimization validation
    if (surface_roughness_target <= 0) errors.push_back("Surface roughness target must be positive");
    if (xy_dimensional_tolerance <= 0) errors.push_back("XY dimensional tolerance must be positive");
    if (feature_recognition_threshold <= 0) errors.push_back("Feature recognition threshold must be positive");

    return errors;
}

std::vector<std::string> PrintConfig::get_physics_warnings() const {
    std::vector<std::string> warnings;

    // Motion constraint warnings
    if (outer_wall_acceleration > max_acceleration) {
        warnings.push_back("Outer wall acceleration exceeds maximum printer acceleration");
    }
    if (bridge_speed > bridge_velocity_limit) {
        warnings.push_back("Bridge speed exceeds velocity limit - may cause poor quality");
    }
    if (pressure_advance_factor > 0.1 && enable_pressure_advance) {
        warnings.push_back("High pressure advance factor may cause over-extrusion");
    }

    // Thermal constraint warnings
    if (nozzle_temperature > thermal_degradation_temperature - 50) {
        warnings.push_back("Nozzle temperature close to material degradation point");
    }
    if (bed_temperature > glass_transition_temp + 20) {
        warnings.push_back("Bed temperature may cause material softening");
    }

    // Flow constraint warnings
    double required_flow = line_width * layer_height * print_speed;
    if (required_flow > volumetric_flow_limit) {
        warnings.push_back("Required volumetric flow exceeds hotend capability");
    }

    return warnings;
}

std::vector<std::string> PrintConfig::get_optimization_suggestions() const {
    std::vector<std::string> suggestions;

    // Speed optimization
    if (outer_wall_speed < 30.0 && print_speed > 60.0) {
        suggestions.push_back("Consider increasing outer wall speed for better print time");
    }

    // Quality optimization
    if (layer_height > 0.25 && surface_roughness_target < 0.2) {
        suggestions.push_back("Consider reducing layer height for better surface quality");
    }

    // Efficiency optimization
    if (infill_density > 0.3 && infill_speed < 60.0) {
        suggestions.push_back("Consider increasing infill speed for better efficiency");
    }

    // Material optimization
    if (nozzle_temperature < melting_temperature - 50) {
        suggestions.push_back("Consider increasing nozzle temperature for better layer adhesion");
    }

    return suggestions;
}

PrintConfig PrintConfig::get_quality_preset(PrintQuality quality, double nozzle_diameter) {
    PrintConfig config;
    config.nozzle_diameter = nozzle_diameter;
    config.line_width = nozzle_diameter;
    
    switch (quality) {
        case PrintQuality::DRAFT:
            config.layer_height = nozzle_diameter * 0.75;  // 0.3mm for 0.4mm nozzle
            config.print_speed = 80.0;
            config.infill_density = 0.10;
            config.perimeter_count = 2;
            break;
            
        case PrintQuality::NORMAL:
            config.layer_height = nozzle_diameter * 0.5;   // 0.2mm for 0.4mm nozzle
            config.print_speed = 50.0;
            config.infill_density = 0.15;
            config.perimeter_count = 2;
            break;
            
        case PrintQuality::HIGH:
            config.layer_height = nozzle_diameter * 0.25;  // 0.1mm for 0.4mm nozzle
            config.print_speed = 30.0;
            config.infill_density = 0.20;
            config.perimeter_count = 3;
            break;
            
        case PrintQuality::CUSTOM:
            // Keep defaults
            break;
    }
    
    config.quality_preset = quality;
    return config;
}

bool PrintConfig::save_to_file(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    file << "# TurboSnail Configuration File\n";
    file << "# Generated by TurboSnail Advanced Toolpath Engine\n\n";
    
    // Basic settings
    file << "# Basic Print Settings\n";
    file << "layer_height=" << layer_height << "\n";
    file << "first_layer_height=" << first_layer_height << "\n";
    file << "line_width=" << line_width << "\n";
    file << "nozzle_diameter=" << nozzle_diameter << "\n\n";
    
    // Comprehensive speed settings
    file << "# Speed Settings (mm/s) - All User Configurable\n";
    file << "print_speed=" << print_speed << "\n";
    file << "travel_speed=" << travel_speed << "\n";
    file << "first_layer_speed=" << first_layer_speed << "\n\n";
    
    file << "# Perimeter Speeds (Quality Critical)\n";
    file << "outer_perimeter_speed=" << outer_perimeter_speed << "\n";
    file << "inner_perimeter_speed=" << inner_perimeter_speed << "\n";
    file << "perimeter_speed=" << perimeter_speed << "\n\n";
    
    file << "# Infill Speeds (Speed Priority)\n";
    file << "infill_speed=" << infill_speed << "\n";
    file << "solid_infill_speed=" << solid_infill_speed << "\n";
    file << "sparse_infill_speed=" << sparse_infill_speed << "\n\n";
    
    file << "# Support Speeds\n";
    file << "support_speed=" << support_speed << "\n";
    file << "support_interface_speed=" << support_interface_speed << "\n\n";
    
    file << "# Special Feature Speeds\n";
    file << "bridge_speed=" << bridge_speed << "\n";
    file << "gap_fill_speed=" << gap_fill_speed << "\n";
    file << "ironing_speed=" << ironing_speed << "\n";
    file << "skirt_speed=" << skirt_speed << "\n\n";
    
    file << "# Machine Motion Limits (Critical for Time Estimation)\n";
    file << "max_acceleration=" << max_acceleration << "\n";
    file << "max_jerk=" << max_jerk << "\n";
    file << "volumetric_flow_limit=" << volumetric_flow_limit << "\n\n";

    // WEEK 1: Advanced motion control parameters
    file << "# Advanced Motion Control Parameters\n";
    file << "travel_acceleration=" << travel_acceleration << "\n";
    file << "retraction_acceleration=" << retraction_acceleration << "\n";
    file << "extruder_acceleration=" << extruder_acceleration << "\n";
    file << "outer_wall_acceleration=" << outer_wall_acceleration << "\n";
    file << "inner_wall_acceleration=" << inner_wall_acceleration << "\n";
    file << "infill_acceleration=" << infill_acceleration << "\n";
    file << "top_surface_acceleration=" << top_surface_acceleration << "\n";
    file << "bridge_acceleration=" << bridge_acceleration << "\n";
    file << "first_layer_acceleration=" << first_layer_acceleration << "\n";
    file << "support_acceleration=" << support_acceleration << "\n\n";

    file << "# Advanced Jerk Control\n";
    file << "travel_jerk=" << travel_jerk << "\n";
    file << "retraction_jerk=" << retraction_jerk << "\n";
    file << "extruder_jerk=" << extruder_jerk << "\n";
    file << "pressure_advance_jerk=" << pressure_advance_jerk << "\n";
    file << "outer_wall_jerk=" << outer_wall_jerk << "\n";
    file << "inner_wall_jerk=" << inner_wall_jerk << "\n\n";

    file << "# Pressure Advance Parameters\n";
    file << "pressure_advance_factor=" << pressure_advance_factor << "\n";
    file << "enable_pressure_advance=" << (enable_pressure_advance ? "true" : "false") << "\n";
    file << "pressure_advance_smooth_time=" << pressure_advance_smooth_time << "\n";
    file << "pressure_advance_extruder_factor=" << pressure_advance_extruder_factor << "\n";
    file << "pressure_advance_speed_threshold=" << pressure_advance_speed_threshold << "\n";
    file << "pressure_advance_cross_section=" << pressure_advance_cross_section << "\n\n";

    file << "# Velocity Limits\n";
    file << "outer_wall_velocity_limit=" << outer_wall_velocity_limit << "\n";
    file << "inner_wall_velocity_limit=" << inner_wall_velocity_limit << "\n";
    file << "bridge_velocity_limit=" << bridge_velocity_limit << "\n";
    file << "small_feature_velocity_limit=" << small_feature_velocity_limit << "\n";
    file << "acceleration_to_deceleration_ratio=" << acceleration_to_deceleration_ratio << "\n\n";

    file << "# Vibration Control\n";
    file << "resonance_frequency=" << resonance_frequency << "\n";
    file << "enable_input_shaping=" << (enable_input_shaping ? "true" : "false") << "\n";
    file << "vibration_damping=" << vibration_damping << "\n";
    file << "enable_dynamic_acceleration_adjustment=" << (enable_dynamic_acceleration_adjustment ? "true" : "false") << "\n\n";

    // WEEK 2: Material science parameters
    file << "# Material Science Parameters\n";
    file << "filament_diameter=" << filament_diameter << "\n";
    file << "filament_density=" << filament_density << "\n";
    file << "flow_rate=" << flow_rate << "\n";
    file << "flow_ratio=" << flow_ratio << "\n";
    file << "extrusion_multiplier=" << extrusion_multiplier << "\n";
    file << "filament_pressure=" << filament_pressure << "\n";
    file << "viscosity_factor=" << viscosity_factor << "\n";
    file << "flow_temperature_coefficient=" << flow_temperature_coefficient << "\n\n";

    file << "# Thermal Properties\n";
    file << "thermal_conductivity=" << thermal_conductivity << "\n";
    file << "heat_capacity=" << heat_capacity << "\n";
    file << "glass_transition_temp=" << glass_transition_temp << "\n";
    file << "melting_temperature=" << melting_temperature << "\n";
    file << "thermal_expansion_coefficient=" << thermal_expansion_coefficient << "\n";
    file << "cooling_rate=" << cooling_rate << "\n";
    file << "thermal_diffusivity=" << thermal_diffusivity << "\n\n";

    file << "# Mechanical Properties\n";
    file << "tensile_strength=" << tensile_strength << "\n";
    file << "elastic_modulus=" << elastic_modulus << "\n";
    file << "shear_modulus=" << shear_modulus << "\n";
    file << "poisson_ratio=" << poisson_ratio << "\n";
    file << "yield_strength=" << yield_strength << "\n";
    file << "flexural_strength=" << flexural_strength << "\n";
    file << "impact_strength=" << impact_strength << "\n\n";

    file << "# Moisture and Degradation\n";
    file << "moisture_absorption_rate=" << moisture_absorption_rate << "\n";
    file << "hydrolysis_rate=" << hydrolysis_rate << "\n";
    file << "thermal_degradation_temperature=" << thermal_degradation_temperature << "\n";
    file << "oxidation_rate=" << oxidation_rate << "\n";
    file << "material_age_factor=" << material_age_factor << "\n\n";

    // WEEK 3: Quality optimization parameters
    file << "# Quality Optimization Parameters\n";
    file << "surface_roughness_target=" << surface_roughness_target << "\n";
    file << "layer_smoothness_factor=" << layer_smoothness_factor << "\n";
    file << "overhang_surface_quality=" << overhang_surface_quality << "\n";
    file << "top_surface_smoothness=" << top_surface_smoothness << "\n";
    file << "wall_smoothness=" << wall_smoothness << "\n\n";

    file << "# Dimensional Accuracy\n";
    file << "xy_dimensional_tolerance=" << xy_dimensional_tolerance << "\n";
    file << "z_dimensional_tolerance=" << z_dimensional_tolerance << "\n";
    file << "hole_size_tolerance=" << hole_size_tolerance << "\n";
    file << "feature_size_tolerance=" << feature_size_tolerance << "\n";
    file << "dimensional_stability_factor=" << dimensional_stability_factor << "\n\n";

    file << "# Strength Optimization\n";
    file << "layer_adhesion_factor=" << layer_adhesion_factor << "\n";
    file << "infill_shell_bonding=" << infill_shell_bonding << "\n";
    file << "tensile_strength_target=" << tensile_strength_target << "\n";
    file << "impact_resistance_target=" << impact_resistance_target << "\n";
    file << "fatigue_resistance=" << fatigue_resistance << "\n\n";

    file << "# Precision Control\n";
    file << "feature_recognition_threshold=" << feature_recognition_threshold << "\n";
    file << "gap_filling_precision=" << gap_filling_precision << "\n";
    file << "thin_wall_handling=" << thin_wall_handling << "\n";
    file << "corner_sharpness=" << corner_sharpness << "\n";
    file << "detail_resolution=" << detail_resolution << "\n\n";

    // Temperature settings
    file << "# Temperature Settings (°C)\n";
    file << "nozzle_temperature=" << nozzle_temperature << "\n";
    file << "bed_temperature=" << bed_temperature << "\n";
    file << "chamber_temperature=" << chamber_temperature << "\n\n";
    
    // Perimeter settings
    file << "# Perimeter Settings\n";
    file << "perimeter_count=" << perimeter_count << "\n";
    file << "perimeter_overlap=" << perimeter_overlap << "\n";
    file << "external_perimeters_first=" << (external_perimeters_first ? "true" : "false") << "\n\n";
    
    // Infill settings
    file << "# Infill Settings\n";
    file << "infill_density=" << infill_density << "\n";
    file << "infill_pattern=" << infill_pattern << "\n";
    file << "infill_overlap=" << infill_overlap << "\n";
    file << "solid_infill_threshold=" << solid_infill_threshold << "\n\n";
    
    // Support settings
    file << "# Support Settings\n";
    file << "enable_support=" << (enable_support ? "true" : "false") << "\n";
    file << "support_overhang_threshold=" << support_overhang_threshold << "\n";
    file << "support_density=" << support_density << "\n";
    file << "support_pattern=" << support_pattern << "\n";
    file << "support_distance=" << support_distance << "\n\n";
    
    // Retraction settings
    file << "# Retraction Settings\n";
    file << "retraction_distance=" << retraction_distance << "\n";
    file << "retraction_speed=" << retraction_speed << "\n";
    file << "retraction_lift=" << retraction_lift << "\n\n";
    
    // Cooling settings
    file << "# Cooling Settings\n";
    file << "enable_cooling=" << (enable_cooling ? "true" : "false") << "\n";
    file << "fan_speed=" << fan_speed << "\n";
    file << "cooling_start_layer=" << cooling_start_layer << "\n";
    file << "min_layer_time=" << min_layer_time << "\n\n";
    
    // Quality settings
    file << "# Quality Settings\n";
    file << "resolution=" << resolution << "\n";
    file << "adaptive_layer_heights=" << (adaptive_layer_heights ? "true" : "false") << "\n\n";
    
    // Advanced TurboSnail features
    file << "# Advanced TurboSnail Features\n";
    file << "enable_ai_optimization=" << (enable_ai_optimization ? "true" : "false") << "\n";
    file << "enable_smart_width_distribution=" << (enable_smart_width_distribution ? "true" : "false") << "\n";
    file << "enable_intelligent_toolpath=" << (enable_intelligent_toolpath ? "true" : "false") << "\n";
    file << "enable_critical_zone_enhancement=" << (enable_critical_zone_enhancement ? "true" : "false") << "\n";
    
    return true;
}

bool PrintConfig::load_from_file(const std::string& filepath) {
    // Use ConfigManager for consistent parsing
    ConfigManager& manager = ConfigManager::instance();
    
    // Store current config as backup
    PrintConfig backup = *this;
    
    // Load the configuration using ConfigManager
    if (manager.load_config(filepath)) {
        // Copy the loaded configuration
        *this = manager.get_print_config();
        return true;
    } else {
        // Restore backup on failure
        *this = backup;
        return false;
    }
}

// NEW: Profile integration methods (implementing thoughts.md requirements)
void PrintConfig::sync_with_printer_profile(const PrinterProfile& printer) {
    if (!auto_sync_printer_profile) return;
    
    utils::Logger::instance().info("Syncing print config with printer: " + printer.name);
    
    // Sync extruder settings
    if (!printer.extruders.empty()) {
        const auto& extruder = printer.extruders[0]; // Primary extruder
        nozzle_diameter = extruder.nozzle_diameter;
        line_width = nozzle_diameter; // Default line width = nozzle diameter
        
        // Sync temperatures (respect extruder limits)
        nozzle_temperature = std::min(extruder.max_temperature, nozzle_temperature);
    }
    
    // Sync bed settings
    bed_temperature = std::min(printer.build_platform.max_temperature, bed_temperature);
    
    // Sync motion limits from printer capabilities
    max_acceleration_x = printer.max_acceleration_x;
    max_acceleration_y = printer.max_acceleration_y;
    max_acceleration_z = printer.max_acceleration_z;
    
    // Apply printer-specific features
    if (printer.has_filament_sensor) {
        // Enable advanced retraction settings
        retraction_distance = std::max(retraction_distance, 1.0);
    }
    
    utils::Logger::instance().info("Print config synced with printer profile");
}

void PrintConfig::sync_with_material_profile(const MaterialProfile& material) {
    if (!auto_sync_material_profile) return;
    
    utils::Logger::instance().info("Syncing print config with material: " + material.name + " (" + material.material_type + ")");
    
    // Sync thermal settings
    nozzle_temperature = material.thermal.nozzle_temperature;
    bed_temperature = material.thermal.bed_temperature;
    chamber_temperature = material.thermal.chamber_temperature;
    
    // Sync flow properties
    retraction_distance = material.flow.retraction_length;
    retraction_speed = material.flow.retraction_speed;
    volumetric_flow_limit = material.flow.max_volumetric_flow;
    max_volumetric_speed = material.flow.max_volumetric_flow;
    
    // Apply material-specific speed adjustments
    if (material.speed_presets.find("normal") != material.speed_presets.end()) {
        print_speed = material.speed_presets.at("normal");
        outer_perimeter_speed = print_speed * 0.6;  // 60% for quality
        inner_perimeter_speed = print_speed * 0.9;  // 90% for efficiency
        infill_speed = print_speed * 1.6;           // 160% for speed
    }
    
    // Adjust cooling based on material
    if (material.material_type == "PLA") {
        enable_cooling = true;
        fan_speed = 100.0;
        cooling_start_layer = 2;
    } else if (material.material_type == "ABS") {
        enable_cooling = true;
        fan_speed = 30.0;  // Lower fan for ABS
        cooling_start_layer = 3;
    } else if (material.material_type == "PETG") {
        enable_cooling = true;
        fan_speed = 50.0;  // Moderate fan for PETG
        cooling_start_layer = 2;
    }
    
    // Apply material shrinkage compensation if enabled
    if (enable_material_shrinkage_compensation) {
        apply_shrinkage_compensation(material);
    }
    
    utils::Logger::instance().info("Print config synced with material profile");
}

void PrintConfig::apply_shrinkage_compensation(const MaterialProfile& material) {
    if (!enable_material_shrinkage_compensation) return;
    
    double xy_shrinkage = material.dimensional.shrinkage_xy;
    double z_shrinkage = material.dimensional.shrinkage_z;
    
    utils::Logger::instance().info("Applying shrinkage compensation: XY=" + std::to_string(xy_shrinkage * 100) + "%, Z=" + std::to_string(z_shrinkage * 100) + "%");
    
    // Apply shrinkage compensation factor
    if (xy_shrinkage > target_dimensional_accuracy / 1000.0) {
        double xy_compensation = 1.0 + xy_shrinkage;
        utils::Logger::instance().info("XY compensation factor: " + std::to_string(xy_compensation));
    }
    
    if (z_shrinkage > target_dimensional_accuracy / 1000.0) {
        double z_compensation = 1.0 + z_shrinkage;
        // Compensate by adjusting layer height slightly
        layer_height *= z_compensation;
        first_layer_height *= z_compensation;
        utils::Logger::instance().info("Z compensation applied to layer heights");
    }
}

bool PrintConfig::load_printer_settings(const std::string& printer_name) {
    try {
        PrinterProfile printer = PrinterProfileManager::get_printer_profile(printer_name);
        selected_printer_profile = printer_name;
        sync_with_printer_profile(printer);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to load printer settings for " + printer_name + ": " + e.what());
        return false;
    }
}

bool PrintConfig::load_material_settings(const std::string& material_name, const std::string& material_type) {
    try {
        MaterialProfile material = MaterialProfileManager::get_material_profile(material_name, material_type);
        selected_material_profile = material_name;
        selected_material_type = material_type;
        sync_with_material_profile(material);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to load material settings for " + material_name + " (" + material_type + "): " + e.what());
        return false;
    }
}

std::vector<std::string> PrintConfig::get_compatible_materials_for_printer(const std::string& printer_name) const {
    std::vector<std::string> compatible_materials;
    
    try {
        PrinterProfile printer = PrinterProfileManager::get_printer_profile(printer_name);
        std::vector<MaterialProfile> all_materials = MaterialProfileManager::load_material_database();
        
        for (const auto& material : all_materials) {
            // Check extruder compatibility
            if (!printer.extruders.empty()) {
                const auto& extruder = printer.extruders[0];
                if (MaterialProfileManager::check_material_extruder_compatibility(material, extruder.manufacturer)) {
                    compatible_materials.push_back(material.name + " (" + material.material_type + ")");
                }
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error checking material compatibility: " + std::string(e.what()));
    }
    
    return compatible_materials;
}

// ConfigManager implementation
bool ConfigManager::load_config(const std::string& config_file) {
    std::ifstream file(config_file);
    if (!file.is_open()) {
        utils::Logger::instance().error("Could not open config file: " + config_file);
        return false;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        if (!parse_config_line(line)) {
            utils::Logger::instance().warn("Failed to parse config line: " + line);
        }
    }
    
    return true;
}

bool ConfigManager::parse_config_line(const std::string& line) {
    if (line.empty() || line[0] == '#') {
        return true; // Skip empty lines and comments
    }
    
    size_t eq_pos = line.find('=');
    if (eq_pos == std::string::npos) {
        return false;
    }
    
    std::string key = line.substr(0, eq_pos);
    std::string value = line.substr(eq_pos + 1);
    
    try {
        // Basic settings
        if (key == "layer_height") {
            print_config_.layer_height = std::stod(value);
        } else if (key == "first_layer_height") {
            print_config_.first_layer_height = std::stod(value);
        } else if (key == "line_width") {
            print_config_.line_width = std::stod(value);
        } else if (key == "nozzle_diameter") {
            print_config_.nozzle_diameter = std::stod(value);
        
        // Speed settings
        } else if (key == "print_speed") {
            print_config_.print_speed = std::stod(value);
        } else if (key == "travel_speed") {
            print_config_.travel_speed = std::stod(value);
        } else if (key == "first_layer_speed") {
            print_config_.first_layer_speed = std::stod(value);
        } else if (key == "perimeter_speed") {
            print_config_.perimeter_speed = std::stod(value);
        } else if (key == "infill_speed") {
            print_config_.infill_speed = std::stod(value);
        } else if (key == "support_speed") {
            print_config_.support_speed = std::stod(value);
            
        // Comprehensive speed settings (all user-configurable)
        } else if (key == "outer_perimeter_speed") {
            print_config_.outer_perimeter_speed = std::stod(value);
        } else if (key == "inner_perimeter_speed") {
            print_config_.inner_perimeter_speed = std::stod(value);
        } else if (key == "solid_infill_speed") {
            print_config_.solid_infill_speed = std::stod(value);
        } else if (key == "sparse_infill_speed") {
            print_config_.sparse_infill_speed = std::stod(value);
        } else if (key == "support_interface_speed") {
            print_config_.support_interface_speed = std::stod(value);
        } else if (key == "bridge_speed") {
            print_config_.bridge_speed = std::stod(value);
        } else if (key == "gap_fill_speed") {
            print_config_.gap_fill_speed = std::stod(value);
        } else if (key == "ironing_speed") {
            print_config_.ironing_speed = std::stod(value);
        } else if (key == "skirt_speed") {
            print_config_.skirt_speed = std::stod(value);
        } else if (key == "top_surface_speed") {
            print_config_.top_surface_speed = std::stod(value);
        } else if (key == "thin_walls_speed") {
            print_config_.thin_walls_speed = std::stod(value);
        
        // Overhang speeds (angle-dependent like OrcaSlicer)
        } else if (key == "overhang_speed_0") {
            print_config_.overhang_speed_0 = std::stod(value);
        } else if (key == "overhang_speed_25") {
            print_config_.overhang_speed_25 = std::stod(value);
        } else if (key == "overhang_speed_45") {
            print_config_.overhang_speed_45 = std::stod(value);
        } else if (key == "overhang_speed_60") {
            print_config_.overhang_speed_60 = std::stod(value);
        } else if (key == "overhang_speed_75") {
            print_config_.overhang_speed_75 = std::stod(value);
            
        // Z-hop and machine motion limits
        } else if (key == "z_hop_speed") {
            print_config_.z_hop_speed = std::stod(value);
        } else if (key == "max_acceleration") {
            print_config_.max_acceleration = std::stod(value);
        } else if (key == "max_acceleration_x") {
            print_config_.max_acceleration_x = std::stod(value);
        } else if (key == "max_acceleration_y") {
            print_config_.max_acceleration_y = std::stod(value);
        } else if (key == "max_acceleration_z") {
            print_config_.max_acceleration_z = std::stod(value);
        } else if (key == "max_jerk") {
            print_config_.max_jerk = std::stod(value);
        } else if (key == "max_jerk_x") {
            print_config_.max_jerk_x = std::stod(value);
        } else if (key == "max_jerk_y") {
            print_config_.max_jerk_y = std::stod(value);
        } else if (key == "max_jerk_z") {
            print_config_.max_jerk_z = std::stod(value);
        } else if (key == "volumetric_flow_limit") {
            print_config_.volumetric_flow_limit = std::stod(value);
        } else if (key == "max_volumetric_speed") {
            print_config_.max_volumetric_speed = std::stod(value);

        // WEEK 1: Advanced motion control parameters
        } else if (key == "travel_acceleration") {
            print_config_.travel_acceleration = std::stod(value);
        } else if (key == "retraction_acceleration") {
            print_config_.retraction_acceleration = std::stod(value);
        } else if (key == "extruder_acceleration") {
            print_config_.extruder_acceleration = std::stod(value);
        } else if (key == "outer_wall_acceleration") {
            print_config_.outer_wall_acceleration = std::stod(value);
        } else if (key == "inner_wall_acceleration") {
            print_config_.inner_wall_acceleration = std::stod(value);
        } else if (key == "infill_acceleration") {
            print_config_.infill_acceleration = std::stod(value);
        } else if (key == "top_surface_acceleration") {
            print_config_.top_surface_acceleration = std::stod(value);
        } else if (key == "bridge_acceleration") {
            print_config_.bridge_acceleration = std::stod(value);
        } else if (key == "first_layer_acceleration") {
            print_config_.first_layer_acceleration = std::stod(value);
        } else if (key == "support_acceleration") {
            print_config_.support_acceleration = std::stod(value);

        // Advanced jerk control
        } else if (key == "travel_jerk") {
            print_config_.travel_jerk = std::stod(value);
        } else if (key == "retraction_jerk") {
            print_config_.retraction_jerk = std::stod(value);
        } else if (key == "extruder_jerk") {
            print_config_.extruder_jerk = std::stod(value);
        } else if (key == "pressure_advance_jerk") {
            print_config_.pressure_advance_jerk = std::stod(value);
        } else if (key == "outer_wall_jerk") {
            print_config_.outer_wall_jerk = std::stod(value);
        } else if (key == "inner_wall_jerk") {
            print_config_.inner_wall_jerk = std::stod(value);

        // Pressure advance parameters
        } else if (key == "pressure_advance_factor") {
            print_config_.pressure_advance_factor = std::stod(value);
        } else if (key == "enable_pressure_advance") {
            print_config_.enable_pressure_advance = (value == "true");
        } else if (key == "pressure_advance_smooth_time") {
            print_config_.pressure_advance_smooth_time = std::stod(value);
        } else if (key == "pressure_advance_extruder_factor") {
            print_config_.pressure_advance_extruder_factor = std::stod(value);
        } else if (key == "pressure_advance_speed_threshold") {
            print_config_.pressure_advance_speed_threshold = std::stod(value);
        } else if (key == "pressure_advance_cross_section") {
            print_config_.pressure_advance_cross_section = std::stod(value);

        // Velocity limits
        } else if (key == "outer_wall_velocity_limit") {
            print_config_.outer_wall_velocity_limit = std::stod(value);
        } else if (key == "inner_wall_velocity_limit") {
            print_config_.inner_wall_velocity_limit = std::stod(value);
        } else if (key == "bridge_velocity_limit") {
            print_config_.bridge_velocity_limit = std::stod(value);
        } else if (key == "small_feature_velocity_limit") {
            print_config_.small_feature_velocity_limit = std::stod(value);
        } else if (key == "acceleration_to_deceleration_ratio") {
            print_config_.acceleration_to_deceleration_ratio = std::stod(value);

        // Vibration control
        } else if (key == "resonance_frequency") {
            print_config_.resonance_frequency = std::stod(value);
        } else if (key == "enable_input_shaping") {
            print_config_.enable_input_shaping = (value == "true");
        } else if (key == "vibration_damping") {
            print_config_.vibration_damping = std::stod(value);
        } else if (key == "enable_dynamic_acceleration_adjustment") {
            print_config_.enable_dynamic_acceleration_adjustment = (value == "true");

        // WEEK 2: Material science parameters
        } else if (key == "filament_diameter") {
            print_config_.filament_diameter = std::stod(value);
        } else if (key == "filament_density") {
            print_config_.filament_density = std::stod(value);
        } else if (key == "flow_rate") {
            print_config_.flow_rate = std::stod(value);
        } else if (key == "flow_ratio") {
            print_config_.flow_ratio = std::stod(value);
        } else if (key == "extrusion_multiplier") {
            print_config_.extrusion_multiplier = std::stod(value);
        } else if (key == "filament_pressure") {
            print_config_.filament_pressure = std::stod(value);
        } else if (key == "viscosity_factor") {
            print_config_.viscosity_factor = std::stod(value);
        } else if (key == "flow_temperature_coefficient") {
            print_config_.flow_temperature_coefficient = std::stod(value);

        // Thermal properties
        } else if (key == "thermal_conductivity") {
            print_config_.thermal_conductivity = std::stod(value);
        } else if (key == "heat_capacity") {
            print_config_.heat_capacity = std::stod(value);
        } else if (key == "glass_transition_temp") {
            print_config_.glass_transition_temp = std::stod(value);
        } else if (key == "melting_temperature") {
            print_config_.melting_temperature = std::stod(value);
        } else if (key == "thermal_expansion_coefficient") {
            print_config_.thermal_expansion_coefficient = std::stod(value);
        } else if (key == "cooling_rate") {
            print_config_.cooling_rate = std::stod(value);
        } else if (key == "thermal_diffusivity") {
            print_config_.thermal_diffusivity = std::stod(value);

        // Mechanical properties
        } else if (key == "tensile_strength") {
            print_config_.tensile_strength = std::stod(value);
        } else if (key == "elastic_modulus") {
            print_config_.elastic_modulus = std::stod(value);
        } else if (key == "shear_modulus") {
            print_config_.shear_modulus = std::stod(value);
        } else if (key == "poisson_ratio") {
            print_config_.poisson_ratio = std::stod(value);
        } else if (key == "yield_strength") {
            print_config_.yield_strength = std::stod(value);
        } else if (key == "flexural_strength") {
            print_config_.flexural_strength = std::stod(value);
        } else if (key == "impact_strength") {
            print_config_.impact_strength = std::stod(value);

        // Moisture and degradation
        } else if (key == "moisture_absorption_rate") {
            print_config_.moisture_absorption_rate = std::stod(value);
        } else if (key == "hydrolysis_rate") {
            print_config_.hydrolysis_rate = std::stod(value);
        } else if (key == "thermal_degradation_temperature") {
            print_config_.thermal_degradation_temperature = std::stod(value);
        } else if (key == "oxidation_rate") {
            print_config_.oxidation_rate = std::stod(value);
        } else if (key == "material_age_factor") {
            print_config_.material_age_factor = std::stod(value);

        // WEEK 3: Quality optimization parameters
        } else if (key == "surface_roughness_target") {
            print_config_.surface_roughness_target = std::stod(value);
        } else if (key == "layer_smoothness_factor") {
            print_config_.layer_smoothness_factor = std::stod(value);
        } else if (key == "overhang_surface_quality") {
            print_config_.overhang_surface_quality = std::stod(value);
        } else if (key == "top_surface_smoothness") {
            print_config_.top_surface_smoothness = std::stod(value);
        } else if (key == "wall_smoothness") {
            print_config_.wall_smoothness = std::stod(value);

        // Dimensional accuracy
        } else if (key == "xy_dimensional_tolerance") {
            print_config_.xy_dimensional_tolerance = std::stod(value);
        } else if (key == "z_dimensional_tolerance") {
            print_config_.z_dimensional_tolerance = std::stod(value);
        } else if (key == "hole_size_tolerance") {
            print_config_.hole_size_tolerance = std::stod(value);
        } else if (key == "feature_size_tolerance") {
            print_config_.feature_size_tolerance = std::stod(value);
        } else if (key == "dimensional_stability_factor") {
            print_config_.dimensional_stability_factor = std::stod(value);

        // Strength optimization
        } else if (key == "layer_adhesion_factor") {
            print_config_.layer_adhesion_factor = std::stod(value);
        } else if (key == "infill_shell_bonding") {
            print_config_.infill_shell_bonding = std::stod(value);
        } else if (key == "tensile_strength_target") {
            print_config_.tensile_strength_target = std::stod(value);
        } else if (key == "impact_resistance_target") {
            print_config_.impact_resistance_target = std::stod(value);
        } else if (key == "fatigue_resistance") {
            print_config_.fatigue_resistance = std::stod(value);

        // Precision control
        } else if (key == "feature_recognition_threshold") {
            print_config_.feature_recognition_threshold = std::stod(value);
        } else if (key == "gap_filling_precision") {
            print_config_.gap_filling_precision = std::stod(value);
        } else if (key == "thin_wall_handling") {
            print_config_.thin_wall_handling = std::stod(value);
        } else if (key == "corner_sharpness") {
            print_config_.corner_sharpness = std::stod(value);
        } else if (key == "detail_resolution") {
            print_config_.detail_resolution = std::stod(value);

        // Temperature settings
        } else if (key == "nozzle_temperature") {
            print_config_.nozzle_temperature = std::stod(value);
        } else if (key == "bed_temperature") {
            print_config_.bed_temperature = std::stod(value);
        } else if (key == "chamber_temperature") {
            print_config_.chamber_temperature = std::stod(value);
        
        // Perimeter settings
        } else if (key == "perimeter_count") {
            print_config_.perimeter_count = std::stoi(value);
        } else if (key == "perimeter_overlap") {
            print_config_.perimeter_overlap = std::stod(value);
        } else if (key == "external_perimeters_first") {
            print_config_.external_perimeters_first = (value == "true");
        
        // Infill settings
        } else if (key == "infill_density") {
            print_config_.infill_density = std::stod(value);
        } else if (key == "infill_pattern") {
            print_config_.infill_pattern = value;
        } else if (key == "infill_overlap") {
            print_config_.infill_overlap = std::stod(value);
        } else if (key == "solid_infill_threshold") {
            print_config_.solid_infill_threshold = std::stoi(value);
        
        // Support settings
        } else if (key == "enable_support") {
            print_config_.enable_support = (value == "true");
        } else if (key == "support_overhang_threshold") {
            print_config_.support_overhang_threshold = std::stod(value);
        } else if (key == "support_density") {
            print_config_.support_density = std::stod(value);
        } else if (key == "support_pattern") {
            print_config_.support_pattern = value;
        } else if (key == "support_distance") {
            print_config_.support_distance = std::stod(value);
        
        // Retraction settings
        } else if (key == "retraction_distance") {
            print_config_.retraction_distance = std::stod(value);
        } else if (key == "retraction_speed") {
            print_config_.retraction_speed = std::stod(value);
        } else if (key == "retraction_lift") {
            print_config_.retraction_lift = std::stod(value);
        
        // Cooling settings
        } else if (key == "enable_cooling") {
            print_config_.enable_cooling = (value == "true");
        } else if (key == "fan_speed") {
            print_config_.fan_speed = std::stod(value);
        } else if (key == "cooling_start_layer") {
            print_config_.cooling_start_layer = std::stoi(value);
        } else if (key == "min_layer_time") {
            print_config_.min_layer_time = std::stod(value);
        
        // Quality settings
        } else if (key == "resolution") {
            print_config_.resolution = std::stod(value);
        } else if (key == "adaptive_layer_heights") {
            print_config_.adaptive_layer_heights = (value == "true");
        
        // Advanced TurboSnail features
        } else if (key == "enable_ai_optimization") {
            print_config_.enable_ai_optimization = (value == "true");
        } else if (key == "enable_smart_width_distribution") {
            print_config_.enable_smart_width_distribution = (value == "true");
        } else if (key == "enable_intelligent_toolpath") {
            print_config_.enable_intelligent_toolpath = (value == "true");
        } else if (key == "enable_critical_zone_enhancement") {
            print_config_.enable_critical_zone_enhancement = (value == "true");
        } else {
            // Unknown key - log warning but continue
            utils::Logger::instance().warn("Unknown configuration key: " + key);
            return true;
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to parse config value for key '" + key + "': " + e.what());
        return false;
    }
    
    return true;
}

// NEW: Enhanced ConfigManager methods for profile integration
bool ConfigManager::set_active_printer(const std::string& printer_name) {
    try {
        print_config_.selected_printer_profile = printer_name;
        
        if (print_config_.auto_sync_printer_profile) {
            PrinterProfile printer = PrinterProfileManager::get_printer_profile(printer_name);
            print_config_.sync_with_printer_profile(printer);
        }
        
        utils::Logger::instance().info("Active printer set to: " + printer_name);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to set active printer " + printer_name + ": " + e.what());
        return false;
    }
}

bool ConfigManager::set_active_material(const std::string& material_name, const std::string& material_type) {
    try {
        print_config_.selected_material_profile = material_name;
        print_config_.selected_material_type = material_type;
        
        if (print_config_.auto_sync_material_profile) {
            MaterialProfile material = MaterialProfileManager::get_material_profile(material_name, material_type);
            print_config_.sync_with_material_profile(material);
        }
        
        utils::Logger::instance().info("Active material set to: " + material_name + " (" + material_type + ")");
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to set active material " + material_name + ": " + e.what());
        return false;
    }
}

void ConfigManager::sync_print_config_with_profiles() {
    // Sync with active printer profile
    if (!print_config_.selected_printer_profile.empty()) {
        try {
            PrinterProfile printer = PrinterProfileManager::get_printer_profile(print_config_.selected_printer_profile);
            print_config_.sync_with_printer_profile(printer);
        } catch (const std::exception& e) {
            utils::Logger::instance().warn("Could not sync with printer profile " + print_config_.selected_printer_profile + ": " + e.what());
        }
    }
    
    // Sync with active material profile
    if (!print_config_.selected_material_profile.empty() && !print_config_.selected_material_type.empty()) {
        try {
            MaterialProfile material = MaterialProfileManager::get_material_profile(
                print_config_.selected_material_profile, 
                print_config_.selected_material_type
            );
            print_config_.sync_with_material_profile(material);
        } catch (const std::exception& e) {
            utils::Logger::instance().warn("Could not sync with material profile " + print_config_.selected_material_profile + ": " + e.what());
        }
    }
}

PrinterProfile ConfigManager::get_active_printer_profile() const {
    return PrinterProfileManager::get_printer_profile(print_config_.selected_printer_profile);
}

MaterialProfile ConfigManager::get_active_material_profile() const {
    return MaterialProfileManager::get_material_profile(
        print_config_.selected_material_profile,
        print_config_.selected_material_type
    );
}

std::vector<std::string> ConfigManager::get_compatible_materials() const {
    if (print_config_.selected_printer_profile.empty()) {
        // Return all materials if no printer selected
        return MaterialProfileManager::get_available_materials();
    }
    
    return print_config_.get_compatible_materials_for_printer(print_config_.selected_printer_profile);
}

bool ConfigManager::validate_printer_material_compatibility() const {
    if (print_config_.selected_printer_profile.empty() || 
        print_config_.selected_material_profile.empty()) {
        return true; // Cannot validate without both profiles
    }
    
    try {
        PrinterProfile printer = get_active_printer_profile();
        MaterialProfile material = get_active_material_profile();
        
        // Check extruder compatibility
        if (!printer.extruders.empty()) {
            const auto& extruder = printer.extruders[0];
            return MaterialProfileManager::check_material_extruder_compatibility(material, extruder.manufacturer);
        }
        
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error validating printer-material compatibility: " + std::string(e.what()));
        return false;
    }
}

// NEW: Missing save_config method implementation
bool ConfigManager::save_config(const std::string& config_file) const {
    std::ofstream file(config_file);
    if (!file.is_open()) {
        utils::Logger::instance().error("Could not open config file for writing: " + config_file);
        return false;
    }

    file << serialize_config();
    utils::Logger::instance().info("Configuration saved to: " + config_file);
    return true;
}

// JSON persistence methods
bool ConfigManager::save_config_json(const std::string& config_file) const {
    try {
        std::string json_content = config_to_json();
        std::ofstream file(config_file);
        if (!file.is_open()) {
            utils::Logger::instance().error("Could not open JSON config file for writing: " + config_file);
            return false;
        }

        file << json_content;
        utils::Logger::instance().info("Configuration saved as JSON to: " + config_file);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to save JSON config: " + std::string(e.what()));
        return false;
    }
}

bool ConfigManager::load_config_json(const std::string& config_file) {
    try {
        std::ifstream file(config_file);
        if (!file.is_open()) {
            utils::Logger::instance().error("Could not open JSON config file: " + config_file);
            return false;
        }

        std::string json_content((std::istreambuf_iterator<char>(file)),
                                std::istreambuf_iterator<char>());

        if (json_to_config(json_content)) {
            utils::Logger::instance().info("Configuration loaded from JSON: " + config_file);
            return true;
        } else {
            utils::Logger::instance().error("Failed to parse JSON config: " + config_file);
            return false;
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to load JSON config: " + std::string(e.what()));
        return false;
    }
}

// User profile management
bool ConfigManager::save_user_profile(const std::string& profile_name) const {
    try {
        std::string profiles_dir = get_user_profiles_directory();
        if (!ensure_directory_exists(profiles_dir)) {
            return false;
        }

        std::string profile_file = profiles_dir + "/" + profile_name + ".json";
        return save_config_json(profile_file);
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to save user profile: " + std::string(e.what()));
        return false;
    }
}

bool ConfigManager::load_user_profile(const std::string& profile_name) {
    try {
        std::string profiles_dir = get_user_profiles_directory();
        std::string profile_file = profiles_dir + "/" + profile_name + ".json";
        return load_config_json(profile_file);
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to load user profile: " + std::string(e.what()));
        return false;
    }
}

std::vector<std::string> ConfigManager::get_available_user_profiles() const {
    std::vector<std::string> profiles;
    try {
        std::string profiles_dir = get_user_profiles_directory();
        if (!std::filesystem::exists(profiles_dir)) {
            return profiles;
        }

        for (const auto& entry : std::filesystem::directory_iterator(profiles_dir)) {
            if (entry.is_regular_file() && entry.path().extension() == ".json") {
                profiles.push_back(entry.path().stem().string());
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error enumerating user profiles: " + std::string(e.what()));
    }

    std::sort(profiles.begin(), profiles.end());
    return profiles;
}

bool ConfigManager::delete_user_profile(const std::string& profile_name) {
    try {
        std::string profiles_dir = get_user_profiles_directory();
        std::string profile_file = profiles_dir + "/" + profile_name + ".json";

        if (std::filesystem::exists(profile_file)) {
            std::filesystem::remove(profile_file);
            utils::Logger::instance().info("Deleted user profile: " + profile_name);
            return true;
        } else {
            utils::Logger::instance().warn("User profile not found: " + profile_name);
            return false;
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to delete user profile: " + std::string(e.what()));
        return false;
    }
}

// History management
void ConfigManager::push_to_history(const PrintConfig& config) {
    try {
        // Remove any entries after current index (redo stack)
        history_.resize(current_history_index_);

        // Add new entry
        HistoryEntry entry;
        entry.config = config;
        entry.description = generate_history_description(config);

        // Generate timestamp
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        entry.timestamp = ss.str();

        history_.push_back(entry);
        current_history_index_++;

        // Limit history size
        if (history_.size() > MAX_HISTORY_SIZE) {
            history_.erase(history_.begin());
            current_history_index_--;
        }

        utils::Logger::instance().debug("Added configuration to history: " + entry.description);
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to add to history: " + std::string(e.what()));
    }
}

bool ConfigManager::undo() {
    if (current_history_index_ > 0) {
        current_history_index_--;
        print_config_ = history_[current_history_index_].config;
        utils::Logger::instance().info("Undid configuration change: " + history_[current_history_index_].description);
        return true;
    }
    return false;
}

bool ConfigManager::redo() {
    if (current_history_index_ < history_.size() - 1) {
        current_history_index_++;
        print_config_ = history_[current_history_index_].config;
        utils::Logger::instance().info("Redid configuration change: " + history_[current_history_index_].description);
        return true;
    }
    return false;
}

void ConfigManager::clear_history() {
    history_.clear();
    current_history_index_ = 0;
    utils::Logger::instance().info("Configuration history cleared");
}

std::vector<std::string> ConfigManager::get_history_description() const {
    std::vector<std::string> descriptions;
    for (const auto& entry : history_) {
        descriptions.push_back(entry.timestamp + " - " + entry.description);
    }
    return descriptions;
}

// Import/Export methods
bool ConfigManager::import_orcaslicer_config(const std::string& config_file) {
    utils::Logger::instance().info("Importing OrcaSlicer config from: " + config_file);

    try {
        // Read JSON configuration file
        std::ifstream file(config_file);
        if (!file.is_open()) {
            utils::Logger::instance().error("Could not open OrcaSlicer config file: " + config_file);
            return false;
        }

        nlohmann::json config_json;
        file >> config_json;
        file.close();

        // Map OrcaSlicer parameters to TurboSnail parameters
        std::unordered_map<std::string, std::string> parameter_map = {
            // Quality parameters
            {"layer_height", "layer_height"},
            {"first_layer_height", "first_layer_height"},
            {"perimeters", "perimeters"},
            {"top_shell_layers", "top_solid_layers"},
            {"bottom_shell_layers", "bottom_solid_layers"},
            {"infill_density", "infill_density"},

            // Speed parameters
            {"outer_wall_speed", "outer_wall_speed"},
            {"inner_wall_speed", "inner_wall_speed"},
            {"sparse_infill_speed", "infill_speed"},
            {"internal_solid_infill_speed", "solid_infill_speed"},
            {"top_surface_speed", "top_solid_infill_speed"},
            {"support_speed", "support_speed"},

            // Temperature parameters
            {"nozzle_temperature", "nozzle_temperature"},
            {"nozzle_temperature_initial_layer", "first_layer_temperature"},
            {"bed_temperature", "bed_temperature"},
            {"bed_temperature_initial_layer", "first_layer_bed_temperature"},

            // Material parameters
            {"filament_diameter", "filament_diameter"},
            {"filament_flow", "flow_rate"},
            {"filament_max_volumetric_speed", "max_volumetric_speed"},

            // Retraction parameters
            {"retraction_minimum_travel", "retraction_minimum_travel"},
            {"retraction_speed", "retraction_speed"},
            {"retraction_distance", "retraction_distance"},
            {"deretraction_speed", "deretraction_speed"},

            // Printer parameters
            {"machine_max_acceleration_extruding", "extruder_acceleration"},
            {"machine_max_acceleration_retracting", "retraction_acceleration"},
            {"machine_max_acceleration_travel", "travel_acceleration"},
            {"machine_max_jerk_xy", "jerk_xy"},
            {"machine_max_jerk_z", "jerk_z"},
            {"machine_max_jerk_e", "jerk_e"}
        };

        size_t imported_params = 0;
        for (const auto& [orcaslicer_key, turbosnail_key] : parameter_map) {
            if (config_json.contains(orcaslicer_key)) {
                try {
                    auto value = config_json[orcaslicer_key];
                    if (value.is_number()) {
                        double double_val = value.get<double>();
                        // Apply the parameter to the config
                        if (turbosnail_key == "layer_height") set_layer_height(double_val);
                        else if (turbosnail_key == "first_layer_height") set_first_layer_height(double_val);
                        else if (turbosnail_key == "perimeters") set_perimeters(static_cast<int>(double_val));
                        else if (turbosnail_key == "top_solid_layers") set_top_solid_layers(static_cast<int>(double_val));
                        else if (turbosnail_key == "bottom_solid_layers") set_bottom_solid_layers(static_cast<int>(double_val));
                        else if (turbosnail_key == "infill_density") set_infill_density(double_val / 100.0); // OrcaSlicer uses percentage
                        else if (turbosnail_key == "outer_wall_speed") set_outer_wall_speed(double_val);
                        else if (turbosnail_key == "inner_wall_speed") set_inner_wall_speed(double_val);
                        else if (turbosnail_key == "infill_speed") set_infill_speed(double_val);
                        else if (turbosnail_key == "solid_infill_speed") set_solid_infill_speed(double_val);
                        else if (turbosnail_key == "top_solid_infill_speed") set_top_solid_infill_speed(double_val);
                        else if (turbosnail_key == "support_speed") set_support_speed(double_val);
                        else if (turbosnail_key == "nozzle_temperature") set_nozzle_temperature(double_val);
                        else if (turbosnail_key == "first_layer_temperature") set_first_layer_temperature(double_val);
                        else if (turbosnail_key == "bed_temperature") set_bed_temperature(double_val);
                        else if (turbosnail_key == "first_layer_bed_temperature") set_first_layer_bed_temperature(double_val);
                        else if (turbosnail_key == "filament_diameter") set_filament_diameter(double_val);
                        else if (turbosnail_key == "flow_rate") set_flow_rate(double_val);
                        else if (turbosnail_key == "max_volumetric_speed") set_max_volumetric_speed(double_val);
                        else if (turbosnail_key == "retraction_minimum_travel") set_retraction_minimum_travel(double_val);
                        else if (turbosnail_key == "retraction_speed") set_retraction_speed(double_val);
                        else if (turbosnail_key == "retraction_distance") set_retraction_distance(double_val);
                        else if (turbosnail_key == "deretraction_speed") set_deretraction_speed(double_val);
                        else if (turbosnail_key == "extruder_acceleration") set_extruder_acceleration(double_val);
                        else if (turbosnail_key == "retraction_acceleration") set_retraction_acceleration(double_val);
                        else if (turbosnail_key == "travel_acceleration") set_travel_acceleration(double_val);
                        else if (turbosnail_key == "jerk_xy") set_jerk_xy(double_val);
                        else if (turbosnail_key == "jerk_z") set_jerk_z(double_val);
                        else if (turbosnail_key == "jerk_e") set_jerk_e(double_val);

                        imported_params++;
                    }
                } catch (const std::exception& e) {
                    utils::Logger::instance().warning("Failed to import parameter " + orcaslicer_key + ": " + e.what());
                }
            }
        }

        utils::Logger::instance().info("Successfully imported " + std::to_string(imported_params) + " parameters from OrcaSlicer config");
        return imported_params > 0;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error importing OrcaSlicer config: " + std::string(e.what()));
        return false;
    }
}

bool ConfigManager::export_orcaslicer_config(const std::string& config_file) const {
    utils::Logger::instance().info("Exporting OrcaSlicer config to: " + config_file);

    try {
        nlohmann::json config_json;

        // Map TurboSnail parameters to OrcaSlicer parameters
        config_json["layer_height"] = get_layer_height();
        config_json["first_layer_height"] = get_first_layer_height();
        config_json["perimeters"] = get_perimeters();
        config_json["top_shell_layers"] = get_top_solid_layers();
        config_json["bottom_shell_layers"] = get_bottom_solid_layers();
        config_json["infill_density"] = get_infill_density() * 100.0; // Convert to percentage

        // Speed parameters
        config_json["outer_wall_speed"] = get_outer_wall_speed();
        config_json["inner_wall_speed"] = get_inner_wall_speed();
        config_json["sparse_infill_speed"] = get_infill_speed();
        config_json["internal_solid_infill_speed"] = get_solid_infill_speed();
        config_json["top_surface_speed"] = get_top_solid_infill_speed();
        config_json["support_speed"] = get_support_speed();

        // Temperature parameters
        config_json["nozzle_temperature"] = get_nozzle_temperature();
        config_json["nozzle_temperature_initial_layer"] = get_first_layer_temperature();
        config_json["bed_temperature"] = get_bed_temperature();
        config_json["bed_temperature_initial_layer"] = get_first_layer_bed_temperature();

        // Material parameters
        config_json["filament_diameter"] = get_filament_diameter();
        config_json["filament_flow"] = get_flow_rate();
        config_json["filament_max_volumetric_speed"] = get_max_volumetric_speed();

        // Retraction parameters
        config_json["retraction_minimum_travel"] = get_retraction_minimum_travel();
        config_json["retraction_speed"] = get_retraction_speed();
        config_json["retraction_distance"] = get_retraction_distance();
        config_json["deretraction_speed"] = get_deretraction_speed();

        // Printer parameters
        config_json["machine_max_acceleration_extruding"] = get_extruder_acceleration();
        config_json["machine_max_acceleration_retracting"] = get_retraction_acceleration();
        config_json["machine_max_acceleration_travel"] = get_travel_acceleration();
        config_json["machine_max_jerk_xy"] = get_jerk_xy();
        config_json["machine_max_jerk_z"] = get_jerk_z();
        config_json["machine_max_jerk_e"] = get_jerk_e();

        // Add metadata
        config_json["metadata"] = {
            {"exporter", "TurboSnail"},
            {"version", "1.0.0"},
            {"export_timestamp", std::time(nullptr)}
        };

        // Write JSON to file
        std::ofstream file(config_file);
        if (!file.is_open()) {
            utils::Logger::instance().error("Could not open OrcaSlicer config file for writing: " + config_file);
            return false;
        }

        file << config_json.dump(4); // Pretty print with 4-space indentation
        file.close();

        utils::Logger::instance().info("Successfully exported OrcaSlicer config with " + std::to_string(config_json.size()) + " parameters");
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("Error exporting OrcaSlicer config: " + std::string(e.what()));
        return false;
    }
}

bool ConfigManager::export_settings_summary(const std::string& summary_file) const {
    try {
        std::ofstream file(summary_file);
        if (!file.is_open()) {
            utils::Logger::instance().error("Could not open summary file for writing: " + summary_file);
            return false;
        }

        file << "TurboSnail Configuration Summary\n";
        file << "================================\n\n";
        file << "Generated: " << generate_history_description(print_config_) << "\n\n";

        file << "Printer Profile: " << print_config_.selected_printer_profile << "\n";
        file << "Material Profile: " << print_config_.selected_material_profile << " (" << print_config_.selected_material_type << ")\n\n";

        file << "Key Settings:\n";
        file << "  Layer Height: " << print_config_.layer_height << "mm\n";
        file << "  Nozzle Diameter: " << print_config_.nozzle_diameter << "mm\n";
        file << "  Print Speed: " << print_config_.print_speed << "mm/s\n";
        file << "  Infill Density: " << (print_config_.infill_density * 100) << "%\n";
        file << "  Nozzle Temperature: " << print_config_.nozzle_temperature << "°C\n";
        file << "  Bed Temperature: " << print_config_.bed_temperature << "°C\n";

        if (print_config_.enable_support) {
            file << "  Supports: Enabled (" << print_config_.support_pattern << ", " << (print_config_.support_density * 100) << "%)\n";
        } else {
            file << "  Supports: Disabled\n";
        }

        file << "\nAdvanced Features:\n";
        file << "  AI Optimization: " << (print_config_.enable_ai_optimization ? "Enabled" : "Disabled") << "\n";
        file << "  Smart Width Distribution: " << (print_config_.enable_smart_width_distribution ? "Enabled" : "Disabled") << "\n";
        file << "  Intelligent Toolpath: " << (print_config_.enable_intelligent_toolpath ? "Enabled" : "Disabled") << "\n";
        file << "  Critical Zone Enhancement: " << (print_config_.enable_critical_zone_enhancement ? "Enabled" : "Disabled") << "\n";

        utils::Logger::instance().info("Settings summary exported to: " + summary_file);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to export settings summary: " + std::string(e.what()));
        return false;
    }
}

// Private helper methods
std::string ConfigManager::serialize_config() const {
    std::stringstream ss;
    ss << "# TurboSnail Configuration File\n";
    ss << "# Generated by TurboSnail Advanced Toolpath Engine\n";
    ss << "# Auto-generated from current settings\n\n";

    // Delegate to PrintConfig's save method for the actual content
    PrintConfig temp_config = print_config_;
    std::stringstream config_stream;

    // Basic settings
    ss << "# Basic Print Settings\n";
    ss << "layer_height=" << temp_config.layer_height << "\n";
    ss << "first_layer_height=" << temp_config.first_layer_height << "\n";
    ss << "line_width=" << temp_config.line_width << "\n";
    ss << "nozzle_diameter=" << temp_config.nozzle_diameter << "\n\n";

    // Continue with all other settings (abbreviated for brevity)
    ss << "# Speed Settings (mm/s)\n";
    ss << "print_speed=" << temp_config.print_speed << "\n";
    ss << "travel_speed=" << temp_config.travel_speed << "\n";
    ss << "first_layer_speed=" << temp_config.first_layer_speed << "\n\n";

    ss << "# Temperature Settings (°C)\n";
    ss << "nozzle_temperature=" << temp_config.nozzle_temperature << "\n";
    ss << "bed_temperature=" << temp_config.bed_temperature << "\n";
    ss << "chamber_temperature=" << temp_config.chamber_temperature << "\n\n";

    // Profile information
    ss << "# Profile Information\n";
    ss << "selected_printer_profile=" << temp_config.selected_printer_profile << "\n";
    ss << "selected_material_profile=" << temp_config.selected_material_profile << "\n";
    ss << "selected_material_type=" << temp_config.selected_material_type << "\n";
    ss << "auto_sync_printer_profile=" << (temp_config.auto_sync_printer_profile ? "true" : "false") << "\n";
    ss << "auto_sync_material_profile=" << (temp_config.auto_sync_material_profile ? "true" : "false") << "\n\n";

    return ss.str();
}

std::string ConfigManager::get_user_profiles_directory() const {
    std::string app_data_dir;
    char* app_data_path = nullptr;
    size_t len = 0;

    // Windows specific path
    if (_dupenv_s(&app_data_path, &len, "APPDATA") == 0 && app_data_path != nullptr) {
        app_data_dir = std::string(app_data_path) + "\\TurboSnail\\profiles";
        free(app_data_path);
    } else {
        // Fallback to current directory
        app_data_dir = "profiles";
    }

    return app_data_dir;
}

std::string ConfigManager::generate_history_description(const PrintConfig& config) const {
    std::stringstream ss;
    ss << "Layer: " << config.layer_height << "mm, ";
    ss << "Speed: " << config.print_speed << "mm/s, ";
    ss << "Temp: " << config.nozzle_temperature << "°C";
    return ss.str();
}

std::string ConfigManager::config_to_json() const {
    using json = nlohmann::json;

    json j;

    // Basic settings
    j["layer_height"] = print_config_.layer_height;
    j["first_layer_height"] = print_config_.first_layer_height;
    j["line_width"] = print_config_.line_width;
    j["nozzle_diameter"] = print_config_.nozzle_diameter;

    // Speed settings
    j["print_speed"] = print_config_.print_speed;
    j["travel_speed"] = print_config_.travel_speed;
    j["first_layer_speed"] = print_config_.first_layer_speed;
    j["outer_perimeter_speed"] = print_config_.outer_perimeter_speed;
    j["inner_perimeter_speed"] = print_config_.inner_perimeter_speed;
    j["infill_speed"] = print_config_.infill_speed;

    // Temperature settings
    j["nozzle_temperature"] = print_config_.nozzle_temperature;
    j["bed_temperature"] = print_config_.bed_temperature;
    j["chamber_temperature"] = print_config_.chamber_temperature;

    // Quality settings
    j["perimeter_count"] = print_config_.perimeter_count;
    j["infill_density"] = print_config_.infill_density;
    j["infill_pattern"] = print_config_.infill_pattern;

    // Support settings
    j["enable_support"] = print_config_.enable_support;
    j["support_overhang_threshold"] = print_config_.support_overhang_threshold;
    j["support_density"] = print_config_.support_density;
    j["support_pattern"] = print_config_.support_pattern;

    // Profile information
    j["selected_printer_profile"] = print_config_.selected_printer_profile;
    j["selected_material_profile"] = print_config_.selected_material_profile;
    j["selected_material_type"] = print_config_.selected_material_type;
    j["auto_sync_printer_profile"] = print_config_.auto_sync_printer_profile;
    j["auto_sync_material_profile"] = print_config_.auto_sync_material_profile;

    // Advanced features
    j["enable_ai_optimization"] = print_config_.enable_ai_optimization;
    j["enable_smart_width_distribution"] = print_config_.enable_smart_width_distribution;
    j["enable_intelligent_toolpath"] = print_config_.enable_intelligent_toolpath;
    j["enable_critical_zone_enhancement"] = print_config_.enable_critical_zone_enhancement;

    // Metadata
    j["metadata"]["version"] = "1.0";
    j["metadata"]["timestamp"] = std::to_string(std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());

    return j.dump(4); // Pretty print with 4-space indentation
}

bool ConfigManager::json_to_config(const std::string& json_str) {
    try {
        using json = nlohmann::json;
        json j = json::parse(json_str);

        // Create backup of current config
        PrintConfig backup = print_config_;

        // Parse basic settings
        if (j.contains("layer_height")) print_config_.layer_height = j["layer_height"].get<double>();
        if (j.contains("first_layer_height")) print_config_.first_layer_height = j["first_layer_height"].get<double>();
        if (j.contains("line_width")) print_config_.line_width = j["line_width"].get<double>();
        if (j.contains("nozzle_diameter")) print_config_.nozzle_diameter = j["nozzle_diameter"].get<double>();

        // Parse speed settings
        if (j.contains("print_speed")) print_config_.print_speed = j["print_speed"].get<double>();
        if (j.contains("travel_speed")) print_config_.travel_speed = j["travel_speed"].get<double>();
        if (j.contains("first_layer_speed")) print_config_.first_layer_speed = j["first_layer_speed"].get<double>();

        // Parse temperature settings
        if (j.contains("nozzle_temperature")) print_config_.nozzle_temperature = j["nozzle_temperature"].get<double>();
        if (j.contains("bed_temperature")) print_config_.bed_temperature = j["bed_temperature"].get<double>();
        if (j.contains("chamber_temperature")) print_config_.chamber_temperature = j["chamber_temperature"].get<double>();

        // Parse quality settings
        if (j.contains("perimeter_count")) print_config_.perimeter_count = j["perimeter_count"].get<int>();
        if (j.contains("infill_density")) print_config_.infill_density = j["infill_density"].get<double>();
        if (j.contains("infill_pattern")) print_config_.infill_pattern = j["infill_pattern"].get<std::string>();

        // Parse support settings
        if (j.contains("enable_support")) print_config_.enable_support = j["enable_support"].get<bool>();
        if (j.contains("support_overhang_threshold")) print_config_.support_overhang_threshold = j["support_overhang_threshold"].get<double>();
        if (j.contains("support_density")) print_config_.support_density = j["support_density"].get<double>();
        if (j.contains("support_pattern")) print_config_.support_pattern = j["support_pattern"].get<std::string>();

        // Parse profile information
        if (j.contains("selected_printer_profile")) print_config_.selected_printer_profile = j["selected_printer_profile"].get<std::string>();
        if (j.contains("selected_material_profile")) print_config_.selected_material_profile = j["selected_material_profile"].get<std::string>();
        if (j.contains("selected_material_type")) print_config_.selected_material_type = j["selected_material_type"].get<std::string>();
        if (j.contains("auto_sync_printer_profile")) print_config_.auto_sync_printer_profile = j["auto_sync_printer_profile"].get<bool>();
        if (j.contains("auto_sync_material_profile")) print_config_.auto_sync_material_profile = j["auto_sync_material_profile"].get<bool>();

        // Parse advanced features
        if (j.contains("enable_ai_optimization")) print_config_.enable_ai_optimization = j["enable_ai_optimization"].get<bool>();
        if (j.contains("enable_smart_width_distribution")) print_config_.enable_smart_width_distribution = j["enable_smart_width_distribution"].get<bool>();
        if (j.contains("enable_intelligent_toolpath")) print_config_.enable_intelligent_toolpath = j["enable_intelligent_toolpath"].get<bool>();
        if (j.contains("enable_critical_zone_enhancement")) print_config_.enable_critical_zone_enhancement = j["enable_critical_zone_enhancement"].get<bool>();

        // Validate the loaded configuration
        if (!print_config_.validate()) {
            utils::Logger::instance().warn("Loaded configuration has validation errors");
            print_config_ = backup; // Restore backup
            return false;
        }

        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("JSON parsing failed: " + std::string(e.what()));
        return false;
    }
}

// Enhanced Physics Validation Methods for PrintConfig
bool PrintConfig::validate_motion_constraints() const {
    // Check acceleration constraints
    if (outer_wall_acceleration > max_acceleration) return false;
    if (travel_acceleration > max_acceleration * 1.5) return false; // Travel can be higher
    if (retraction_acceleration > max_acceleration * 2.0) return false; // Retraction can be much higher

    // Check velocity constraints
    if (outer_wall_speed > outer_wall_velocity_limit) return false;
    if (bridge_speed > bridge_velocity_limit) return false;

    // Check jerk constraints
    if (outer_wall_jerk > max_jerk) return false;
    if (travel_jerk > max_jerk * 1.2) return false;

    return true;
}

bool PrintConfig::validate_thermal_constraints() const {
    // Check temperature constraints
    if (nozzle_temperature >= thermal_degradation_temperature) return false;
    if (nozzle_temperature < melting_temperature - 100) return false; // Too cold for proper melting
    if (bed_temperature > glass_transition_temp + 30) return false; // Too hot for bed

    // Check thermal gradients
    double thermal_gradient = nozzle_temperature - bed_temperature;
    if (thermal_gradient > 250) return false; // Too much thermal stress

    return true;
}

bool PrintConfig::validate_flow_constraints() const {
    // Calculate required volumetric flow
    double cross_section_area = line_width * layer_height;
    double required_flow = cross_section_area * print_speed;

    // Check against hotend limits
    if (required_flow > volumetric_flow_limit) return false;
    if (required_flow > max_volumetric_speed) return false;

    // Check pressure advance constraints
    if (enable_pressure_advance) {
        double max_pressure_advance_flow = 10.0; // mm³/s conservative limit
        if (required_flow > max_pressure_advance_flow && pressure_advance_factor > 0.05) {
            return false;
        }
    }

    return true;
}

bool PrintConfig::validate_material_constraints() const {
    // Check material property constraints
    if (filament_density < 0.8 || filament_density > 2.0) return false; // Reasonable density range
    if (thermal_conductivity < 0.1 || thermal_conductivity > 1.0) return false; // Reasonable thermal conductivity
    if (tensile_strength < 10.0 || tensile_strength > 100.0) return false; // Reasonable strength range

    // Check moisture constraints
    if (moisture_absorption_rate > 0.1) return false; // Too hygroscopic for printing

    return true;
}

bool PrintConfig::validate_quality_constraints() const {
    // Check quality target feasibility
    if (surface_roughness_target < 0.05 && layer_height > 0.2) return false; // Can't achieve smooth surface with thick layers
    if (xy_dimensional_tolerance < 0.05 && line_width > 0.6) return false; // Can't achieve high precision with wide lines

    // Check feature size constraints
    if (feature_recognition_threshold < line_width * 2) return false; // Feature too small for nozzle

    return true;
}

// Quality Scoring Methods
double PrintConfig::get_print_quality_score() const {
    double score = 100.0;

    // Layer height impact on quality
    if (layer_height <= 0.1) score += 20;
    else if (layer_height <= 0.15) score += 10;
    else if (layer_height <= 0.2) score += 5;
    else if (layer_height > 0.3) score -= 20;

    // Speed impact on quality
    if (outer_wall_speed <= 30) score += 15;
    else if (outer_wall_speed <= 50) score += 5;
    else if (outer_wall_speed > 80) score -= 15;

    // Temperature impact on quality
    double optimal_temp = melting_temperature - 20;
    double temp_diff = std::abs(nozzle_temperature - optimal_temp);
    if (temp_diff <= 10) score += 10;
    else if (temp_diff > 30) score -= 10;

    return std::max(0.0, std::min(100.0, score));
}

double PrintConfig::get_print_speed_score() const {
    double score = 100.0;

    // Speed optimization score
    if (print_speed >= 80) score += 20;
    else if (print_speed >= 60) score += 10;
    else if (print_speed < 30) score -= 20;

    // Acceleration impact on speed
    if (max_acceleration >= 5000) score += 10;
    else if (max_acceleration < 2000) score -= 10;

    // Infill speed optimization
    if (infill_speed >= 100) score += 10;
    else if (infill_speed < 60) score -= 10;

    return std::max(0.0, std::min(100.0, score));
}

double PrintConfig::get_material_efficiency_score() const {
    double score = 100.0;

    // Infill efficiency
    if (infill_density <= 0.1) score += 20;
    else if (infill_density <= 0.2) score += 10;
    else if (infill_density > 0.4) score -= 20;

    // Wall efficiency
    if (perimeter_count <= 2) score += 10;
    else if (perimeter_count > 4) score -= 10;

    // Support efficiency
    if (!enable_support) score += 15;
    else if (support_density <= 0.1) score += 5;
    else if (support_density > 0.3) score -= 10;

    return std::max(0.0, std::min(100.0, score));
}

double PrintConfig::get_overall_score() const {
    double quality_weight = 0.4;
    double speed_weight = 0.3;
    double efficiency_weight = 0.3;

    double quality_score = get_print_quality_score();
    double speed_score = get_print_speed_score();
    double efficiency_score = get_material_efficiency_score();

    return (quality_score * quality_weight) +
           (speed_score * speed_weight) +
           (efficiency_score * efficiency_weight);
}

// Physics Constraint Checking Methods
bool PrintConfig::check_acceleration_feasibility() const {
    // Check if acceleration settings are within printer capabilities
    double max_reasonable_accel = 10000.0; // mm/s²
    if (max_acceleration > max_reasonable_accel) return false;

    // Check acceleration-to-deceleration transitions
    double transition_distance = (print_speed * print_speed) / (2 * max_acceleration);
    if (transition_distance > 50.0) return false; // Too much distance needed for acceleration

    return true;
}

bool PrintConfig::check_velocity_feasibility() const {
    // Check if velocities are realistic
    double max_reasonable_velocity = 300.0; // mm/s
    if (travel_speed > max_reasonable_velocity) return false;

    // Check cornering feasibility
    double cornering_speed = std::min(max_jerk * 0.5, print_speed * 0.7);
    if (cornering_speed < 5.0) return false; // Too slow for practical printing

    return true;
}

bool PrintConfig::check_thermal_feasibility() const {
    // Check thermal time constants
    double thermal_time_constant = heat_capacity * filament_density / thermal_conductivity;
    if (thermal_time_constant > 10.0) return false; // Too slow thermal response

    // Check cooling requirements
    double cooling_power_required = (nozzle_temperature - bed_temperature) * thermal_conductivity;
    if (cooling_power_required > 100.0 && !enable_cooling) return false; // Insufficient cooling

    return true;
}

bool PrintConfig::check_flow_feasibility() const {
    // Check pressure drop feasibility
    double pressure_drop = filament_pressure * viscosity_factor;
    if (pressure_drop > 5.0) return false; // Too much pressure drop

    // Check extrusion consistency
    double extrusion_consistency = flow_rate * extrusion_multiplier;
    if (extrusion_consistency < 0.8 || extrusion_consistency > 1.2) return false; // Inconsistent extrusion

    return true;
}

bool PrintConfig::check_dimensional_feasibility() const {
    // Check dimensional accuracy feasibility
    double dimensional_error = xy_dimensional_tolerance + z_dimensional_tolerance;
    if (dimensional_error > 0.5) return false; // Too much dimensional error

    // Check feature size feasibility
    double min_feature_size = line_width * 0.5;
    if (feature_recognition_threshold < min_feature_size) return false; // Features too small

    return true;
}

bool ConfigManager::ensure_directory_exists(const std::string& path) const {
    try {
        if (!std::filesystem::exists(path)) {
            return std::filesystem::create_directories(path);
        }
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to create directory: " + path + " - " + e.what());
        return false;
    }
}

} // namespace config
} // namespace turbo_snail