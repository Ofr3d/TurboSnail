/**
 * @file quality_preset.cpp
 * @brief Implementation of quality presets system
 */

#include "quality_preset.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <chrono>
#include <sstream>
#include <iomanip>

namespace turbo_snail::config {

// Static member initialization
std::vector<QualityPreset> QualityPresetManager::oem_presets_;
std::vector<QualityPreset> QualityPresetManager::custom_presets_;

std::vector<QualityPreset> QualityPresetManager::load_quality_presets() {
    utils::Logger::instance().info("Loading quality preset database");
    
    // Initialize OEM presets if not already done
    if (oem_presets_.empty()) {
        initialize_oem_presets();
    }
    
    // Combine OEM and custom presets
    std::vector<QualityPreset> all_presets = oem_presets_;
    all_presets.insert(all_presets.end(), custom_presets_.begin(), custom_presets_.end());
    
    utils::Logger::instance().info("Loaded " + std::to_string(all_presets.size()) + " quality presets");
    return all_presets;
}

QualityPreset QualityPresetManager::get_quality_preset(const std::string& name) {
    // Initialize presets if not loaded
    if (oem_presets_.empty()) {
        initialize_oem_presets();
    }
    
    // Search OEM presets first
    for (const auto& preset : oem_presets_) {
        if (preset.name == name) {
            return preset;
        }
    }
    
    // Search custom presets
    for (const auto& preset : custom_presets_) {
        if (preset.name == name) {
            return preset;
        }
    }
    
    // Return default if not found
    utils::Logger::instance().warn("Quality preset not found: " + name + ", returning default");
    return oem_presets_.empty() ? QualityPreset{} : oem_presets_[0];
}

std::vector<QualityPreset> QualityPresetManager::get_presets_for_printer(const std::string& printer_name) {
    std::vector<QualityPreset> compatible_presets;
    
    for (const auto& preset : oem_presets_) {
        if (preset.printer_profile_name == printer_name || preset.printer_profile_name == "Generic") {
            compatible_presets.push_back(preset);
        }
    }
    
    for (const auto& preset : custom_presets_) {
        if (preset.printer_profile_name == printer_name) {
            compatible_presets.push_back(preset);
        }
    }
    
    return compatible_presets;
}

QualityPreset QualityPresetManager::generate_automatic_preset(
    const MaterialProfile& material,
    const PrinterProfile& printer,
    QualityLevel quality_level) {
    
    QualityPreset preset;
    preset.name = preset_utils::generate_preset_name(material.material_type, printer.name, quality_level);
    preset.material_profile_name = material.name;
    preset.printer_profile_name = printer.name;
    preset.quality_level = quality_level;
    
    // Set layer height based on quality level
    switch (quality_level) {
        case QualityLevel::DRAFT:
            preset.layer_height = 0.3;
            preset.first_layer_height = 0.4;
            preset.print_speed = 80.0;
            preset.infill_density = 0.1;
            preset.perimeter_count = 1;
            preset.estimated_print_speed_factor = 1.5;
            preset.estimated_quality_score = 0.6;
            break;
            
        case QualityLevel::STANDARD:
            preset.layer_height = 0.2;
            preset.first_layer_height = 0.3;
            preset.print_speed = 50.0;
            preset.infill_density = 0.15;
            preset.perimeter_count = 2;
            preset.estimated_print_speed_factor = 1.0;
            preset.estimated_quality_score = 0.8;
            break;
            
        case QualityLevel::FINE:
            preset.layer_height = 0.15;
            preset.first_layer_height = 0.2;
            preset.print_speed = 35.0;
            preset.infill_density = 0.2;
            preset.perimeter_count = 3;
            preset.estimated_print_speed_factor = 0.7;
            preset.estimated_quality_score = 0.9;
            break;
            
        case QualityLevel::ULTRA_FINE:
            preset.layer_height = 0.1;
            preset.first_layer_height = 0.15;
            preset.print_speed = 25.0;
            preset.infill_density = 0.25;
            preset.perimeter_count = 4;
            preset.estimated_print_speed_factor = 0.4;
            preset.estimated_quality_score = 0.95;
            break;
    }
    
    // Apply material-specific adjustments
    preset.nozzle_temperature_override = static_cast<int>(material.thermal.nozzle_temperature);
    preset.bed_temperature_override = static_cast<int>(material.thermal.bed_temperature);
    
    // Apply printer-specific adjustments
    preset.travel_speed = std::min(preset.travel_speed, printer.max_speed_x * 0.8);
    preset.first_layer_speed = preset.print_speed * 0.5;
    preset.infill_speed = preset.print_speed * 1.2;
    preset.perimeter_speed = preset.print_speed * 0.8;
    
    // Set support settings based on material
    if (material.material_type == "PLA") {
        preset.support_overhang_threshold = 50.0;
        preset.support_density = 0.2;
    } else if (material.material_type == "ABS" || material.material_type == "PETG") {
        preset.support_overhang_threshold = 45.0;
        preset.support_density = 0.25;
    }
    
    // Set bed adhesion based on material requirements
    if (material.material_type == "ABS" || material.dimensional.requires_enclosure) {
        preset.bed_adhesion_type = "brim";
        preset.brim_width = 8;
    } else if (material.material_type == "PETG") {
        preset.bed_adhesion_type = "brim";
        preset.brim_width = 3;
    } else {
        preset.bed_adhesion_type = quality_level == QualityLevel::DRAFT ? "none" : "brim";
        preset.brim_width = 5;
    }
    
    preset.estimated_success_rate = 0.95;
    preset.is_oem_preset = false;
    
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    preset.created_date = ss.str();
    
    return preset;
}

std::string QualityPresetManager::recommend_preset(
    double model_complexity,
    const std::string& print_priority,
    const std::string& printer_name) {
    
    auto presets = get_presets_for_printer(printer_name);
    if (presets.empty()) {
        return "PLA Standard - Standard Quality";
    }
    
    // Score presets based on requirements
    double best_score = -1.0;
    std::string best_preset;
    
    for (const auto& preset : presets) {
        double score = 0.0;
        
        // Factor in print priority
        if (print_priority == "speed") {
            score += preset.estimated_print_speed_factor * 0.4;
            score += (1.0 - model_complexity) * 0.3; // Simpler models = higher score for speed
        } else if (print_priority == "quality") {
            score += preset.estimated_quality_score * 0.4;
            score += model_complexity * 0.3; // Complex models = higher score for quality
        } else { // reliability
            score += preset.estimated_success_rate * 0.4;
            score += (preset.quality_level == QualityLevel::STANDARD ? 0.3 : 0.1);
        }
        
        // Factor in model complexity
        if (model_complexity > 0.7 && preset.quality_level >= QualityLevel::FINE) {
            score += 0.2;
        } else if (model_complexity < 0.3 && preset.quality_level <= QualityLevel::STANDARD) {
            score += 0.2;
        }
        
        if (score > best_score) {
            best_score = score;
            best_preset = preset.name;
        }
    }
    
    return best_preset.empty() ? presets[0].name : best_preset;
}

void QualityPresetManager::initialize_oem_presets() {
    utils::Logger::instance().info("Initializing OEM quality presets");
    
    // PLA Standard presets
    {
        QualityPreset preset;
        preset.name = "PLA Standard - Draft";
        preset.description = "Fast printing for prototypes and test prints";
        preset.material_profile_name = "PLA Standard";
        preset.printer_profile_name = "Generic";
        preset.quality_level = QualityLevel::DRAFT;
        preset.layer_height = 0.3;
        preset.first_layer_height = 0.4;
        preset.print_speed = 80.0;
        preset.first_layer_speed = 35.0;
        preset.travel_speed = 120.0;
        preset.infill_speed = 100.0;
        preset.perimeter_speed = 60.0;
        preset.perimeter_count = 1;
        preset.infill_density = 0.1;
        preset.bed_adhesion_type = "brim";
        preset.brim_width = 3;
        preset.estimated_print_speed_factor = 1.6;
        preset.estimated_quality_score = 0.6;
        preset.estimated_success_rate = 0.92;
        preset.is_oem_preset = true;
        oem_presets_.push_back(preset);
    }
    
    {
        QualityPreset preset;
        preset.name = "PLA Standard - Standard";
        preset.description = "Balanced quality and speed for general printing";
        preset.material_profile_name = "PLA Standard";
        preset.printer_profile_name = "Generic";
        preset.quality_level = QualityLevel::STANDARD;
        preset.layer_height = 0.2;
        preset.first_layer_height = 0.3;
        preset.print_speed = 50.0;
        preset.first_layer_speed = 25.0;
        preset.travel_speed = 100.0;
        preset.infill_speed = 60.0;
        preset.perimeter_speed = 40.0;
        preset.perimeter_count = 2;
        preset.infill_density = 0.15;
        preset.bed_adhesion_type = "brim";
        preset.brim_width = 5;
        preset.estimated_print_speed_factor = 1.0;
        preset.estimated_quality_score = 0.8;
        preset.estimated_success_rate = 0.95;
        preset.is_oem_preset = true;
        oem_presets_.push_back(preset);
    }
    
    {
        QualityPreset preset;
        preset.name = "PLA Standard - Fine";
        preset.description = "High quality for detailed models and final prints";
        preset.material_profile_name = "PLA Standard";
        preset.printer_profile_name = "Generic";
        preset.quality_level = QualityLevel::FINE;
        preset.layer_height = 0.15;
        preset.first_layer_height = 0.2;
        preset.print_speed = 35.0;
        preset.first_layer_speed = 20.0;
        preset.travel_speed = 80.0;
        preset.infill_speed = 45.0;
        preset.perimeter_speed = 30.0;
        preset.perimeter_count = 3;
        preset.infill_density = 0.2;
        preset.bed_adhesion_type = "brim";
        preset.brim_width = 8;
        preset.estimated_print_speed_factor = 0.6;
        preset.estimated_quality_score = 0.9;
        preset.estimated_success_rate = 0.97;
        preset.is_oem_preset = true;
        oem_presets_.push_back(preset);
    }
    
    // PETG presets
    {
        QualityPreset preset;
        preset.name = "PETG Standard - Standard";
        preset.description = "Reliable PETG printing with good strength";
        preset.material_profile_name = "PETG Standard";
        preset.printer_profile_name = "Generic";
        preset.quality_level = QualityLevel::STANDARD;
        preset.layer_height = 0.2;
        preset.first_layer_height = 0.25;
        preset.print_speed = 40.0;
        preset.first_layer_speed = 15.0;
        preset.travel_speed = 80.0;
        preset.infill_speed = 50.0;
        preset.perimeter_speed = 35.0;
        preset.perimeter_count = 2;
        preset.infill_density = 0.2;
        preset.nozzle_temperature_override = 240;
        preset.bed_temperature_override = 80;
        preset.bed_adhesion_type = "brim";
        preset.brim_width = 8;
        preset.estimated_print_speed_factor = 0.8;
        preset.estimated_quality_score = 0.85;
        preset.estimated_success_rate = 0.88;
        preset.is_oem_preset = true;
        oem_presets_.push_back(preset);
    }
    
    // ABS presets
    {
        QualityPreset preset;
        preset.name = "ABS Standard - Standard";
        preset.description = "ABS printing with warping prevention";
        preset.material_profile_name = "ABS Standard";
        preset.printer_profile_name = "Generic";
        preset.quality_level = QualityLevel::STANDARD;
        preset.layer_height = 0.2;
        preset.first_layer_height = 0.3;
        preset.print_speed = 45.0;
        preset.first_layer_speed = 20.0;
        preset.travel_speed = 90.0;
        preset.infill_speed = 55.0;
        preset.perimeter_speed = 35.0;
        preset.perimeter_count = 2;
        preset.infill_density = 0.2;
        preset.nozzle_temperature_override = 250;
        preset.bed_temperature_override = 100;
        preset.bed_adhesion_type = "brim";
        preset.brim_width = 10;
        preset.estimated_print_speed_factor = 0.9;
        preset.estimated_quality_score = 0.8;
        preset.estimated_success_rate = 0.85;
        preset.requires_experimental_features = true; // Heated chamber recommended
        preset.is_oem_preset = true;
        oem_presets_.push_back(preset);
    }
    
    utils::Logger::instance().info("Initialized " + std::to_string(oem_presets_.size()) + " OEM quality presets");
}

std::map<std::string, std::vector<std::string>> QualityPresetManager::get_categorized_presets() {
    std::map<std::string, std::vector<std::string>> categorized;
    
    auto all_presets = load_quality_presets();
    
    for (const auto& preset : all_presets) {
        std::string category;
        if (preset.material_profile_name.find("PLA") != std::string::npos) {
            category = "PLA";
        } else if (preset.material_profile_name.find("PETG") != std::string::npos) {
            category = "PETG";
        } else if (preset.material_profile_name.find("ABS") != std::string::npos) {
            category = "ABS";
        } else if (preset.material_profile_name.find("TPU") != std::string::npos) {
            category = "Flexible";
        } else {
            category = "Other";
        }
        
        categorized[category].push_back(preset.name);
    }
    
    return categorized;
}

// Utility function implementations
namespace preset_utils {

std::string quality_level_to_string(QualityLevel level) {
    switch (level) {
        case QualityLevel::DRAFT: return "Draft";
        case QualityLevel::STANDARD: return "Standard";
        case QualityLevel::FINE: return "Fine";
        case QualityLevel::ULTRA_FINE: return "Ultra Fine";
        default: return "Unknown";
    }
}

QualityLevel quality_level_from_string(const std::string& str) {
    if (str == "Draft") return QualityLevel::DRAFT;
    if (str == "Standard") return QualityLevel::STANDARD;
    if (str == "Fine") return QualityLevel::FINE;
    if (str == "Ultra Fine") return QualityLevel::ULTRA_FINE;
    return QualityLevel::STANDARD;
}

std::string generate_preset_name(
    const std::string& material_type,
    const std::string& printer_name,
    QualityLevel quality_level) {
    
    return material_type + " Standard - " + quality_level_to_string(quality_level);
}

bool validate_preset_compatibility(
    const QualityPreset& preset,
    const MaterialProfile& material,
    const PrinterProfile& printer,
    std::string& error_message) {
    
    // Check temperature compatibility
    if (preset.nozzle_temperature_override > printer.extruders[0].max_temperature) {
        error_message = "Nozzle temperature exceeds printer maximum";
        return false;
    }
    
    if (preset.bed_temperature_override > printer.build_platform.max_temperature) {
        error_message = "Bed temperature exceeds printer maximum";
        return false;
    }
    
    // Check speed compatibility
    if (preset.print_speed > printer.max_speed_x * 0.9) {
        error_message = "Print speed exceeds safe printer limits";
        return false;
    }
    
    return true;
}

} // namespace preset_utils

} // namespace turbo_snail::config