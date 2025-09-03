#include "build_plate_profile.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>

namespace turbo_snail::config {

std::vector<BuildPlateProfile> BuildPlateManager::oem_plates_;
std::vector<BuildPlateProfile> BuildPlateManager::custom_plates_;

std::vector<BuildPlateProfile> BuildPlateManager::load_build_plate_database() {
    if (oem_plates_.empty()) {
        initialize_oem_build_plates();
    }
    
    std::vector<BuildPlateProfile> all_plates = oem_plates_;
    all_plates.insert(all_plates.end(), custom_plates_.begin(), custom_plates_.end());
    
    utils::Logger::instance().info("Loaded " + std::to_string(all_plates.size()) + 
                                 " build plate profiles (" + std::to_string(oem_plates_.size()) + 
                                 " OEM, " + std::to_string(custom_plates_.size()) + " custom)");
    
    return all_plates;
}

BuildPlateProfile BuildPlateManager::get_build_plate_profile(const std::string& printer_model) {
    auto all_plates = load_build_plate_database();
    
    for (const auto& plate : all_plates) {
        if (plate.printer_model == printer_model || plate.name == printer_model) {
            utils::Logger::instance().info("Found build plate profile: " + plate.name);
            return plate;
        }
    }
    
    utils::Logger::instance().warn("Build plate profile not found for: " + printer_model + ", using generic");
    
    // Return generic profile as fallback
    BuildPlateProfile generic;
    generic.name = "Generic Build Plate";
    generic.printer_model = "Generic";
    generic.physical.width = 220.0;
    generic.physical.depth = 220.0;
    generic.physical.thickness = 3.0;
    
    return generic;
}

bool BuildPlateManager::save_custom_build_plate(const BuildPlateProfile& profile) {
    std::string error_message;
    if (!validate_build_plate_profile(profile, error_message)) {
        utils::Logger::instance().error("Invalid build plate profile: " + error_message);
        return false;
    }
    
    custom_plates_.push_back(profile);
    utils::Logger::instance().info("Saved custom build plate profile: " + profile.name);
    
    return true;
}

std::vector<BuildSurface> BuildPlateManager::get_compatible_surfaces(const BuildPlateProfile& plate) {
    return plate.available_surfaces;
}

BuildSurface BuildPlateManager::get_surface_by_name(const BuildPlateProfile& plate, 
                                                   const std::string& surface_name) {
    for (const auto& surface : plate.available_surfaces) {
        if (surface.name == surface_name) {
            return surface;
        }
    }
    
    // Return first surface as fallback
    if (!plate.available_surfaces.empty()) {
        utils::Logger::instance().warn("Surface '" + surface_name + "' not found, using default");
        return plate.available_surfaces[0];
    }
    
    // Create minimal fallback surface
    BuildSurface fallback;
    fallback.name = "Generic Surface";
    fallback.material = "PEI";
    fallback.thickness = 0.5;
    return fallback;
}

double BuildPlateManager::calculate_effective_z_position(const BuildPlateProfile& plate, 
                                                       const std::string& surface_name,
                                                       double nominal_z) {
    auto surface = get_surface_by_name(plate, surface_name);
    
    // Calculate total Z offset
    double total_offset = plate.physical.z_probe_offset + surface.z_offset;
    
    // Account for surface thickness difference from default
    double thickness_compensation = surface.thickness - 0.5; // 0.5mm default surface
    
    double effective_z = nominal_z + total_offset - thickness_compensation;
    
    utils::Logger::instance().debug("Z position calculation: nominal=" + std::to_string(nominal_z) +
                                  ", offset=" + std::to_string(total_offset) +
                                  ", thickness_comp=" + std::to_string(thickness_compensation) +
                                  ", effective=" + std::to_string(effective_z));
    
    return effective_z;
}

double BuildPlateManager::apply_custom_magnetic_offset(const BuildPlateProfile& plate,
                                                     const std::string& surface_name,
                                                     double custom_offset_mm) {
    // Apply user-defined Z-offset for custom magnetic surfaces
    auto surface = get_surface_by_name(plate, surface_name);
    
    if (!surface.is_magnetic) {
        utils::Logger::instance().warn("Surface '" + surface_name + "' is not magnetic, custom offset may not be accurate");
    }
    
    utils::Logger::instance().info("Applying custom magnetic surface offset: " + 
                                 std::to_string(custom_offset_mm) + "mm for " + surface_name);
    
    // Calculate total offset including base surface offset and custom adjustment
    double total_offset = surface.z_offset + custom_offset_mm;
    
    // Log the adjustment for user confirmation
    utils::Logger::instance().info("Total Z-offset for " + surface_name + ": " + 
                                 std::to_string(total_offset) + "mm (base: " + 
                                 std::to_string(surface.z_offset) + "mm + custom: " + 
                                 std::to_string(custom_offset_mm) + "mm)");
    
    return total_offset;
}

double BuildPlateManager::detect_magnetic_surface_offset(const BuildPlateProfile& plate,
                                                       const std::string& old_surface,
                                                       const std::string& new_surface) {
    // Automatic detection of Z-offset changes when switching magnetic surfaces
    auto old_surf = get_surface_by_name(plate, old_surface);
    auto new_surf = get_surface_by_name(plate, new_surface);
    
    if (!old_surf.is_magnetic || !new_surf.is_magnetic) {
        utils::Logger::instance().warn("One or both surfaces are not magnetic - offset detection may be inaccurate");
    }
    
    // Calculate thickness difference between surfaces
    double thickness_delta = new_surf.thickness - old_surf.thickness;
    
    // Account for any pre-configured surface offsets
    double offset_delta = new_surf.z_offset - old_surf.z_offset;
    
    // Total automatic adjustment
    double auto_adjustment = thickness_delta + offset_delta;
    
    utils::Logger::instance().info("Magnetic surface change detected:");
    utils::Logger::instance().info("  Old surface: " + old_surface + " (thickness: " + 
                                 std::to_string(old_surf.thickness) + "mm, offset: " + 
                                 std::to_string(old_surf.z_offset) + "mm)");
    utils::Logger::instance().info("  New surface: " + new_surface + " (thickness: " + 
                                 std::to_string(new_surf.thickness) + "mm, offset: " + 
                                 std::to_string(new_surf.z_offset) + "mm)");
    utils::Logger::instance().info("  Automatic Z adjustment: " + std::to_string(auto_adjustment) + "mm");
    
    // Special handling for eddy current sensors with non-conductive surfaces
    if (plate.leveling.probe_type == "eddy" && !new_surf.is_conductive) {
        double eddy_compensation = calculate_eddy_current_compensation(plate, new_surf);
        auto_adjustment += eddy_compensation;
        
        utils::Logger::instance().info("  Eddy current compensation: +" + 
                                     std::to_string(eddy_compensation) + "mm");
        utils::Logger::instance().info("  Total adjustment with eddy compensation: " + 
                                     std::to_string(auto_adjustment) + "mm");
    }
    
    return auto_adjustment;
}

double BuildPlateManager::calculate_eddy_current_compensation(const BuildPlateProfile& plate,
                                                            const BuildSurface& surface) {
    // Eddy current sensors detect conductive materials
    // Non-conductive surfaces need compensation based on their thickness
    
    if (surface.is_conductive) {
        return 0.0; // No compensation needed
    }
    
    // For non-conductive surfaces, the sensor detects the plate beneath
    // Compensation = surface thickness + small margin for sensor accuracy
    double compensation = surface.thickness + 0.05; // 0.05mm margin
    
    utils::Logger::instance().info("Eddy current compensation for " + surface.name + 
                                 ": " + std::to_string(compensation) + "mm");
    
    return compensation;
}

double BuildPlateManager::estimate_heating_time(const BuildPlateProfile& plate, 
                                              double target_temperature, 
                                              double ambient_temperature) {
    double temp_delta = target_temperature - ambient_temperature;
    
    if (temp_delta <= 0) {
        return 0.0; // Already at or above target
    }
    
    // Base heating time adjusted by thermal mass and temperature delta
    double base_time = plate.thermal.warm_up_time;
    double temp_factor = temp_delta / 60.0; // Normalize to 60°C delta
    double mass_factor = plate.thermal.thermal_mass;
    
    double estimated_time = base_time * temp_factor * mass_factor;
    
    utils::Logger::instance().info("Estimated heating time: " + std::to_string(estimated_time) + 
                                 "s (" + std::to_string(estimated_time / 60.0) + " minutes)");
    
    return estimated_time;
}

geometry::Point2D BuildPlateManager::calculate_thermal_expansion(const BuildPlateProfile& plate,
                                                               const geometry::Point2D& position,
                                                               double temperature) {
    // Thermal expansion coefficient for different plate materials
    double expansion_coeff = 0.000023; // Default aluminum coefficient per °C
    
    if (plate.physical.material == "steel") {
        expansion_coeff = 0.000012;
    } else if (plate.physical.material == "glass") {
        expansion_coeff = 0.0000085;
    } else if (plate.physical.material == "carbon_fiber") {
        expansion_coeff = 0.000001; // Very low expansion
    }
    
    double temp_delta = temperature - 20.0; // Reference temperature 20°C
    double expansion_factor = 1.0 + (expansion_coeff * temp_delta);
    
    geometry::Point2D expanded_position;
    expanded_position.x = position.x * expansion_factor;
    expanded_position.y = position.y * expansion_factor;
    
    utils::Logger::instance().debug("Thermal expansion at " + std::to_string(temperature) + 
                                  "°C: factor=" + std::to_string(expansion_factor));
    
    return expanded_position;
}

bool BuildPlateManager::validate_build_plate_profile(const BuildPlateProfile& profile, 
                                                    std::string& error_message) {
    if (profile.name.empty()) {
        error_message = "Build plate name cannot be empty";
        return false;
    }
    
    if (profile.physical.width <= 0 || profile.physical.width > 1000.0) {
        error_message = "Invalid plate width: " + std::to_string(profile.physical.width);
        return false;
    }
    
    if (profile.physical.depth <= 0 || profile.physical.depth > 1000.0) {
        error_message = "Invalid plate depth: " + std::to_string(profile.physical.depth);
        return false;
    }
    
    if (profile.thermal.max_temperature > 200.0) {
        error_message = "Maximum temperature too high: " + std::to_string(profile.thermal.max_temperature);
        return false;
    }
    
    return true;
}

bool BuildPlateManager::check_material_surface_compatibility(const std::string& material, 
                                                           const BuildSurface& surface) {
    auto it = std::find(surface.compatible_materials.begin(), 
                       surface.compatible_materials.end(), material);
    return it != surface.compatible_materials.end();
}

void BuildPlateManager::initialize_oem_build_plates() {
    utils::Logger::instance().info("Initializing OEM build plate database");
    
    // Prusa i3 MK3S+ Build Plate
    BuildPlateProfile prusa_mk3s;
    prusa_mk3s.name = "Prusa i3 MK3S+ Heatbed";
    prusa_mk3s.manufacturer = "Prusa Research";
    prusa_mk3s.printer_model = "i3 MK3S+";
    
    // Physical properties
    prusa_mk3s.physical.width = 250.0;
    prusa_mk3s.physical.depth = 210.0;
    prusa_mk3s.physical.thickness = 3.0;
    prusa_mk3s.physical.material = "aluminum";
    prusa_mk3s.physical.is_magnetic = true;
    prusa_mk3s.physical.is_removable = true;
    
    // Thermal properties
    prusa_mk3s.thermal.max_temperature = 120.0;
    prusa_mk3s.thermal.thermal_mass = 1.2;
    prusa_mk3s.thermal.heat_distribution = 0.95;
    prusa_mk3s.thermal.warm_up_time = 300.0;
    
    // Leveling system
    prusa_mk3s.leveling.leveling_type = LevelingSystem::MESH_LEVELING;
    prusa_mk3s.leveling.probe_points = 49; // 7x7 mesh
    prusa_mk3s.leveling.has_z_probe = true;
    prusa_mk3s.leveling.probe_type = "inductive";
    
    // Available surfaces
    BuildSurface pei_smooth;
    pei_smooth.name = "PEI Smooth";
    pei_smooth.material = "PEI";
    pei_smooth.thickness = 0.5;
    pei_smooth.surface_energy = 0.9;
    pei_smooth.is_magnetic = true;
    pei_smooth.max_safe_temp = 100.0;
    pei_smooth.compatible_materials = {"PLA", "PETG", "ABS"};
    pei_smooth.finish = "smooth";
    
    BuildSurface pei_textured;
    pei_textured.name = "PEI Textured";
    pei_textured.material = "PEI";
    pei_textured.thickness = 0.6;
    pei_textured.surface_energy = 0.95;
    pei_textured.is_magnetic = true;
    pei_textured.z_offset = 0.1; // Slightly thicker
    pei_textured.max_safe_temp = 110.0;
    pei_textured.compatible_materials = {"PLA", "PETG", "ABS", "ASA"};
    pei_textured.finish = "textured";
    
    prusa_mk3s.available_surfaces = {pei_smooth, pei_textured};
    prusa_mk3s.default_surface = "PEI Smooth";
    
    oem_plates_.push_back(prusa_mk3s);
    
    // Ender 3 V2 Build Plate
    BuildPlateProfile ender3_v2;
    ender3_v2.name = "Ender 3 V2 Heatbed";
    ender3_v2.manufacturer = "Creality";
    ender3_v2.printer_model = "Ender 3 V2";
    
    ender3_v2.physical.width = 235.0;
    ender3_v2.physical.depth = 235.0;
    ender3_v2.physical.thickness = 4.0;
    ender3_v2.physical.material = "aluminum";
    ender3_v2.physical.coating = "textured";
    
    ender3_v2.thermal.max_temperature = 100.0;
    ender3_v2.thermal.thermal_mass = 1.1;
    ender3_v2.thermal.warm_up_time = 240.0;
    
    ender3_v2.leveling.leveling_type = LevelingSystem::MANUAL;
    ender3_v2.leveling.probe_points = 4; // 4 corner leveling
    
    BuildSurface carborundum_glass;
    carborundum_glass.name = "Carborundum Glass";
    carborundum_glass.material = "glass";
    carborundum_glass.thickness = 3.0;
    carborundum_glass.surface_energy = 0.8;
    carborundum_glass.max_safe_temp = 100.0;
    carborundum_glass.compatible_materials = {"PLA", "ABS"};
    carborundum_glass.finish = "textured";
    
    ender3_v2.available_surfaces = {carborundum_glass};
    ender3_v2.default_surface = "Carborundum Glass";
    
    oem_plates_.push_back(ender3_v2);
    
    utils::Logger::instance().info("Initialized " + std::to_string(oem_plates_.size()) + " OEM build plate profiles");
}

std::string BuildPlateManager::get_database_path() {
    return "config/build_plates.json";
}

} // namespace turbo_snail::config