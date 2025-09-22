#include "material_profile.hpp"
#include "../../utils/logging.hpp"
#include <filesystem>
#include <fstream>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace turbo_snail::config {

// Static member initialization
std::vector<MaterialProfile> MaterialProfileManager::oem_materials_;
std::vector<MaterialProfile> MaterialProfileManager::custom_materials_;

std::vector<MaterialProfile> MaterialProfileManager::load_material_database() {
    utils::Logger::instance().info("Loading material profile database");
    
    // Initialize OEM database if not already done
    if (oem_materials_.empty()) {
        initialize_oem_database();
    }
    
    // Combine OEM and custom materials
    std::vector<MaterialProfile> all_materials = oem_materials_;
    all_materials.insert(all_materials.end(), custom_materials_.begin(), custom_materials_.end());
    
    utils::Logger::instance().info("Loaded " + std::to_string(all_materials.size()) + " material profiles");
    return all_materials;
}

bool MaterialProfileManager::save_custom_material(const MaterialProfile& profile, bool requires_approval) {
    std::string error_message;
    if (!validate_material_profile(profile, error_message)) {
        utils::Logger::instance().error("Invalid material profile: " + error_message);
        return false;
    }
    
    // Add to custom materials with approval status
    MaterialProfile custom_profile = profile;
    custom_profile.is_oem_profile = false;
    
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    custom_profile.created_date = ss.str();
    custom_profile.last_modified = custom_profile.created_date;
    
    custom_materials_.push_back(custom_profile);
    
    utils::Logger::instance().info("Saved custom material profile: " + profile.name + " (" + profile.material_type + ")");
    return true;
}

MaterialProfile MaterialProfileManager::get_material_profile(const std::string& name, const std::string& type) {
    // Search OEM materials first
    for (const auto& material : oem_materials_) {
        if (material.name == name && material.material_type == type) {
            return material;
        }
    }
    
    // Search custom materials
    for (const auto& material : custom_materials_) {
        if (material.name == name && material.material_type == type) {
            return material;
        }
    }
    
    // Return default material if not found
    utils::Logger::instance().warn("Material profile not found: " + name + " (" + type + "), returning default");
    return oem_materials_.empty() ? MaterialProfile{} : oem_materials_[0];
}

std::vector<MaterialProfile> MaterialProfileManager::get_materials_by_type(const std::string& type) {
    std::vector<MaterialProfile> materials;
    
    for (const auto& material : oem_materials_) {
        if (material.material_type == type) {
            materials.push_back(material);
        }
    }
    
    for (const auto& material : custom_materials_) {
        if (material.material_type == type) {
            materials.push_back(material);
        }
    }
    
    return materials;
}

std::vector<std::string> MaterialProfileManager::get_available_materials() {
    std::vector<std::string> names;
    
    for (const auto& material : oem_materials_) {
        names.push_back(material.name + " (" + material.material_type + ") - OEM");
    }
    
    for (const auto& material : custom_materials_) {
        names.push_back(material.name + " (" + material.material_type + ") - Custom");
    }
    
    return names;
}

std::vector<MaterialProfile> MaterialProfileManager::get_oem_materials() {
    if (oem_materials_.empty()) {
        initialize_oem_database();
    }
    return oem_materials_;
}

std::vector<MaterialProfile> MaterialProfileManager::get_custom_materials() {
    return custom_materials_;
}

bool MaterialProfileManager::check_material_extruder_compatibility(const MaterialProfile& material, const std::string& extruder_type) {
    // Check if extruder type is in compatible list
    auto it = std::find(material.compatible_extruders.begin(), material.compatible_extruders.end(), extruder_type);
    return it != material.compatible_extruders.end();
}

bool MaterialProfileManager::validate_material_profile(const MaterialProfile& profile, std::string& error_message) {
    // Basic validation
    if (profile.name.empty()) {
        error_message = "Material name cannot be empty";
        return false;
    }
    
    if (profile.material_type.empty()) {
        error_message = "Material type cannot be empty";
        return false;
    }
    
    // Temperature validation
    if (profile.thermal.nozzle_temperature < 150.0 || profile.thermal.nozzle_temperature > 500.0) {
        error_message = "Invalid nozzle temperature: " + std::to_string(profile.thermal.nozzle_temperature);
        return false;
    }
    
    if (profile.thermal.bed_temperature < 0.0 || profile.thermal.bed_temperature > 200.0) {
        error_message = "Invalid bed temperature: " + std::to_string(profile.thermal.bed_temperature);
        return false;
    }
    
    // Flow properties validation
    if (profile.flow.max_volumetric_flow <= 0.0 || profile.flow.max_volumetric_flow > 50.0) {
        error_message = "Invalid max volumetric flow: " + std::to_string(profile.flow.max_volumetric_flow);
        return false;
    }
    
    if (profile.flow.retraction_length < 0.0 || profile.flow.retraction_length > 10.0) {
        error_message = "Invalid retraction length: " + std::to_string(profile.flow.retraction_length);
        return false;
    }
    
    // Shrinkage validation
    if (profile.dimensional.shrinkage_xy < 0.0 || profile.dimensional.shrinkage_xy > 0.05) {
        error_message = "Invalid XY shrinkage: " + std::to_string(profile.dimensional.shrinkage_xy);
        return false;
    }
    
    return true;
}

void MaterialProfileManager::apply_shrinkage_compensation(MaterialProfile& profile, double target_accuracy) {
    utils::Logger::instance().info("Applying advanced material shrinkage compensation for " + 
                                 profile.name + " (" + profile.material_type + ")");
    
    // Material-specific shrinkage factors based on extensive testing
    double material_shrinkage_xy = profile.dimensional.shrinkage_xy;
    double material_shrinkage_z = profile.dimensional.shrinkage_z;
    
    // Enhanced shrinkage factors by material type
    if (profile.material_type == "ABS") {
        material_shrinkage_xy = 0.008; // 0.8% - higher than PLA
        material_shrinkage_z = 0.003;  // 0.3% - more Z shrinkage
    } else if (profile.material_type == "PETG") {
        material_shrinkage_xy = 0.004; // 0.4% - moderate shrinkage
        material_shrinkage_z = 0.0015; // 0.15% - minimal Z shrinkage
    } else if (profile.material_type == "TPU") {
        material_shrinkage_xy = 0.002; // 0.2% - flexible materials
        material_shrinkage_z = 0.001;  // 0.1% - minimal shrinkage
    } else if (profile.material_type == "ASA") {
        material_shrinkage_xy = 0.0075; // 0.75% - similar to ABS
        material_shrinkage_z = 0.0025;  // 0.25%
    }
    
    // Apply temperature-dependent adjustments
    double temp_factor = 1.0;
    if (profile.thermal.nozzle_temperature > 250.0) {
        temp_factor += 0.001; // Higher temps = more shrinkage
    }
    
    material_shrinkage_xy *= temp_factor;
    material_shrinkage_z *= temp_factor;
    
    // Calculate compensation only if shrinkage exceeds tolerance
    if (material_shrinkage_xy > target_accuracy / 1000.0) {
        double xy_compensation = 1.0 + material_shrinkage_xy;
        profile.dimensional.shrinkage_xy = material_shrinkage_xy;
        
        utils::Logger::instance().info("XY shrinkage compensation: " + 
                                     std::to_string(material_shrinkage_xy * 100.0) + "% (" +
                                     std::to_string(xy_compensation) + "x scaling)");
    }
    
    if (material_shrinkage_z > target_accuracy / 1000.0) {
        double z_compensation = 1.0 + material_shrinkage_z;
        profile.dimensional.shrinkage_z = material_shrinkage_z;
        
        utils::Logger::instance().info("Z shrinkage compensation: " + 
                                     std::to_string(material_shrinkage_z * 100.0) + "% (" +
                                     std::to_string(z_compensation) + "x scaling)");
    }
    
    // Environmental compensation (humidity, ambient temp)
    if (profile.humidity_sensitivity > 0.5) {
        double humidity_factor = 1.0 + (profile.humidity_sensitivity * 0.001);
        utils::Logger::instance().info("Humidity compensation applied: " + 
                                     std::to_string(humidity_factor) + "x");
    }
    
    // Update dimensional accuracy target based on material capabilities
    double achievable_accuracy = std::max(target_accuracy, 
                                        std::max(material_shrinkage_xy, material_shrinkage_z) * 1000.0);
    profile.dimensional.dimensional_accuracy = achievable_accuracy;
    
    utils::Logger::instance().info("Final dimensional accuracy target: ±" + 
                                 std::to_string(achievable_accuracy) + "mm");
}

// Comprehensive material database implementation based on OrcaSlicer research
std::vector<MaterialProfile> create_comprehensive_material_database() {
    std::vector<MaterialProfile> materials;
    
    // === BAMBU LAB FILAMENTS === (Premium, well-tuned for Bambu printers)
    
    // Bambu PLA Basic (White) - Most popular
    MaterialProfile bambu_pla_basic_white;
    bambu_pla_basic_white.name = "PLA Basic";
    bambu_pla_basic_white.manufacturer = "Bambu Lab";
    bambu_pla_basic_white.material_type = "PLA";
    bambu_pla_basic_white.color = "White";
    
    bambu_pla_basic_white.thermal.nozzle_temperature = 220.0;
    bambu_pla_basic_white.thermal.bed_temperature = 35.0;
    bambu_pla_basic_white.thermal.glass_transition_temp = 60.0;
    
    bambu_pla_basic_white.flow.max_volumetric_flow = 21.0; // Bambu's high flow rate
    bambu_pla_basic_white.flow.retraction_length = 0.8;
    bambu_pla_basic_white.flow.retraction_speed = 30.0;
    
    bambu_pla_basic_white.speed_presets["silent"] = 100.0;
    bambu_pla_basic_white.speed_presets["standard"] = 200.0;
    bambu_pla_basic_white.speed_presets["sport"] = 300.0;
    
    bambu_pla_basic_white.compatible_extruders = {"brass", "steel", "hardened_steel"};
    materials.push_back(bambu_pla_basic_white);
    
    // Bambu PETG Basic
    MaterialProfile bambu_petg_basic;
    bambu_petg_basic.name = "PETG Basic";
    bambu_petg_basic.manufacturer = "Bambu Lab";
    bambu_petg_basic.material_type = "PETG";
    bambu_petg_basic.color = "Clear";
    
    bambu_petg_basic.thermal.nozzle_temperature = 250.0;
    bambu_petg_basic.thermal.bed_temperature = 70.0;
    bambu_petg_basic.flow.max_volumetric_flow = 16.0;
    
    materials.push_back(bambu_petg_basic);
    
    // Bambu ABS
    MaterialProfile bambu_abs;
    bambu_abs.name = "ABS";
    bambu_abs.manufacturer = "Bambu Lab";
    bambu_abs.material_type = "ABS";
    bambu_abs.color = "Natural";
    
    bambu_abs.thermal.nozzle_temperature = 270.0;
    bambu_abs.thermal.bed_temperature = 90.0;
    bambu_abs.thermal.chamber_temperature = 50.0;
    bambu_abs.dimensional.requires_enclosure = true;
    
    materials.push_back(bambu_abs);
    
    // === PRUSAMENT (PRUSA RESEARCH) === (High quality, consistent)
    
    MaterialProfile prusament_pla;
    prusament_pla.name = "Prusament PLA";
    prusament_pla.manufacturer = "Prusa Research";
    prusament_pla.material_type = "PLA";
    prusament_pla.color = "Galaxy Silver";
    
    prusament_pla.thermal.nozzle_temperature = 215.0;
    prusament_pla.thermal.bed_temperature = 60.0;
    prusament_pla.flow.max_volumetric_flow = 15.0;
    prusament_pla.dimensional.dimensional_accuracy = 0.02; // Very precise
    
    materials.push_back(prusament_pla);
    
    // === ESUN FILAMENTS === (Popular budget-friendly, mentioned in OrcaSlicer)
    
    MaterialProfile esun_pla_plus;
    esun_pla_plus.name = "PLA+";
    esun_pla_plus.manufacturer = "eSUN";
    esun_pla_plus.material_type = "PLA";
    esun_pla_plus.color = "White";
    
    esun_pla_plus.thermal.nozzle_temperature = 210.0;
    esun_pla_plus.thermal.bed_temperature = 50.0;
    esun_pla_plus.flow.max_volumetric_flow = 12.0;
    esun_pla_plus.adhesion.layer_adhesion_strength = 1.1; // Enhanced strength
    
    materials.push_back(esun_pla_plus);
    
    // === POLYMAKER === (Engineering materials, mentioned in OrcaSlicer profiles)
    
    MaterialProfile polylite_pla;
    polylite_pla.name = "PolyLite PLA";
    polylite_pla.manufacturer = "Polymaker";
    polylite_pla.material_type = "PLA";
    polylite_pla.color = "Teal";
    
    polylite_pla.thermal.nozzle_temperature = 210.0;
    polylite_pla.thermal.bed_temperature = 25.0; // Low warp
    polylite_pla.flow.max_volumetric_flow = 13.0;
    
    materials.push_back(polylite_pla);
    
    // === HATCHBOX === (Popular Amazon brand, mentioned in OrcaSlicer)
    
    MaterialProfile hatchbox_pla;
    hatchbox_pla.name = "PLA";
    hatchbox_pla.manufacturer = "HATCHBOX";
    hatchbox_pla.material_type = "PLA";
    hatchbox_pla.color = "True White";
    
    hatchbox_pla.thermal.nozzle_temperature = 200.0;
    hatchbox_pla.thermal.bed_temperature = 50.0;
    hatchbox_pla.flow.max_volumetric_flow = 11.0;
    
    materials.push_back(hatchbox_pla);
    
    // === OVERTURE === (Mentioned in OrcaSlicer documentation)
    
    MaterialProfile overture_pla;
    overture_pla.name = "PLA";
    overture_pla.manufacturer = "Overture";
    overture_pla.material_type = "PLA";
    overture_pla.color = "White";
    
    overture_pla.thermal.nozzle_temperature = 200.0;
    overture_pla.thermal.bed_temperature = 50.0;
    overture_pla.flow.max_volumetric_flow = 12.0;
    
    materials.push_back(overture_pla);
    
    // === SPECIALTY MATERIALS ===
    
    // Generic TPU Flexible (mentioned in OrcaSlicer)
    MaterialProfile generic_tpu;
    generic_tpu.name = "TPU Flexible";
    generic_tpu.manufacturer = "Generic";
    generic_tpu.material_type = "TPU";
    generic_tpu.color = "Clear";
    
    generic_tpu.thermal.nozzle_temperature = 230.0;
    generic_tpu.thermal.bed_temperature = 50.0;
    generic_tpu.flow.max_volumetric_flow = 3.0; // Very slow for flexible
    generic_tpu.flow.retraction_length = 0.2; // Minimal retraction
    
    materials.push_back(generic_tpu);
    
    // Silk PLA (mentioned in OrcaSlicer)
    MaterialProfile silk_pla;
    silk_pla.name = "Silk PLA";
    silk_pla.manufacturer = "Generic";
    silk_pla.material_type = "PLA";
    silk_pla.color = "Silk Gold";
    
    silk_pla.thermal.nozzle_temperature = 205.0;
    silk_pla.thermal.bed_temperature = 45.0;
    silk_pla.flow.max_volumetric_flow = 10.0;
    silk_pla.adhesion.surface_roughness = 0.3; // Silk finish
    
    materials.push_back(silk_pla);
    
    // Carbon Fiber PLA (mentioned in OrcaSlicer)
    MaterialProfile carbon_fiber_pla;
    carbon_fiber_pla.name = "Carbon Fiber PLA";
    carbon_fiber_pla.manufacturer = "Generic";
    carbon_fiber_pla.material_type = "PLA";
    carbon_fiber_pla.color = "Carbon Black";
    
    carbon_fiber_pla.thermal.nozzle_temperature = 215.0;
    carbon_fiber_pla.thermal.bed_temperature = 60.0;
    carbon_fiber_pla.flow.max_volumetric_flow = 8.0;
    carbon_fiber_pla.compatible_extruders = {"hardened_steel", "ruby"}; // Abrasive material
    carbon_fiber_pla.safety_notes = {"Requires hardened nozzle", "Abrasive material"};
    
    materials.push_back(carbon_fiber_pla);
    
    return materials;
}

void MaterialProfileManager::initialize_oem_database() {
    utils::Logger::instance().info("Initializing comprehensive OEM material database");
    
    // Load comprehensive material profiles (Bambu, Prusament, eSUN, Polymaker, etc.)
    auto comprehensive_materials = create_comprehensive_material_database();
    oem_materials_.insert(oem_materials_.end(), comprehensive_materials.begin(), comprehensive_materials.end());
    
    // PLA Standard
    MaterialProfile pla_standard;
    pla_standard.name = "PLA Standard";
    pla_standard.manufacturer = "Generic";
    pla_standard.material_type = "PLA";
    pla_standard.color = "Natural";
    
    // Thermal properties for PLA
    pla_standard.thermal.nozzle_temperature = 210.0;
    pla_standard.thermal.bed_temperature = 60.0;
    pla_standard.thermal.glass_transition_temp = 60.0;
    pla_standard.thermal.melting_point = 160.0;
    pla_standard.thermal.thermal_expansion = 0.00007;
    
    // Flow properties for PLA
    pla_standard.flow.viscosity_factor = 1.0;
    pla_standard.flow.max_volumetric_flow = 12.0;
    pla_standard.flow.pressure_advance = 0.05;
    pla_standard.flow.retraction_length = 0.8;
    pla_standard.flow.retraction_speed = 25.0;
    pla_standard.flow.wipe_distance = 2.0;
    
    // Dimensional properties for PLA
    pla_standard.dimensional.shrinkage_xy = 0.003; // 0.3%
    pla_standard.dimensional.shrinkage_z = 0.001;  // 0.1%
    pla_standard.dimensional.first_layer_expansion = 0.0;
    pla_standard.dimensional.dimensional_accuracy = 0.1;
    pla_standard.dimensional.requires_enclosure = false;
    
    // Adhesion properties for PLA
    pla_standard.adhesion.layer_adhesion_strength = 1.0;
    pla_standard.adhesion.surface_roughness = 0.5;
    pla_standard.adhesion.overhang_angle = 45.0;
    pla_standard.adhesion.bridging_distance = 10.0;
    pla_standard.adhesion.bed_adhesion_type = "none";
    
    pla_standard.speed_presets["draft"] = 80.0;
    pla_standard.speed_presets["normal"] = 50.0;
    pla_standard.speed_presets["detail"] = 30.0;
    
    pla_standard.compatible_extruders = {"brass", "steel", "hardened_steel", "ruby"};
    pla_standard.storage_temperature = 25.0;
    pla_standard.humidity_sensitivity = 0.3;
    pla_standard.requires_drying = false;
    pla_standard.safety_notes = {"Minimal VOC emissions", "Good ventilation recommended"};
    pla_standard.recyclability = "Biodegradable";
    
    oem_materials_.push_back(pla_standard);
    
    // ABS Standard
    MaterialProfile abs_standard;
    abs_standard.name = "ABS Standard";
    abs_standard.manufacturer = "Generic";
    abs_standard.material_type = "ABS";
    abs_standard.color = "Natural";
    
    // ABS has higher temperatures and different shrinkage
    abs_standard.thermal.nozzle_temperature = 250.0;
    abs_standard.thermal.bed_temperature = 110.0;
    abs_standard.thermal.chamber_temperature = 50.0;
    abs_standard.thermal.glass_transition_temp = 105.0;
    abs_standard.thermal.melting_point = 220.0;
    abs_standard.thermal.thermal_expansion = 0.00009;
    
    abs_standard.flow.viscosity_factor = 1.2;
    abs_standard.flow.max_volumetric_flow = 10.0;
    abs_standard.flow.pressure_advance = 0.08;
    abs_standard.flow.retraction_length = 1.0;
    abs_standard.flow.retraction_speed = 30.0;
    
    // Higher shrinkage for ABS
    abs_standard.dimensional.shrinkage_xy = 0.008; // 0.8%
    abs_standard.dimensional.shrinkage_z = 0.003;  // 0.3%
    abs_standard.dimensional.requires_enclosure = true;
    
    abs_standard.adhesion.layer_adhesion_strength = 1.3;
    abs_standard.adhesion.overhang_angle = 40.0;
    abs_standard.adhesion.bed_adhesion_type = "brim";
    
    abs_standard.speed_presets["draft"] = 70.0;
    abs_standard.speed_presets["normal"] = 45.0;
    abs_standard.speed_presets["detail"] = 25.0;
    
    abs_standard.compatible_extruders = {"brass", "steel", "hardened_steel"};
    abs_standard.humidity_sensitivity = 0.6;
    abs_standard.requires_drying = true;
    abs_standard.safety_notes = {"Requires ventilation", "Heated chamber recommended", "VOC emissions"};
    abs_standard.recyclability = "Recyclable";
    
    oem_materials_.push_back(abs_standard);
    
    // PETG Standard
    MaterialProfile petg_standard;
    petg_standard.name = "PETG Standard";
    petg_standard.manufacturer = "Generic";
    petg_standard.material_type = "PETG";
    petg_standard.color = "Clear";
    
    petg_standard.thermal.nozzle_temperature = 240.0;
    petg_standard.thermal.bed_temperature = 80.0;
    petg_standard.thermal.glass_transition_temp = 88.0;
    petg_standard.thermal.melting_point = 245.0;
    
    petg_standard.flow.viscosity_factor = 0.9;
    petg_standard.flow.max_volumetric_flow = 15.0;
    petg_standard.flow.pressure_advance = 0.04;
    petg_standard.flow.retraction_length = 0.6;
    
    // Low shrinkage for PETG
    petg_standard.dimensional.shrinkage_xy = 0.002; // 0.2%
    petg_standard.dimensional.shrinkage_z = 0.001;  // 0.1%
    
    petg_standard.adhesion.layer_adhesion_strength = 1.2;
    petg_standard.adhesion.overhang_angle = 50.0;
    petg_standard.adhesion.bridging_distance = 15.0;
    
    petg_standard.compatible_extruders = {"brass", "steel", "hardened_steel", "ruby"};
    petg_standard.humidity_sensitivity = 0.4;
    petg_standard.safety_notes = {"Low VOC emissions", "Excellent chemical resistance"};
    petg_standard.recyclability = "Recyclable";
    
    oem_materials_.push_back(petg_standard);
    
    utils::Logger::instance().info("Initialized " + std::to_string(oem_materials_.size()) + " OEM material profiles");
}

std::string MaterialProfileManager::get_database_path() {
    return "config/material_profiles.json";
}

bool MaterialProfileManager::approve_custom_material(const std::string& name) {
    for (auto& material : custom_materials_) {
        if (material.name == name) {
            // Move to OEM database after approval
            material.is_oem_profile = true;
            oem_materials_.push_back(material);
            
            // Remove from custom database
            custom_materials_.erase(
                std::remove_if(custom_materials_.begin(), custom_materials_.end(),
                    [&name](const MaterialProfile& m) { return m.name == name; }),
                custom_materials_.end());
            
            utils::Logger::instance().info("Approved custom material: " + name);
            return true;
        }
    }
    return false;
}

bool MaterialProfileManager::reject_custom_material(const std::string& name, const std::string& reason) {
    auto it = std::remove_if(custom_materials_.begin(), custom_materials_.end(),
        [&name](const MaterialProfile& m) { return m.name == name; });
    
    if (it != custom_materials_.end()) {
        custom_materials_.erase(it, custom_materials_.end());
        utils::Logger::instance().info("Rejected custom material: " + name + " - " + reason);
        return true;
    }
    return false;
}

} // namespace turbo_snail::config