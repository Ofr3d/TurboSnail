/**
 * @file material_properties_database.cpp
 * @brief Implementation of comprehensive material properties database
 */

#include "material_properties_database.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>

namespace turbo_snail {
namespace testing {

// MaterialProperties implementation
MaterialProperties::MaterialProperties()
    : min_extrusion_temp(0), max_extrusion_temp(0), optimal_extrusion_temp(0),
      glass_transition_temp(0), min_bed_temp(0), max_bed_temp(0), optimal_bed_temp(0),
      heat_deflection_temp(0), density(0), tensile_strength(0), tensile_modulus(0),
      flexural_strength(0), flexural_modulus(0), impact_strength(0), elongation_at_break(0),
      shore_hardness(0), thermal_conductivity(0), thermal_expansion(0),
      specific_heat_capacity(0), melting_point(0), decomposition_temp(0),
      max_print_speed(0), min_print_speed(0), optimal_print_speed(0),
      max_retraction_distance(0), max_retraction_speed(0), max_volumetric_flow(0),
      optimal_volumetric_flow(0), transparency(0), water_absorption(0),
      uv_resistance(0), chemical_resistance(0), food_safe(false), biodegradable(false),
      requires_enclosure(false), requires_heated_chamber(false), emits_hazardous_fumes(false),
      is_flexible(false), is_conductive(false), is_magnetic(false), is_glow_in_dark(false),
      is_water_soluble(false), filler_content(0) {
}

// Factory methods for common materials
MaterialProperties MaterialProperties::create_pla() {
    MaterialProperties pla;
    pla.name = "PLA";
    pla.type = "Thermoplastic";
    pla.description = "Polylactic Acid - Easy to print, biodegradable, ideal for prototypes";

    // Temperature properties
    pla.min_extrusion_temp = 180.0;
    pla.max_extrusion_temp = 220.0;
    pla.optimal_extrusion_temp = 200.0;
    pla.glass_transition_temp = 60.0;
    pla.min_bed_temp = 20.0;
    pla.max_bed_temp = 60.0;
    pla.optimal_bed_temp = 50.0;
    pla.heat_deflection_temp = 55.0;

    // Mechanical properties
    pla.density = 1.24;
    pla.tensile_strength = 50.0;
    pla.tensile_modulus = 3500.0;
    pla.flexural_strength = 80.0;
    pla.flexural_modulus = 4000.0;
    pla.impact_strength = 3.0;
    pla.elongation_at_break = 6.0;
    pla.shore_hardness = 85.0;

    // Thermal properties
    pla.thermal_conductivity = 0.13;
    pla.thermal_expansion = 68e-6;
    pla.specific_heat_capacity = 1.8;
    pla.melting_point = 160.0;
    pla.decomposition_temp = 250.0;

    // Processing properties
    pla.max_print_speed = 100.0;
    pla.min_print_speed = 20.0;
    pla.optimal_print_speed = 60.0;
    pla.max_retraction_distance = 6.0;
    pla.max_retraction_speed = 40.0;
    pla.max_volumetric_flow = 15.0;
    pla.optimal_volumetric_flow = 12.0;

    // Optical properties
    pla.transparency = 0.3;
    pla.color_options = "Wide range of colors";

    // Environmental properties
    pla.water_absorption = 0.3;
    pla.uv_resistance = 0.2;
    pla.chemical_resistance = 0.6;
    pla.food_safe = true;
    pla.biodegradable = true;

    // Safety properties
    pla.requires_enclosure = false;
    pla.requires_heated_chamber = false;
    pla.emits_hazardous_fumes = false;
    pla.safety_precautions = "Standard safety precautions";

    // Compatibility properties
    pla.compatible_bed_surfaces = {"BuildTak", "PEI", "Glass", "Kapton"};
    pla.compatible_nozzle_types = {"Brass", "Hardened Steel", "Stainless Steel"};
    pla.compatible_materials = {"PVA", "HIPS"};

    // Print quality properties
    pla.cooling_rate_factor = 1.0;
    pla.shrinkage_rate = 0.3;
    pla.warping_tendency = 0.1;
    pla.layer_adhesion_strength = 0.8;
    pla.surface_finish_quality = 0.9;

    // Special properties
    pla.is_flexible = false;
    pla.is_conductive = false;
    pla.is_magnetic = false;
    pla.is_glow_in_dark = false;
    pla.is_water_soluble = false;
    pla.filler_content = 0.0;
    pla.filler_type = "None";

    // Application recommendations
    pla.best_applications = {"Prototypes", "Models", "Educational prints", "Decorative items"};
    pla.worst_applications = {"High temperature applications", "Flexible parts", "Outdoor use"};
    pla.recommended_layer_height_range = "0.1-0.3mm";
    pla.recommended_infill_patterns = "Grid, Honeycomb, Gyroid";

    return pla;
}

MaterialProperties MaterialProperties::create_abs() {
    MaterialProperties abs;
    abs.name = "ABS";
    abs.type = "Thermoplastic";
    abs.description = "Acrylonitrile Butadiene Styrene - Strong, durable, temperature resistant";

    // Temperature properties
    abs.min_extrusion_temp = 220.0;
    abs.max_extrusion_temp = 260.0;
    abs.optimal_extrusion_temp = 240.0;
    abs.glass_transition_temp = 105.0;
    abs.min_bed_temp = 80.0;
    abs.max_bed_temp = 110.0;
    abs.optimal_bed_temp = 100.0;
    abs.heat_deflection_temp = 95.0;

    // Mechanical properties
    abs.density = 1.04;
    abs.tensile_strength = 40.0;
    abs.tensile_modulus = 2200.0;
    abs.flexural_strength = 65.0;
    abs.flexural_modulus = 2300.0;
    abs.impact_strength = 5.0;
    abs.elongation_at_break = 20.0;
    abs.shore_hardness = 75.0;

    // Thermal properties
    abs.thermal_conductivity = 0.17;
    abs.thermal_expansion = 95e-6;
    abs.specific_heat_capacity = 1.5;
    abs.melting_point = 220.0;
    abs.decomposition_temp = 280.0;

    // Processing properties
    abs.max_print_speed = 80.0;
    abs.min_print_speed = 25.0;
    abs.optimal_print_speed = 50.0;
    abs.max_retraction_distance = 5.0;
    abs.max_retraction_speed = 40.0;
    abs.max_volumetric_flow = 12.0;
    abs.optimal_volumetric_flow = 10.0;

    // Optical properties
    abs.transparency = 0.0;
    abs.color_options = "Wide range of colors";

    // Environmental properties
    abs.water_absorption = 0.8;
    abs.uv_resistance = 0.7;
    abs.chemical_resistance = 0.8;
    abs.food_safe = false;
    abs.biodegradable = false;

    // Safety properties
    abs.requires_enclosure = true;
    abs.requires_heated_chamber = false;
    abs.emits_hazardous_fumes = true;
    abs.safety_precautions = "Requires enclosure, good ventilation recommended";

    // Compatibility properties
    abs.compatible_bed_surfaces = {"BuildTak", "PEI", "Kapton", "ABS slurry"};
    abs.compatible_nozzle_types = {"Brass", "Hardened Steel"};
    abs.compatible_materials = {"HIPS"};

    // Print quality properties
    abs.cooling_rate_factor = 0.3;
    abs.shrinkage_rate = 0.8;
    abs.warping_tendency = 0.7;
    abs.layer_adhesion_strength = 0.7;
    abs.surface_finish_quality = 0.6;

    // Special properties
    abs.is_flexible = false;
    abs.is_conductive = false;
    abs.is_magnetic = false;
    abs.is_glow_in_dark = false;
    abs.is_water_soluble = false;
    abs.filler_content = 0.0;
    abs.filler_type = "None";

    // Application recommendations
    abs.best_applications = {"Functional parts", "Enclosures", "Automotive parts", "Toys"};
    abs.worst_applications = {"Food contact items", "Transparent parts", "Low temperature environments"};
    abs.recommended_layer_height_range = "0.1-0.3mm";
    abs.recommended_infill_patterns = "Grid, Honeycomb, Rectilinear";

    return abs;
}

MaterialProperties MaterialProperties::create_petg() {
    MaterialProperties petg;
    petg.name = "PETG";
    petg.type = "Thermoplastic";
    petg.description = "Polyethylene Terephthalate Glycol - Strong, durable, low warping";

    // Temperature properties
    petg.min_extrusion_temp = 220.0;
    petg.max_extrusion_temp = 250.0;
    petg.optimal_extrusion_temp = 235.0;
    petg.glass_transition_temp = 88.0;
    petg.min_bed_temp = 70.0;
    petg.max_bed_temp = 90.0;
    petg.optimal_bed_temp = 80.0;
    petg.heat_deflection_temp = 80.0;

    // Mechanical properties
    petg.density = 1.27;
    petg.tensile_strength = 50.0;
    petg.tensile_modulus = 2200.0;
    petg.flexural_strength = 85.0;
    petg.flexural_modulus = 2300.0;
    petg.impact_strength = 4.0;
    petg.elongation_at_break = 25.0;
    petg.shore_hardness = 80.0;

    // Thermal properties
    petg.thermal_conductivity = 0.15;
    petg.thermal_expansion = 70e-6;
    petg.specific_heat_capacity = 1.2;
    petg.melting_point = 230.0;
    petg.decomposition_temp = 290.0;

    // Processing properties
    petg.max_print_speed = 90.0;
    petg.min_print_speed = 20.0;
    petg.optimal_print_speed = 50.0;
    petg.max_retraction_distance = 6.0;
    petg.max_retraction_speed = 40.0;
    petg.max_volumetric_flow = 14.0;
    petg.optimal_volumetric_flow = 12.0;

    // Optical properties
    petg.transparency = 0.8;
    petg.color_options = "Clear, various colors";

    // Environmental properties
    petg.water_absorption = 0.1;
    petg.uv_resistance = 0.5;
    petg.chemical_resistance = 0.7;
    petg.food_safe = true;
    petg.biodegradable = false;

    // Safety properties
    petg.requires_enclosure = false;
    petg.requires_heated_chamber = false;
    petg.emits_hazardous_fumes = false;
    petg.safety_precautions = "Standard safety precautions";

    // Compatibility properties
    petg.compatible_bed_surfaces = {"BuildTak", "PEI", "Glass", "Kapton"};
    petg.compatible_nozzle_types = {"Brass", "Hardened Steel", "Stainless Steel"};
    petg.compatible_materials = {"PVA"};

    // Print quality properties
    petg.cooling_rate_factor = 0.5;
    petg.shrinkage_rate = 0.5;
    petg.warping_tendency = 0.2;
    petg.layer_adhesion_strength = 0.8;
    petg.surface_finish_quality = 0.8;

    // Special properties
    petg.is_flexible = false;
    petg.is_conductive = false;
    petg.is_magnetic = false;
    petg.is_glow_in_dark = false;
    petg.is_water_soluble = false;
    petg.filler_content = 0.0;
    petg.filler_type = "None";

    // Application recommendations
    petg.best_applications = {"Food containers", "Mechanical parts", "Outdoor use", "Transparent parts"};
    petg.worst_applications = {"High temperature applications", "Flexible parts"};
    petg.recommended_layer_height_range = "0.1-0.3mm";
    petg.recommended_infill_patterns = "Grid, Honeycomb, Gyroid";

    return petg;
}

MaterialProperties MaterialProperties::create_tpu() {
    MaterialProperties tpu;
    tpu.name = "TPU";
    tpu.type = "Elastomer";
    tpu.description = "Thermoplastic Polyurethane - Flexible, rubber-like material";

    // Temperature properties
    tpu.min_extrusion_temp = 210.0;
    tpu.max_extrusion_temp = 240.0;
    tpu.optimal_extrusion_temp = 225.0;
    tpu.glass_transition_temp = -50.0;
    tpu.min_bed_temp = 30.0;
    tpu.max_bed_temp = 60.0;
    tpu.optimal_bed_temp = 50.0;
    tpu.heat_deflection_temp = 45.0;

    // Mechanical properties
    tpu.density = 1.20;
    tpu.tensile_strength = 35.0;
    tpu.tensile_modulus = 50.0;
    tpu.flexural_strength = 15.0;
    tpu.flexural_modulus = 60.0;
    tpu.impact_strength = 50.0;
    tpu.elongation_at_break = 600.0;
    tpu.shore_hardness = 95.0;

    // Thermal properties
    tpu.thermal_conductivity = 0.25;
    tpu.thermal_expansion = 150e-6;
    tpu.specific_heat_capacity = 1.8;
    tpu.melting_point = 180.0;
    tpu.decomposition_temp = 250.0;

    // Processing properties
    tpu.max_print_speed = 30.0;
    tpu.min_print_speed = 10.0;
    tpu.optimal_print_speed = 20.0;
    tpu.max_retraction_distance = 2.0;
    tpu.max_retraction_speed = 25.0;
    tpu.max_volumetric_flow = 8.0;
    tpu.optimal_volumetric_flow = 6.0;

    // Optical properties
    tpu.transparency = 0.0;
    tpu.color_options = "Various colors";

    // Environmental properties
    tpu.water_absorption = 0.8;
    tpu.uv_resistance = 0.6;
    tpu.chemical_resistance = 0.5;
    tpu.food_safe = false;
    tpu.biodegradable = false;

    // Safety properties
    tpu.requires_enclosure = false;
    tpu.requires_heated_chamber = false;
    tpu.emits_hazardous_fumes = false;
    tpu.safety_precautions = "Direct drive extruder recommended";

    // Compatibility properties
    tpu.compatible_bed_surfaces = {"BuildTak", "PEI", "Glass"};
    tpu.compatible_nozzle_types = {"Brass", "Stainless Steel"};
    tpu.compatible_materials = {"PLA", "PETG"};

    // Print quality properties
    tpu.cooling_rate_factor = 0.2;
    tpu.shrinkage_rate = 1.2;
    tpu.warping_tendency = 0.3;
    tpu.layer_adhesion_strength = 0.9;
    tpu.surface_finish_quality = 0.7;

    // Special properties
    tpu.is_flexible = true;
    tpu.is_conductive = false;
    tpu.is_magnetic = false;
    tpu.is_glow_in_dark = false;
    tpu.is_water_soluble = false;
    tpu.filler_content = 0.0;
    tpu.filler_type = "None";

    // Application recommendations
    tpu.best_applications = {"Flexible parts", "Phone cases", "Seals", "Gaskets", "Wearables"};
    tpu.worst_applications = {"Rigid structures", "High temperature applications", "Load-bearing parts"};
    tpu.recommended_layer_height_range = "0.1-0.3mm";
    tpu.recommended_infill_patterns = "Grid, Concentric";

    return tpu;
}

// Validation methods
bool MaterialProperties::is_valid() const {
    // Check required fields
    if (name.empty() || type.empty()) return false;

    // Check temperature ranges
    if (min_extrusion_temp >= max_extrusion_temp) return false;
    if (min_bed_temp >= max_bed_temp) return false;

    // Check mechanical properties
    if (density <= 0 || density > 3.0) return false;
    if (tensile_strength <= 0 || tensile_strength > 200) return false;

    // Check processing properties
    if (max_print_speed <= 0 || max_print_speed > 500) return false;
    if (max_volumetric_flow <= 0 || max_volumetric_flow > 50) return false;

    return true;
}

bool MaterialProperties::is_compatible_with(const MaterialProperties& other) const {
    // Basic compatibility check
    if (this->min_extrusion_temp > other.max_extrusion_temp) return false;
    if (this->max_extrusion_temp < other.min_extrusion_temp) return false;

    // Check for material-specific incompatibilities
    if ((this->name == "PVA" && other.name != "PLA") ||
        (other.name == "PVA" && this->name != "PLA")) {
        return false;
    }

    return true;
}

double MaterialProperties::get_property_similarity(const MaterialProperties& other) const {
    // Calculate similarity based on key properties
    double temp_sim = 1.0 - (std::abs(this->optimal_extrusion_temp - other.optimal_extrusion_temp) / 100.0);
    double density_sim = 1.0 - (std::abs(this->density - other.density) / 2.0);
    double strength_sim = 1.0 - (std::abs(this->tensile_strength - other.tensile_strength) / 100.0);

    return (temp_sim + density_sim + strength_sim) / 3.0;
}

std::vector<std::string> MaterialProperties::get_validation_warnings() const {
    std::vector<std::string> warnings;

    if (max_extrusion_temp - min_extrusion_temp < 20) {
        warnings.push_back("Narrow temperature range may cause printing issues");
    }

    if (shrinkage_rate > 1.0) {
        warnings.push_back("High shrinkage rate may cause warping");
    }

    if (warping_tendency > 0.6) {
        warnings.push_back("High warping tendency - heated bed recommended");
    }

    return warnings;
}

// Utility methods
std::string MaterialProperties::get_temperature_range_string() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(0);
    oss << min_extrusion_temp << "-" << max_extrusion_temp << "°C (optimal: "
        << optimal_extrusion_temp << "°C)";
    return oss.str();
}

std::string MaterialProperties::get_speed_range_string() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(0);
    oss << min_print_speed << "-" << max_print_speed << "mm/s (optimal: "
        << optimal_print_speed << "mm/s)";
    return oss.str();
}

std::string MaterialProperties::get_mechanical_properties_string() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1);
    oss << "Tensile: " << tensile_strength << "MPa, Density: " << density
        << "g/cm³, Impact: " << impact_strength << "kJ/m²";
    return oss.str();
}

std::string MaterialProperties::get_processing_recommendations() const {
    std::ostringstream oss;

    if (requires_enclosure) {
        oss << "Enclosure required. ";
    }

    if (requires_heated_chamber) {
        oss << "Heated chamber recommended. ";
    }

    if (emits_hazardous_fumes) {
        oss << "Good ventilation required. ";
    }

    if (warping_tendency > 0.5) {
        oss << "Heated bed and brim recommended. ";
    }

    if (is_flexible) {
        oss << "Direct drive extruder recommended. ";
    }

    if (filler_content > 10) {
        oss << "Hardened steel nozzle recommended. ";
    }

    return oss.str();
}

// MaterialDatabase implementation
MaterialDatabase::MaterialDatabase() {
    initialize_default_materials();
}

MaterialDatabase::~MaterialDatabase() {
}

void MaterialDatabase::register_material(const MaterialProperties& material) {
    validate_material_properties(material);
    materials_[material.name] = material;
}

MaterialProperties MaterialDatabase::get_material(const std::string& name) const {
    auto it = materials_.find(name);
    if (it != materials_.end()) {
        return it->second;
    }
    throw std::runtime_error("Material not found: " + name);
}

std::vector<std::string> MaterialDatabase::get_all_material_names() const {
    std::vector<std::string> names;
    for (const auto& pair : materials_) {
        names.push_back(pair.first);
    }
    return names;
}

std::vector<MaterialProperties> MaterialDatabase::get_all_materials() const {
    std::vector<MaterialProperties> materials;
    for (const auto& pair : materials_) {
        materials.push_back(pair.second);
    }
    return materials;
}

bool MaterialDatabase::has_material(const std::string& name) const {
    return materials_.find(name) != materials_.end();
}

void MaterialDatabase::remove_material(const std::string& name) {
    materials_.erase(name);
}

std::vector<MaterialProperties> MaterialDatabase::search_by_type(const std::string& type) const {
    std::vector<MaterialProperties> results;
    for (const auto& pair : materials_) {
        if (pair.second.type == type) {
            results.push_back(pair.second);
        }
    }
    return results;
}

std::vector<MaterialProperties> MaterialDatabase::search_by_property_range(
    const std::string& property, double min_value, double max_value) const {
    std::vector<MaterialProperties> results;

    for (const auto& pair : materials_) {
        const auto& material = pair.second;
        double value = 0.0;

        if (property == "density") value = material.density;
        else if (property == "tensile_strength") value = material.tensile_strength;
        else if (property == "max_print_speed") value = material.max_print_speed;
        else if (property == "max_volumetric_flow") value = material.max_volumetric_flow;
        else if (property == "min_extrusion_temp") value = material.min_extrusion_temp;

        if (value >= min_value && value <= max_value) {
            results.push_back(material);
        }
    }

    return results;
}

std::vector<MaterialProperties> MaterialDatabase::search_by_compatibility(
    const std::string& compatible_material) const {
    std::vector<MaterialProperties> results;

    for (const auto& pair : materials_) {
        const auto& material = pair.second;
        for (const auto& compatible : material.compatible_materials) {
            if (compatible == compatible_material) {
                results.push_back(material);
                break;
            }
        }
    }

    return results;
}

std::vector<MaterialProperties> MaterialDatabase::search_by_application(
    const std::string& application) const {
    std::vector<MaterialProperties> results;

    for (const auto& pair : materials_) {
        const auto& material = pair.second;
        for (const auto& app : material.best_applications) {
            if (app.find(application) != std::string::npos) {
                results.push_back(material);
                break;
            }
        }
    }

    return results;
}

MaterialProperties MaterialDatabase::get_best_material_for_application(
    const std::string& application) const {
    auto candidates = search_by_application(application);

    if (candidates.empty()) {
        throw std::runtime_error("No materials found for application: " + application);
    }

    // Simple scoring system - can be enhanced
    MaterialProperties best = candidates[0];
    double best_score = 0.0;

    for (const auto& material : candidates) {
        double score = 0.0;

        // Score based on application relevance
        for (const auto& app : material.best_applications) {
            if (app.find(application) != std::string::npos) {
                score += 10.0;
            }
        }

        // Add bonus for good properties
        score += material.tensile_strength / 10.0;
        score += material.layer_adhesion_strength * 5.0;
        score += material.surface_finish_quality * 5.0;

        if (score > best_score) {
            best_score = score;
            best = material;
        }
    }

    return best;
}

std::vector<MaterialProperties> MaterialDatabase::get_compatible_materials_for_printer(
    double max_temp, double max_bed_temp, double max_flow_rate) const {
    std::vector<MaterialProperties> results;

    for (const auto& pair : materials_) {
        const auto& material = pair.second;

        if (material.max_extrusion_temp <= max_temp &&
            material.max_bed_temp <= max_bed_temp &&
            material.max_volumetric_flow <= max_flow_rate) {
            results.push_back(material);
        }
    }

    return results;
}

MaterialProperties MaterialDatabase::get_material_with_highest_property(
    const std::string& property) const {
    MaterialProperties best;
    double best_value = -std::numeric_limits<double>::infinity();

    for (const auto& pair : materials_) {
        const auto& material = pair.second;
        double value = 0.0;

        if (property == "tensile_strength") value = material.tensile_strength;
        else if (property == "impact_strength") value = material.impact_strength;
        else if (property == "thermal_conductivity") value = material.thermal_conductivity;
        else if (property == "max_print_speed") value = material.max_print_speed;
        else if (property == "max_volumetric_flow") value = material.max_volumetric_flow;

        if (value > best_value) {
            best_value = value;
            best = material;
        }
    }

    return best;
}

MaterialProperties MaterialDatabase::get_material_with_lowest_property(
    const std::string& property) const {
    MaterialProperties best;
    double best_value = std::numeric_limits<double>::infinity();

    for (const auto& pair : materials_) {
        const auto& material = pair.second;
        double value = 0.0;

        if (property == "density") value = material.density;
        else if (property == "shrinkage_rate") value = material.shrinkage_rate;
        else if (property == "warping_tendency") value = material.warping_tendency;

        if (value < best_value) {
            best_value = value;
            best = material;
        }
    }

    return best;
}

bool MaterialDatabase::are_materials_compatible(const std::string& material1,
                                               const std::string& material2) const {
    try {
        auto mat1 = get_material(material1);
        auto mat2 = get_material(material2);
        return mat1.is_compatible_with(mat2);
    } catch (const std::runtime_error&) {
        return false;
    }
}

std::vector<std::string> MaterialDatabase::get_compatibility_warnings(
    const std::string& material1, const std::string& material2) const {
    std::vector<std::string> warnings;

    try {
        auto mat1 = get_material(material1);
        auto mat2 = get_material(material2);

        if (!mat1.is_compatible_with(mat2)) {
            warnings.push_back("Materials have incompatible temperature ranges");
        }

        // Check for specific incompatibilities
        if ((material1 == "PVA" && material2 != "PLA") ||
            (material2 == "PVA" && material1 != "PLA")) {
            warnings.push_back("PVA is only compatible with PLA");
        }

        if ((material1 == "TPU" && material2 == "PLA") ||
            (material2 == "TPU" && material1 == "PLA")) {
            warnings.push_back("Flexible/rigid combination may have adhesion issues");
        }

    } catch (const std::runtime_error& e) {
        warnings.push_back("Material not found: " + std::string(e.what()));
    }

    return warnings;
}

bool MaterialDatabase::validate_print_parameters(const MaterialProperties& material,
                                                double temp, double bed_temp, double speed,
                                                double layer_height, double nozzle_diameter) const {
    // Temperature validation
    if (temp < material.min_extrusion_temp || temp > material.max_extrusion_temp) {
        return false;
    }

    // Bed temperature validation
    if (bed_temp < material.min_bed_temp || bed_temp > material.max_bed_temp) {
        return false;
    }

    // Speed validation
    if (speed < material.min_print_speed || speed > material.max_print_speed) {
        return false;
    }

    // Layer height validation (general rule: 25-80% of nozzle diameter)
    double min_layer_height = nozzle_diameter * 0.25;
    double max_layer_height = nozzle_diameter * 0.80;
    if (layer_height < min_layer_height || layer_height > max_layer_height) {
        return false;
    }

    return true;
}

void MaterialDatabase::load_from_file(const std::string& filename) {
    // Implementation for JSON loading would go here
    // This is a placeholder for the actual implementation
}

void MaterialDatabase::save_to_file(const std::string& filename) const {
    // Implementation for JSON saving would go here
    // This is a placeholder for the actual implementation
}

void MaterialDatabase::reset_to_default() {
    materials_.clear();
    initialize_default_materials();
}

size_t MaterialDatabase::get_material_count() const {
    return materials_.size();
}

std::vector<std::string> MaterialDatabase::get_property_statistics(
    const std::string& property) const {
    std::vector<std::string> stats;

    if (materials_.empty()) {
        stats.push_back("No materials in database");
        return stats;
    }

    std::vector<double> values;
    for (const auto& pair : materials_) {
        const auto& material = pair.second;
        double value = 0.0;

        if (property == "density") value = material.density;
        else if (property == "tensile_strength") value = material.tensile_strength;
        else if (property == "max_print_speed") value = material.max_print_speed;
        else if (property == "max_volumetric_flow") value = material.max_volumetric_flow;
        else if (property == "min_extrusion_temp") value = material.min_extrusion_temp;

        values.push_back(value);
    }

    if (!values.empty()) {
        double sum = std::accumulate(values.begin(), values.end(), 0.0);
        double mean = sum / values.size();
        double min_val = *std::min_element(values.begin(), values.end());
        double max_val = *std::max_element(values.begin(), values.end());

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "Mean: " << mean << ", Min: " << min_val << ", Max: " << max_val;
        stats.push_back(oss.str());
    }

    return stats;
}

std::map<std::string, int> MaterialDatabase::get_material_type_distribution() const {
    std::map<std::string, int> distribution;

    for (const auto& pair : materials_) {
        distribution[pair.second.type]++;
    }

    return distribution;
}

std::vector<std::string> MaterialDatabase::find_materials_with_similar_properties(
    const MaterialProperties& reference, double similarity_threshold) const {
    std::vector<std::string> similar_materials;

    for (const auto& pair : materials_) {
        const auto& material = pair.second;

        if (material.name != reference.name) {
            double similarity = calculate_similarity(reference, material);
            if (similarity >= similarity_threshold) {
                similar_materials.push_back(material.name);
            }
        }
    }

    return similar_materials;
}

void MaterialDatabase::initialize_default_materials() {
    // Register default materials
    register_material(MaterialProperties::create_pla());
    register_material(MaterialProperties::create_abs());
    register_material(MaterialProperties::create_petg());
    register_material(MaterialProperties::create_tpu());

    // Note: Additional materials would be added here
    // For now, we're focusing on the most common materials
}

void MaterialDatabase::validate_material_properties(const MaterialProperties& material) const {
    if (!material.is_valid()) {
        throw std::runtime_error("Invalid material properties for: " + material.name);
    }
}

double MaterialDatabase::calculate_similarity(const MaterialProperties& mat1,
                                              const MaterialProperties& mat2) const {
    return mat1.get_property_similarity(mat2);
}

// Global instances
MaterialDatabase& get_global_material_database() {
    static MaterialDatabase instance;
    return instance;
}

MaterialCompatibilityMatrix& get_global_compatibility_matrix() {
    static MaterialCompatibilityMatrix instance;
    return instance;
}

MaterialPropertyValidator& get_global_material_validator() {
    static MaterialPropertyValidator instance;
    return instance;
}

} // namespace testing
} // namespace turbo_snail