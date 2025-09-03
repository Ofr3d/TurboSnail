#include "build_plate_manager.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <algorithm>

namespace mako::printer {

BuildPlateManager::BuildPlateManager() {
    utils::Logger::instance().info("Initializing Build Plate Manager");
    initialize_default_profiles();
    load_profiles_from_file();
    load_oem_profiles();
}

bool BuildPlateManager::create_build_plate_profile(const BuildPlateProfile& profile) {
    std::string error_message;
    if (!validate_profile(profile, error_message)) {
        utils::Logger::instance().error("Invalid build plate profile: " + error_message);
        return false;
    }
    
    std::string profile_id = profile.id.empty() ? generate_profile_id(profile.name) : profile.id;
    
    auto profile_copy = std::make_shared<BuildPlateProfile>(profile);
    profile_copy->id = profile_id;
    profile_copy->created = std::chrono::system_clock::now();
    
    profiles_[profile_id] = profile_copy;
    
    utils::Logger::instance().info("Created build plate profile: " + profile.name + " (ID: " + profile_id + ")");
    save_profiles_to_file();
    
    return true;
}

bool BuildPlateManager::set_active_build_plate(const std::string& profile_id) {
    auto it = profiles_.find(profile_id);
    if (it == profiles_.end()) {
        utils::Logger::instance().error("Build plate profile not found: " + profile_id);
        return false;
    }
    
    active_profile_id_ = profile_id;
    it->second->last_used = std::chrono::system_clock::now();
    
    utils::Logger::instance().info("Active build plate set to: " + it->second->name);
    save_profiles_to_file();
    
    return true;
}

SensorOffsetCalculation BuildPlateManager::calculate_z_offset(
    const std::string& profile_id,
    const std::string& sensor_type,
    double sensor_reading_z,
    double additional_user_offset) {
    
    SensorOffsetCalculation calc;
    calc.bed_leveling_sensor_z = sensor_reading_z;
    calc.user_manual_offset = additional_user_offset;
    calc.calculation_method = sensor_type;
    
    auto profile = get_build_plate_profile(profile_id);
    if (!profile) {
        calc.calculation_valid = false;
        calc.error_message = "Build plate profile not found: " + profile_id;
        return calc;
    }
    
    calc.build_plate_thickness = profile->thickness_mm;
    calc.surface_material_thickness = profile->surface_thickness_mm;
    
    // Calculate base offset by subtracting plate thickness from sensor reading
    double base_offset = sensor_reading_z - profile->thickness_mm;
    
    // Apply sensor-specific calculations
    if (sensor_type == "eddy_current") {
        calc.calculated_z_offset = calculate_eddy_current_offset(*profile, sensor_reading_z);
        
        // For non-conductive surfaces on magnetic beds, add compensation
        if (!profile->eddy_current_compatible) {
            calc.magnetic_field_offset = profile->surface_thickness_mm;
            calc.calculated_z_offset += calc.magnetic_field_offset;
            utils::Logger::instance().info("Added magnetic field compensation: +" + 
                                         std::to_string(calc.magnetic_field_offset) + "mm");
        }
        
    } else if (sensor_type == "mechanical") {
        calc.calculated_z_offset = calculate_mechanical_probe_offset(*profile, sensor_reading_z);
        
    } else if (sensor_type == "capacitive") {
        calc.calculated_z_offset = calculate_capacitive_probe_offset(*profile, sensor_reading_z);
        
    } else {
        calc.calculation_valid = false;
        calc.error_message = "Unknown sensor type: " + sensor_type;
        return calc;
    }
    
    // Add user manual offset
    calc.calculated_z_offset += additional_user_offset;
    
    // Calculate real nozzle-to-surface distance
    calc.nozzle_to_surface_distance = calc.calculated_z_offset;
    
    utils::Logger::instance().info("Z-offset calculated: " + std::to_string(calc.calculated_z_offset) + "mm");
    utils::Logger::instance().info("  Sensor reading: " + std::to_string(sensor_reading_z) + "mm");
    utils::Logger::instance().info("  Plate thickness: " + std::to_string(profile->thickness_mm) + "mm");
    utils::Logger::instance().info("  Surface thickness: " + std::to_string(profile->surface_thickness_mm) + "mm");
    utils::Logger::instance().info("  User offset: " + std::to_string(additional_user_offset) + "mm");
    
    return calc;
}

BuildPlateManager::QuickSwapSession BuildPlateManager::initiate_quick_swap(const std::string& new_plate_id) {
    QuickSwapSession session;
    session.previous_plate_id = active_profile_id_;
    session.new_plate_id = new_plate_id;
    
    auto old_profile = get_active_build_plate();
    auto new_profile = get_build_plate_profile(new_plate_id);
    
    if (!old_profile || !new_profile) {
        utils::Logger::instance().error("Invalid profiles for quick swap");
        return session;
    }
    
    // Calculate offset differences
    double thickness_diff = new_profile->thickness_mm - old_profile->thickness_mm;
    double surface_diff = new_profile->surface_thickness_mm - old_profile->surface_thickness_mm;
    
    session.offset_adjustment.calculated_z_offset = thickness_diff + surface_diff;
    
    // Determine if re-leveling is needed
    session.requires_releveling = (std::abs(thickness_diff) > 0.1) || 
                                  (old_profile->surface_material != new_profile->surface_material);
    
    // Generate setup instructions
    session.setup_instructions.push_back("1. Heat bed to safe temperature (40-50°C)");
    session.setup_instructions.push_back("2. Remove current build plate: " + old_profile->name);
    session.setup_instructions.push_back("3. Clean magnetic surface if needed");
    session.setup_instructions.push_back("4. Install new build plate: " + new_profile->name);
    session.setup_instructions.push_back("5. Ensure plate is properly seated and flat");
    
    if (session.requires_releveling) {
        session.setup_instructions.push_back("6. Re-run bed leveling (thickness difference: " + 
                                           std::to_string(thickness_diff) + "mm)");
    } else {
        session.setup_instructions.push_back("6. Apply Z-offset adjustment: " + 
                                           std::to_string(session.offset_adjustment.calculated_z_offset) + "mm");
    }
    
    utils::Logger::instance().info("Quick swap session initiated: " + old_profile->name + " -> " + new_profile->name);
    
    return session;
}

double BuildPlateManager::calculate_thermal_expansion_offset(
    const std::string& profile_id,
    double current_bed_temperature,
    double ambient_temperature) {
    
    auto profile = get_build_plate_profile(profile_id);
    if (!profile) {
        utils::Logger::instance().error("Profile not found for thermal expansion calculation");
        return 0.0;
    }
    
    double temperature_delta = current_bed_temperature - ambient_temperature;
    double expansion_coefficient = profile->thermal_expansion_coeff;
    
    // Calculate thermal expansion in Z direction (thickness change)
    double thickness_expansion = profile->thickness_mm * expansion_coefficient * temperature_delta;
    
    // For most bed materials, expansion raises the surface slightly
    double thermal_offset = thickness_expansion;
    
    utils::Logger::instance().debug("Thermal expansion offset: " + std::to_string(thermal_offset) + "mm" +
                                   " (ΔT: " + std::to_string(temperature_delta) + "°C)");
    
    return thermal_offset;
}

void BuildPlateManager::initialize_default_profiles() {
    utils::Logger::instance().info("Creating default build plate profiles");
    
    // Standard PEI magnetic sheet (most common)
    {
        BuildPlateProfile pei_magnetic;
        pei_magnetic.name = "PEI Magnetic Sheet";
        pei_magnetic.id = "pei_magnetic_standard";
        pei_magnetic.width_mm = 220.0;
        pei_magnetic.height_mm = 220.0;
        pei_magnetic.thickness_mm = 3.2; // 3mm base + 0.2mm PEI
        pei_magnetic.surface_material = BuildSurfaceMaterial::MAGNETIC_PEI;
        pei_magnetic.surface_thickness_mm = 0.2;
        pei_magnetic.is_magnetic = true;
        pei_magnetic.is_removable = true;
        pei_magnetic.eddy_current_compatible = false; // PEI is non-conductive
        pei_magnetic.max_temperature = 120.0;
        pei_magnetic.thermal_expansion_coeff = 0.000055; // PEI expansion coefficient
        pei_magnetic.color_rgb = {0.2f, 0.2f, 0.2f}; // Dark gray
        
        profiles_[pei_magnetic.id] = std::make_shared<BuildPlateProfile>(pei_magnetic);
    }
    
    // Glass bed
    {
        BuildPlateProfile glass_bed;
        glass_bed.name = "Borosilicate Glass";
        glass_bed.id = "glass_borosilicate";
        glass_bed.width_mm = 220.0;
        glass_bed.height_mm = 220.0;
        glass_bed.thickness_mm = 4.0;
        glass_bed.surface_material = BuildSurfaceMaterial::GLASS;
        glass_bed.surface_thickness_mm = 4.0; // Entire thickness is glass
        glass_bed.is_magnetic = false;
        glass_bed.is_removable = true;
        glass_bed.eddy_current_compatible = false; // Glass is non-conductive
        glass_bed.mechanical_probe_compatible = true;
        glass_bed.max_temperature = 200.0;
        glass_bed.thermal_expansion_coeff = 0.0000033; // Very low expansion
        glass_bed.color_rgb = {0.9f, 0.9f, 0.95f}; // Light blue tint
        glass_bed.glossiness = 0.8; // Very glossy
        
        profiles_[glass_bed.id] = std::make_shared<BuildPlateProfile>(glass_bed);
    }
    
    // Spring steel sheet
    {
        BuildPlateProfile spring_steel;
        spring_steel.name = "Spring Steel Sheet";
        spring_steel.id = "spring_steel_standard";
        spring_steel.width_mm = 220.0;
        spring_steel.height_mm = 220.0;
        spring_steel.thickness_mm = 0.5; // Thin flexible steel
        spring_steel.surface_material = BuildSurfaceMaterial::SPRING_STEEL;
        spring_steel.surface_thickness_mm = 0.5;
        spring_steel.is_magnetic = true;
        spring_steel.is_removable = true;
        spring_steel.eddy_current_compatible = true; // Steel is conductive
        spring_steel.max_temperature = 150.0;
        spring_steel.thermal_expansion_coeff = 0.000012; // Steel expansion
        spring_steel.color_rgb = {0.7f, 0.7f, 0.8f}; // Metallic gray
        spring_steel.glossiness = 0.6; // Semi-glossy
        
        profiles_[spring_steel.id] = std::make_shared<BuildPlateProfile>(spring_steel);
    }
    
    utils::Logger::instance().info("Created " + std::to_string(profiles_.size()) + " default build plate profiles");
}

double BuildPlateManager::calculate_eddy_current_offset(const BuildPlateProfile& profile, double sensor_reading) {
    // Eddy current sensors detect conductive materials
    // For non-conductive surfaces, the sensor "sees through" to the magnetic base
    
    if (profile.eddy_current_compatible) {
        // Conductive surface - direct measurement
        return sensor_reading - profile.thickness_mm;
    } else {
        // Non-conductive surface - sensor detects magnetic base underneath
        // Need to add surface thickness to get to actual print surface
        return sensor_reading - profile.thickness_mm + profile.surface_thickness_mm;
    }
}

double BuildPlateManager::calculate_mechanical_probe_offset(const BuildPlateProfile& profile, double sensor_reading) {
    // Mechanical probes physically touch the surface
    // Direct measurement of actual print surface
    return sensor_reading - profile.thickness_mm;
}

double BuildPlateManager::calculate_capacitive_probe_offset(const BuildPlateProfile& profile, double sensor_reading) {
    // Capacitive probes detect dielectric materials
    // Accuracy depends on surface material properties
    double material_factor = 1.0;
    
    switch (profile.surface_material) {
        case BuildSurfaceMaterial::GLASS:
            material_factor = 0.95; // Glass has different dielectric properties
            break;
        case BuildSurfaceMaterial::PEI_SHEET:
        case BuildSurfaceMaterial::MAGNETIC_PEI:
            material_factor = 1.02; // PEI slight compensation
            break;
        default:
            material_factor = 1.0;
            break;
    }
    
    return (sensor_reading - profile.thickness_mm) * material_factor;
}

std::string BuildPlateManager::generate_profile_id(const std::string& name) {
    // Create URL-safe ID from name
    std::string id = name;
    std::transform(id.begin(), id.end(), id.begin(), ::tolower);
    std::replace_if(id.begin(), id.end(), [](char c) { return !std::isalnum(c); }, '_');
    
    // Add timestamp to ensure uniqueness
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    id += "_" + std::to_string(time_t);
    
    return id;
}

bool BuildPlateManager::validate_profile(const BuildPlateProfile& profile, std::string& error_message) {
    if (profile.name.empty()) {
        error_message = "Profile name cannot be empty";
        return false;
    }
    
    if (profile.width_mm <= 0 || profile.height_mm <= 0) {
        error_message = "Invalid dimensions: width and height must be positive";
        return false;
    }
    
    if (profile.thickness_mm <= 0) {
        error_message = "Invalid thickness: must be positive";
        return false;
    }
    
    if (profile.surface_thickness_mm < 0 || profile.surface_thickness_mm > profile.thickness_mm) {
        error_message = "Invalid surface thickness: must be between 0 and total thickness";
        return false;
    }
    
    if (profile.max_temperature < 0 || profile.max_temperature > 300) {
        error_message = "Invalid maximum temperature: must be between 0 and 300°C";
        return false;
    }
    
    return true;
}

bool BuildPlateManager::save_profiles_to_file() {
    // Basic implementation - in production would use proper serialization
    std::string file_path = get_profiles_file_path();
    std::ofstream file(file_path);
    
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot save build plate profiles to: " + file_path);
        return false;
    }
    
    file << "# MakoSlicer Build Plate Profiles\\n";
    file << "# Generated on " << std::chrono::system_clock::now().time_since_epoch().count() << "\\n\\n";
    
    for (const auto& [id, profile] : profiles_) {
        file << "[" << id << "]\\n";
        file << "name=" << profile->name << "\\n";
        file << "width=" << profile->width_mm << "\\n";
        file << "height=" << profile->height_mm << "\\n";
        file << "thickness=" << profile->thickness_mm << "\\n";
        file << "surface_thickness=" << profile->surface_thickness_mm << "\\n";
        file << "material=" << static_cast<int>(profile->surface_material) << "\\n";
        file << "removable=" << (profile->is_removable ? "1" : "0") << "\\n";
        file << "magnetic=" << (profile->is_magnetic ? "1" : "0") << "\\n";
        file << "max_temp=" << profile->max_temperature << "\\n";
        file << "\\n";
    }
    
    utils::Logger::instance().info("Saved " + std::to_string(profiles_.size()) + " build plate profiles");
    return true;
}

std::string BuildPlateManager::get_profiles_file_path() {
    // In production, this would use proper config directory
    return "build_plates.ini";
}

} // namespace mako::printer

// Utility functions implementation
namespace mako::printer::build_plate_utils {

std::string get_material_name(BuildSurfaceMaterial material) {
    switch (material) {
        case BuildSurfaceMaterial::GLASS: return "Borosilicate Glass";
        case BuildSurfaceMaterial::PEI_SHEET: return "PEI Sheet";
        case BuildSurfaceMaterial::MAGNETIC_PEI: return "Magnetic PEI";
        case BuildSurfaceMaterial::SPRING_STEEL: return "Spring Steel";
        case BuildSurfaceMaterial::BUILDTAK: return "BuildTak";
        case BuildSurfaceMaterial::GAROLITE_G10: return "Garolite G-10";
        case BuildSurfaceMaterial::ALUMINUM: return "Aluminum";
        case BuildSurfaceMaterial::COPPER: return "Copper";
        case BuildSurfaceMaterial::CARBON_FIBER: return "Carbon Fiber";
        case BuildSurfaceMaterial::CUSTOM: return "Custom Material";
        default: return "Unknown";
    }
}

BuildPlateProfile recommend_plate_for_material(const std::string& print_material) {
    BuildPlateProfile recommended;
    
    if (print_material == "PLA") {
        // PLA works well on PEI and glass
        recommended = build_plate_utils::create_pei_magnetic_profile(220, 220);
        recommended.name = "Recommended for PLA";
    } else if (print_material == "ABS") {
        // ABS needs higher bed temperature and good adhesion
        recommended = build_plate_utils::create_pei_magnetic_profile(220, 220);
        recommended.max_temperature = 120.0;
        recommended.name = "Recommended for ABS";
    } else if (print_material == "PETG") {
        // PETG can stick too well to PEI, spring steel is better
        recommended = build_plate_utils::create_spring_steel_profile(220, 220);
        recommended.name = "Recommended for PETG";
    } else {
        // Default to versatile PEI magnetic
        recommended = build_plate_utils::create_pei_magnetic_profile(220, 220);
        recommended.name = "General Purpose";
    }
    
    return recommended;
}

BuildPlateProfile create_pei_magnetic_profile(double width, double height) {
    BuildPlateProfile profile;
    profile.name = "PEI Magnetic (" + std::to_string((int)width) + "x" + std::to_string((int)height) + ")";
    profile.width_mm = width;
    profile.height_mm = height;
    profile.thickness_mm = 3.2;
    profile.surface_material = BuildSurfaceMaterial::MAGNETIC_PEI;
    profile.surface_thickness_mm = 0.2;
    profile.is_magnetic = true;
    profile.is_removable = true;
    profile.eddy_current_compatible = false;
    profile.max_temperature = 120.0;
    profile.color_rgb = {0.2f, 0.2f, 0.2f};
    return profile;
}

bool is_material_compatible(BuildSurfaceMaterial plate_material, const std::string& print_material) {
    // Compatibility matrix for materials
    if (print_material == "PLA") {
        return true; // PLA works on everything
    } else if (print_material == "ABS") {
        return (plate_material != BuildSurfaceMaterial::GLASS); // ABS can warp glass
    } else if (print_material == "PETG") {
        return (plate_material != BuildSurfaceMaterial::PEI_SHEET && 
                plate_material != BuildSurfaceMaterial::MAGNETIC_PEI); // PETG sticks too well to PEI
    } else if (print_material == "TPU") {
        return (plate_material == BuildSurfaceMaterial::GLASS ||
                plate_material == BuildSurfaceMaterial::SPRING_STEEL); // Flexible materials need smooth surface
    }
    
    return true; // Default to compatible
}

} // namespace mako::printer::build_plate_utils