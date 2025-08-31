#include "printer_profiles.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>

namespace mako {
namespace printer {

PrinterProfileManager::PrinterProfileManager() {
    profiles_directory_ = "printer_profiles/";
    std::filesystem::create_directories(profiles_directory_);
    createDefaultProfiles();
}

PrinterProfileManager::~PrinterProfileManager() = default;

void PrinterProfileManager::createDefaultProfiles() {
    // Create comprehensive set of popular printer profiles
    
    auto prusa_mk3s = std::make_unique<PrinterProfile>(createPrusaI3MK3SProfile());
    profiles_.push_back(std::move(prusa_mk3s));
    
    auto ender3v2 = std::make_unique<PrinterProfile>(createEnder3V2Profile());
    profiles_.push_back(std::move(ender3v2));
    
    auto voron_v24 = std::make_unique<PrinterProfile>(createVoronV24Profile());
    profiles_.push_back(std::move(voron_v24));
    
    auto bambu_x1c = std::make_unique<PrinterProfile>(createBambuLabX1CarbonProfile());
    profiles_.push_back(std::move(bambu_x1c));
    
    auto prusa_xl = std::make_unique<PrinterProfile>(createPrusaXLProfile());
    profiles_.push_back(std::move(prusa_xl));
    
    // Set first profile as active
    if (!profiles_.empty()) {
        active_profile_ = profiles_[0].get();
    }
}

PrinterProfile PrinterProfileManager::createPrusaI3MK3SProfile() {
    PrinterProfile profile;
    
    // Basic info
    profile.name = "Prusa i3 MK3S+";
    profile.manufacturer = "Prusa Research";
    profile.model = "MK3S+";
    profile.notes = "Popular reliable printer with excellent quality";
    
    // Kinematics and firmware
    profile.kinematics = KinematicsType::BED_SLINGER;
    profile.firmware = FirmwareType::PRUSA;
    
    // Dimensions
    profile.dimensions.bed_size_x = 250.0;
    profile.dimensions.bed_size_y = 210.0;
    profile.dimensions.build_height_z = 210.0;
    profile.dimensions.bed_center_x = 125.0;
    profile.dimensions.bed_center_y = 105.0;
    profile.dimensions.max_feedrate_x = 200.0;
    profile.dimensions.max_feedrate_y = 200.0;
    profile.dimensions.max_feedrate_z = 12.0;
    
    // Temperature capabilities
    profile.temperatures.hotend_max_temp = 285.0;
    profile.temperatures.bed_max_temp = 120.0;
    profile.temperatures.has_heated_bed = true;
    
    // Extruder (Bowden system)
    ExtruderConfig extruder;
    extruder.extruder_type = ExtruderType::BOWDEN;
    extruder.nozzle_diameter = 0.4;
    extruder.retraction_distance = 0.8;  // Short retraction for direct drive
    extruder.retraction_speed = 35.0;
    extruder.supports_linear_advance = true;
    profile.extruders.push_back(extruder);
    
    // Bed leveling
    profile.bed_leveling.sensor_type = BedLevelingSensorType::INDUCTIVE;
    profile.bed_leveling.auto_bed_leveling = true;
    profile.bed_leveling.probe_offset_x = 23.0;
    profile.bed_leveling.probe_offset_y = 5.0;
    profile.bed_leveling.bed_surface = BedSurfaceType::SPRING_STEEL;
    
    // Advanced features
    profile.advanced_features.filament_runout_sensor = true;
    profile.advanced_features.power_loss_recovery = true;
    profile.advanced_features.mesh_validation = true;
    
    // Custom G-code for Prusa
    profile.start_gcode = R"(
G90 ; use absolute coordinates
M83 ; extruder relative mode
M104 S[first_layer_temperature] ; set extruder temp
M140 S[first_layer_bed_temperature] ; set bed temp
M190 S[first_layer_bed_temperature] ; wait for bed temp
M109 S[first_layer_temperature] ; wait for extruder temp
G28 W ; home all without mesh bed level
G80 ; mesh bed leveling
G1 Y-3.0 F1000.0 ; go outside print area
G92 E0.0 ; reset extruder
G1 X60.0 E9.0 F1000.0 ; intro line
G1 X100.0 E12.5 F1000.0 ; intro line
G92 E0.0 ; reset extruder
)";
    
    return profile;
}

PrinterProfile PrinterProfileManager::createEnder3V2Profile() {
    PrinterProfile profile;
    
    profile.name = "Creality Ender 3 V2";
    profile.manufacturer = "Creality";
    profile.model = "Ender 3 V2";
    profile.kinematics = KinematicsType::BED_SLINGER;
    profile.firmware = FirmwareType::MARLIN;
    
    // Smaller build volume
    profile.dimensions.bed_size_x = 220.0;
    profile.dimensions.bed_size_y = 220.0;
    profile.dimensions.build_height_z = 250.0;
    
    // Standard temperatures
    profile.temperatures.hotend_max_temp = 260.0;
    profile.temperatures.bed_max_temp = 100.0;
    
    // Bowden extruder with longer retractions
    ExtruderConfig extruder;
    extruder.extruder_type = ExtruderType::BOWDEN;
    extruder.retraction_distance = 5.0;  // Longer for Bowden
    extruder.retraction_speed = 45.0;
    profile.extruders.push_back(extruder);
    
    // Manual bed leveling (base model)
    profile.bed_leveling.sensor_type = BedLevelingSensorType::NONE;
    profile.bed_leveling.auto_bed_leveling = false;
    profile.bed_leveling.bed_surface = BedSurfaceType::GLASS;
    
    return profile;
}

PrinterProfile PrinterProfileManager::createVoronV24Profile() {
    PrinterProfile profile;
    
    profile.name = "Voron V2.4 350mm";
    profile.manufacturer = "Voron Design";
    profile.model = "V2.4";
    profile.kinematics = KinematicsType::CORE_XY;
    profile.firmware = FirmwareType::KLIPPER;
    
    // Large enclosed build volume
    profile.dimensions.bed_size_x = 350.0;
    profile.dimensions.bed_size_y = 350.0;
    profile.dimensions.build_height_z = 350.0;
    profile.dimensions.max_feedrate_x = 500.0;  // High speed capability
    profile.dimensions.max_feedrate_y = 500.0;
    profile.dimensions.max_acceleration_x = 10000.0;
    profile.dimensions.max_acceleration_y = 10000.0;
    
    // High temperature capability
    profile.temperatures.hotend_max_temp = 350.0;
    profile.temperatures.bed_max_temp = 120.0;
    profile.temperatures.has_heated_chamber = true;
    profile.temperatures.chamber_max_temp = 65.0;
    
    // Direct drive extruder
    ExtruderConfig extruder;
    extruder.extruder_type = ExtruderType::DIRECT_DRIVE;
    extruder.retraction_distance = 0.5;  // Very short for direct drive
    extruder.retraction_speed = 35.0;
    extruder.supports_pressure_advance = true;
    profile.extruders.push_back(extruder);
    
    // Advanced bed leveling
    profile.bed_leveling.sensor_type = BedLevelingSensorType::INDUCTIVE;
    profile.bed_leveling.auto_bed_leveling = true;
    profile.bed_leveling.mesh_points_x = 7;
    profile.bed_leveling.mesh_points_y = 7;
    
    // Premium features
    profile.advanced_features.has_enclosure = true;
    profile.advanced_features.chamber_lighting = true;
    profile.advanced_features.air_filtration = true;
    profile.advanced_features.input_shaping = true;
    profile.advanced_features.resonance_compensation = true;
    
    return profile;
}

PrinterProfile PrinterProfileManager::createBambuLabX1CarbonProfile() {
    PrinterProfile profile;
    
    profile.name = "Bambu Lab X1 Carbon";
    profile.manufacturer = "Bambu Lab";
    profile.model = "X1 Carbon";
    profile.kinematics = KinematicsType::CORE_XY;
    profile.firmware = FirmwareType::BAMBU_LAB;
    
    // Build volume
    profile.dimensions.bed_size_x = 256.0;
    profile.dimensions.bed_size_y = 256.0;
    profile.dimensions.build_height_z = 256.0;
    
    // High performance specs
    profile.dimensions.max_feedrate_x = 500.0;
    profile.dimensions.max_feedrate_y = 500.0;
    profile.dimensions.print_speed_max = 500.0;  // Very high speed
    
    // Advanced temperatures
    profile.temperatures.hotend_max_temp = 300.0;
    profile.temperatures.bed_max_temp = 120.0;
    profile.temperatures.has_heated_chamber = true;
    profile.temperatures.chamber_max_temp = 65.0;
    
    // Direct drive with AMS
    ExtruderConfig extruder;
    extruder.extruder_type = ExtruderType::DIRECT_DRIVE;
    extruder.retraction_distance = 0.8;
    profile.extruders.push_back(extruder);
    profile.mmu_system = MultiMaterialSystemType::BAMBU_AMS;
    
    // LiDAR bed leveling
    profile.bed_leveling.sensor_type = BedLevelingSensorType::LASER;
    profile.bed_leveling.auto_bed_leveling = true;
    profile.bed_leveling.mesh_points_x = 11;
    profile.bed_leveling.mesh_points_y = 11;
    profile.bed_leveling.bed_surface = BedSurfaceType::TEXTURED_PEI;
    
    // All the premium features
    profile.advanced_features.has_enclosure = true;
    profile.advanced_features.chamber_lighting = true;
    profile.advanced_features.air_filtration = true;
    profile.advanced_features.filament_runout_sensor = true;
    profile.advanced_features.power_loss_recovery = true;
    profile.advanced_features.has_camera = true;
    profile.advanced_features.vibration_monitoring = true;
    
    return profile;
}

PrinterProfile PrinterProfileManager::createPrusaXLProfile() {
    PrinterProfile profile;
    
    profile.name = "Prusa XL 5-Tool";
    profile.manufacturer = "Prusa Research";
    profile.model = "XL";
    profile.kinematics = KinematicsType::CORE_XY;
    profile.firmware = FirmwareType::PRUSA;
    
    // Large build volume
    profile.dimensions.bed_size_x = 360.0;
    profile.dimensions.bed_size_y = 360.0;
    profile.dimensions.build_height_z = 360.0;
    
    // Multi-tool configuration (5 extruders)
    profile.active_extruders = 5;
    for (int i = 0; i < 5; ++i) {
        ExtruderConfig extruder;
        extruder.extruder_index = i;
        extruder.extruder_type = ExtruderType::DIRECT_DRIVE;
        extruder.retraction_distance = 0.8;
        extruder.offset_x = i * 18.0;  // Tool offsets
        profile.extruders.push_back(extruder);
    }
    profile.mmu_system = MultiMaterialSystemType::PRUSA_XL_CHANGER;
    
    // Advanced bed leveling with load cell
    profile.bed_leveling.sensor_type = BedLevelingSensorType::STRAIN_GAUGE;
    profile.bed_leveling.auto_bed_leveling = true;
    profile.bed_leveling.mesh_points_x = 7;
    profile.bed_leveling.mesh_points_y = 7;
    
    return profile;
}

std::string PrinterProfileManager::generateStartGcode(const PrinterProfile& profile, const std::unordered_map<std::string, double>& variables) {
    std::string gcode = profile.start_gcode;
    
    // Replace temperature placeholders
    auto replace_placeholder = [&](const std::string& placeholder, double value) {
        std::string placeholder_str = "[" + placeholder + "]";
        std::string value_str = std::to_string(static_cast<int>(value));
        size_t pos = 0;
        while ((pos = gcode.find(placeholder_str, pos)) != std::string::npos) {
            gcode.replace(pos, placeholder_str.length(), value_str);
            pos += value_str.length();
        }
    };
    
    // Replace common variables
    if (variables.find("first_layer_temperature") != variables.end()) {
        replace_placeholder("first_layer_temperature", variables.at("first_layer_temperature"));
    }
    if (variables.find("first_layer_bed_temperature") != variables.end()) {
        replace_placeholder("first_layer_bed_temperature", variables.at("first_layer_bed_temperature"));
    }
    
    // Add firmware-specific initialization
    std::string firmware_init = "";
    switch (profile.firmware) {
        case FirmwareType::KLIPPER:
            firmware_init = generateKlipperGcode(profile, "start");
            break;
        case FirmwareType::BAMBU_LAB:
            firmware_init = generateBambuLabGcode(profile, "start");
            break;
        case FirmwareType::MARLIN:
            firmware_init = generateMarlinGcode(profile, "start");
            break;
        default:
            break;
    }
    
    return firmware_init + "\n" + gcode;
}

std::string PrinterProfileManager::generateKlipperGcode(const PrinterProfile& profile, const std::string& gcode_type) {
    if (gcode_type == "start") {
        std::stringstream ss;
        ss << "; Klipper start sequence\n";
        ss << "SET_PRINT_STATS_INFO TOTAL_LAYER=[total_layer_count]\n";
        
        if (profile.advanced_features.input_shaping) {
            ss << "SET_INPUT_SHAPER SHAPER_FREQ_X=59.2 SHAPER_FREQ_Y=35.4\n";
        }
        
        if (profile.bed_leveling.auto_bed_leveling) {
            ss << "BED_MESH_CALIBRATE\n";
        }
        
        return ss.str();
    }
    return "";
}

std::string PrinterProfileManager::generateBambuLabGcode(const PrinterProfile& profile, const std::string& gcode_type) {
    if (gcode_type == "start") {
        std::stringstream ss;
        ss << "; Bambu Lab start sequence\n";
        ss << "M1002 judge_flag timelapse_record_flag\n";
        ss << "M1002 gcode_claim_action : 0\n";
        
        if (profile.mmu_system == MultiMaterialSystemType::BAMBU_AMS) {
            ss << "M620 S[initial_tool]A\n";  // AMS initialization
        }
        
        return ss.str();
    }
    return "";
}

std::string PrinterProfileManager::generateMarlinGcode(const PrinterProfile& profile, const std::string& gcode_type) {
    if (gcode_type == "start") {
        std::stringstream ss;
        ss << "; Marlin start sequence\n";
        ss << "G90 ; absolute coordinates\n";
        ss << "M83 ; relative extruder mode\n";
        
        if (profile.bed_leveling.auto_bed_leveling) {
            switch (profile.bed_leveling.sensor_type) {
                case BedLevelingSensorType::BLTOUCH:
                    ss << "G29 ; auto bed leveling\n";
                    break;
                default:
                    ss << "G28 ; home all axes\n";
                    break;
            }
        }
        
        return ss.str();
    }
    return "";
}

std::vector<std::string> PrinterCapabilityAnalyzer::getSupportedFeatures(const PrinterProfile& profile) {
    std::vector<std::string> features;
    
    // Basic capabilities
    features.push_back("basic_printing");
    
    // Multi-material
    if (profile.mmu_system != MultiMaterialSystemType::NONE) {
        features.push_back("multi_material");
        if (profile.mmu_system == MultiMaterialSystemType::BAMBU_AMS ||
            profile.mmu_system == MultiMaterialSystemType::PRUSA_XL_CHANGER) {
            features.push_back("automatic_tool_change");
        }
    }
    
    // High temperature materials
    if (profile.temperatures.hotend_max_temp >= 280.0) {
        features.push_back("high_temp_materials");
        features.push_back("abs_printing");
        features.push_back("petg_printing");
    }
    if (profile.temperatures.hotend_max_temp >= 350.0) {
        features.push_back("peek_printing");
        features.push_back("pei_printing");
    }
    
    // Enclosed printing
    if (profile.advanced_features.has_enclosure) {
        features.push_back("enclosed_printing");
        features.push_back("warping_control");
        if (profile.temperatures.has_heated_chamber) {
            features.push_back("chamber_heating");
        }
    }
    
    // Precision features
    if (profile.dimensions.layer_height_min <= 0.1) {
        features.push_back("high_resolution");
    }
    if (profile.dimensions.print_speed_max >= 200.0) {
        features.push_back("high_speed_printing");
    }
    
    // Advanced features
    if (profile.advanced_features.input_shaping) {
        features.push_back("vibration_compensation");
    }
    if (profile.bed_leveling.auto_bed_leveling) {
        features.push_back("auto_bed_leveling");
    }
    if (profile.advanced_features.filament_runout_sensor) {
        features.push_back("filament_monitoring");
    }
    
    return features;
}

bool PrinterCapabilityAnalyzer::supportsFeature(const PrinterProfile& profile, const std::string& feature) {
    auto features = getSupportedFeatures(profile);
    return std::find(features.begin(), features.end(), feature) != features.end();
}

std::unordered_map<std::string, double> PrinterCapabilityAnalyzer::getOptimalSettings(const PrinterProfile& profile, const std::string& material) {
    std::unordered_map<std::string, double> settings;
    
    // Base settings on printer capabilities
    settings["layer_height"] = std::min(0.2, profile.dimensions.layer_height_max * 0.8);
    settings["print_speed"] = profile.dimensions.print_speed_max * 0.7; // Conservative speed
    settings["travel_speed"] = profile.dimensions.travel_speed_max * 0.9;
    
    // Extruder-specific settings
    if (!profile.extruders.empty()) {
        const auto& extruder = profile.extruders[0];
        settings["retraction_distance"] = extruder.retraction_distance;
        settings["retraction_speed"] = extruder.retraction_speed;
        
        if (extruder.supports_linear_advance) {
            settings["linear_advance_k"] = extruder.linear_advance_k;
        }
        if (extruder.supports_pressure_advance) {
            settings["pressure_advance"] = extruder.pressure_advance;
        }
    }
    
    // Kinematics optimizations
    switch (profile.kinematics) {
        case KinematicsType::DELTA:
            settings["print_speed"] *= 0.8;  // Deltas prefer slower speeds
            break;
        case KinematicsType::CORE_XY:
            settings["print_speed"] *= 1.2;  // CoreXY can handle higher speeds
            break;
        case KinematicsType::BED_SLINGER:
            settings["y_axis_speed_factor"] = 0.8;  // Slower Y movement for bed slingers
            break;
        default:
            break;
    }
    
    // Material-specific adjustments
    if (material == "PLA") {
        settings["temperature"] = 210.0;
        settings["bed_temperature"] = 60.0;
        settings["cooling_fan_speed"] = 100.0;
    } else if (material == "ABS") {
        settings["temperature"] = 250.0;
        settings["bed_temperature"] = 90.0;
        settings["cooling_fan_speed"] = 30.0;
        if (!profile.advanced_features.has_enclosure) {
            settings["print_speed"] *= 0.8;  // Slower without enclosure
        }
    } else if (material == "PETG") {
        settings["temperature"] = 235.0;
        settings["bed_temperature"] = 75.0;
        settings["cooling_fan_speed"] = 50.0;
        settings["retraction_distance"] *= 0.8;  // Less retraction for PETG
    }
    
    return settings;
}

std::vector<std::string> PrinterProfileManager::getProfileNames() const {
    std::vector<std::string> names;
    for (const auto& profile : profiles_) {
        names.push_back(profile->name);
    }
    return names;
}

PrinterProfile* PrinterProfileManager::getProfile(const std::string& name) {
    for (auto& profile : profiles_) {
        if (profile->name == name) {
            return profile.get();
        }
    }
    return nullptr;
}

void PrinterProfileManager::setActiveProfile(const std::string& name) {
    auto* profile = getProfile(name);
    if (profile) {
        active_profile_ = profile;
    }
}

} // namespace printer
} // namespace mako