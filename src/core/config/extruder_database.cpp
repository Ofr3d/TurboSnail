#include "extruder_database.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>

namespace turbo_snail::config {

std::vector<NozzleSpec> ExtruderDatabase::oem_nozzles_;
std::vector<HotendSpec> ExtruderDatabase::oem_hotends_;
std::vector<ExtruderSpec> ExtruderDatabase::oem_extruders_;
std::vector<ToolheadProfile> ExtruderDatabase::oem_toolheads_;

std::vector<NozzleSpec> ExtruderDatabase::custom_nozzles_;
std::vector<HotendSpec> ExtruderDatabase::custom_hotends_;
std::vector<ExtruderSpec> ExtruderDatabase::custom_extruders_;

std::vector<NozzleSpec> ExtruderDatabase::load_nozzle_database() {
    if (oem_nozzles_.empty()) {
        initialize_nozzle_database();
    }
    
    std::vector<NozzleSpec> all_nozzles = oem_nozzles_;
    all_nozzles.insert(all_nozzles.end(), custom_nozzles_.begin(), custom_nozzles_.end());
    
    utils::Logger::instance().info("Loaded " + std::to_string(all_nozzles.size()) + " nozzle specifications");
    return all_nozzles;
}

NozzleSpec ExtruderDatabase::get_nozzle_by_name(const std::string& name) {
    auto all_nozzles = load_nozzle_database();
    
    for (const auto& nozzle : all_nozzles) {
        if (nozzle.name == name) {
            return nozzle;
        }
    }
    
    // Return default 0.4mm brass nozzle as fallback
    NozzleSpec default_nozzle;
    default_nozzle.name = "Generic 0.4mm Brass";
    default_nozzle.diameter = 0.4;
    default_nozzle.material = "brass";
    default_nozzle.max_temperature = 250.0;
    default_nozzle.compatible_materials = {"PLA", "PETG", "ABS"};
    
    utils::Logger::instance().warn("Nozzle '" + name + "' not found, using generic 0.4mm brass");
    return default_nozzle;
}

bool ExtruderDatabase::check_material_nozzle_compatibility(const std::string& material, const NozzleSpec& nozzle) {
    auto it = std::find(nozzle.compatible_materials.begin(), nozzle.compatible_materials.end(), material);
    
    if (it != nozzle.compatible_materials.end()) {
        return true;
    }
    
    // Special abrasive material checks
    if (material == "CARBON_FIBER" || material == "GLASS_FIBER" || material.find("CF_") != std::string::npos) {
        if (!nozzle.carbon_fiber_safe && !nozzle.glass_fiber_safe) {
            utils::Logger::instance().warn("Material " + material + " may damage " + nozzle.material + " nozzle");
            return false;
        }
    }
    
    return false;
}

double ExtruderDatabase::calculate_optimal_layer_height(const NozzleSpec& nozzle, double quality_factor) {
    // Optimal layer height is typically 75% of nozzle diameter
    double optimal = nozzle.diameter * quality_factor;
    
    // Ensure reasonable bounds
    optimal = std::max(0.1, std::min(optimal, nozzle.diameter * 0.8));
    
    utils::Logger::instance().debug("Optimal layer height for " + std::to_string(nozzle.diameter) + 
                                  "mm nozzle: " + std::to_string(optimal) + "mm");
    
    return optimal;
}

bool ExtruderDatabase::submit_custom_nozzle(const NozzleSpec& nozzle, bool requires_approval) {
    std::string error_message;
    if (!validate_nozzle_spec(nozzle, error_message)) {
        utils::Logger::instance().error("Invalid nozzle specification: " + error_message);
        return false;
    }
    
    if (requires_approval) {
        utils::Logger::instance().info("Custom nozzle '" + nozzle.name + "' submitted for approval");
        // In production, this would go to a moderation queue
        return true;
    } else {
        custom_nozzles_.push_back(nozzle);
        utils::Logger::instance().info("Custom nozzle '" + nozzle.name + "' added to database");
        return true;
    }
}

bool ExtruderDatabase::validate_nozzle_spec(const NozzleSpec& spec, std::string& error_message) {
    if (spec.name.empty()) {
        error_message = "Nozzle name cannot be empty";
        return false;
    }
    
    if (spec.diameter <= 0.0 || spec.diameter > 3.0) {
        error_message = "Invalid nozzle diameter: " + std::to_string(spec.diameter);
        return false;
    }
    
    if (spec.max_temperature < 150.0 || spec.max_temperature > 500.0) {
        error_message = "Invalid maximum temperature: " + std::to_string(spec.max_temperature);
        return false;
    }
    
    if (spec.max_volumetric_flow <= 0.0) {
        error_message = "Invalid volumetric flow rate: " + std::to_string(spec.max_volumetric_flow);
        return false;
    }
    
    return true;
}

void ExtruderDatabase::initialize_nozzle_database() {
    utils::Logger::instance().info("Initializing nozzle database");
    
    // E3D V6 Standard Brass Nozzles
    NozzleSpec e3d_brass_04;
    e3d_brass_04.name = "E3D V6 0.4mm Brass";
    e3d_brass_04.manufacturer = "E3D";
    e3d_brass_04.diameter = 0.4;
    e3d_brass_04.material = "brass";
    e3d_brass_04.max_temperature = 250.0;
    e3d_brass_04.max_volumetric_flow = 11.5;
    e3d_brass_04.thermal_conductivity = 1.0;
    e3d_brass_04.wear_resistance = 1.0;
    e3d_brass_04.compatible_materials = {"PLA", "PETG", "ABS", "TPU"};
    e3d_brass_04.pressure_factor = 1.0;
    e3d_brass_04.oozing_tendency = 0.6;
    e3d_brass_04.price_usd = 8.50;
    
    NozzleSpec e3d_steel_04;
    e3d_steel_04.name = "E3D V6 0.4mm Hardened Steel";
    e3d_steel_04.manufacturer = "E3D";
    e3d_steel_04.diameter = 0.4;
    e3d_steel_04.material = "steel";
    e3d_steel_04.coating = "TiAlN";
    e3d_steel_04.max_temperature = 300.0;
    e3d_steel_04.max_volumetric_flow = 10.0; // Lower than brass
    e3d_steel_04.thermal_conductivity = 0.4; // Lower thermal conductivity
    e3d_steel_04.wear_resistance = 10.0; // Much higher wear resistance
    e3d_steel_04.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "PC", "CARBON_FIBER"};
    e3d_steel_04.abrasive_safe = {"CARBON_FIBER", "GLASS_FIBER", "METAL_FILLED"};
    e3d_steel_04.carbon_fiber_safe = true;
    e3d_steel_04.glass_fiber_safe = true;
    e3d_steel_04.metal_safe = true;
    e3d_steel_04.pressure_factor = 0.9;
    e3d_steel_04.oozing_tendency = 0.4;
    e3d_steel_04.price_usd = 35.00;
    
    NozzleSpec e3d_ruby_04;
    e3d_ruby_04.name = "E3D V6 0.4mm Ruby";
    e3d_ruby_04.manufacturer = "E3D";
    e3d_ruby_04.diameter = 0.4;
    e3d_ruby_04.material = "ruby";
    e3d_ruby_04.max_temperature = 300.0;
    e3d_ruby_04.max_volumetric_flow = 12.0;
    e3d_ruby_04.thermal_conductivity = 0.8;
    e3d_ruby_04.wear_resistance = 50.0; // Extremely high wear resistance
    e3d_ruby_04.compatible_materials = {"PLA", "PETG", "ABS", "ASA", "PC", "PEEK"};
    e3d_ruby_04.abrasive_safe = {"CARBON_FIBER", "GLASS_FIBER", "METAL_FILLED", "CERAMIC"};
    e3d_ruby_04.carbon_fiber_safe = true;
    e3d_ruby_04.glass_fiber_safe = true;
    e3d_ruby_04.metal_safe = true;
    e3d_ruby_04.pressure_factor = 1.1;
    e3d_ruby_04.oozing_tendency = 0.3;
    e3d_ruby_04.price_usd = 120.00;
    e3d_ruby_04.availability = "specialty";
    
    oem_nozzles_ = {e3d_brass_04, e3d_steel_04, e3d_ruby_04};
    
    utils::Logger::instance().info("Initialized " + std::to_string(oem_nozzles_.size()) + " OEM nozzle specifications");
}

// Placeholder implementations for remaining methods
std::vector<HotendSpec> ExtruderDatabase::load_hotend_database() {
    return std::vector<HotendSpec>();
}

std::vector<ExtruderSpec> ExtruderDatabase::load_extruder_database() {
    return std::vector<ExtruderSpec>();
}

std::vector<ToolheadProfile> ExtruderDatabase::load_toolhead_database() {
    return std::vector<ToolheadProfile>();
}

HotendSpec ExtruderDatabase::get_hotend_by_name(const std::string& name) {
    return HotendSpec();
}

ExtruderSpec ExtruderDatabase::get_extruder_by_name(const std::string& name) {
    return ExtruderSpec();
}

ToolheadProfile ExtruderDatabase::get_toolhead_by_printer(const std::string& printer_model) {
    return ToolheadProfile();
}

bool ExtruderDatabase::check_nozzle_hotend_compatibility(const NozzleSpec& nozzle, const HotendSpec& hotend) {
    return true;
}

bool ExtruderDatabase::check_hotend_extruder_compatibility(const HotendSpec& hotend, const ExtruderSpec& extruder) {
    return true;
}

double ExtruderDatabase::calculate_max_volumetric_flow(const NozzleSpec& nozzle, const HotendSpec& hotend, const std::string& material) {
    return nozzle.max_volumetric_flow;
}

bool ExtruderDatabase::submit_custom_hotend(const HotendSpec& hotend, bool requires_approval) {
    return true;
}

bool ExtruderDatabase::submit_custom_extruder(const ExtruderSpec& extruder, bool requires_approval) {
    return true;
}

bool ExtruderDatabase::approve_custom_component(const std::string& type, const std::string& name) {
    return true;
}

bool ExtruderDatabase::reject_custom_component(const std::string& type, const std::string& name, const std::string& reason) {
    return true;
}

std::vector<std::string> ExtruderDatabase::get_pending_approvals(const std::string& type) {
    return std::vector<std::string>();
}

bool ExtruderDatabase::validate_hotend_spec(const HotendSpec& spec, std::string& error_message) {
    return true;
}

bool ExtruderDatabase::validate_extruder_spec(const ExtruderSpec& spec, std::string& error_message) {
    return true;
}

void ExtruderDatabase::initialize_oem_databases() {
    initialize_nozzle_database();
}

void ExtruderDatabase::initialize_hotend_database() {
    // Implementation would go here
}

void ExtruderDatabase::initialize_extruder_database() {
    // Implementation would go here
}

std::string ExtruderDatabase::get_database_path(const std::string& component_type) {
    return "config/" + component_type + "_database.json";
}

} // namespace turbo_snail::config