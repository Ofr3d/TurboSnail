#include "mode_manager.hpp"
#include "../core/utils/logging.hpp"
#include <algorithm>
#include <sstream>

namespace mako {
namespace ui {

ModeManager::ModeManager() 
    : current_mode_(InterfaceMode::SIMPLE) {
    initialize_default_settings();
}

void ModeManager::set_interface_mode(InterfaceMode mode) {
    InterfaceMode old_mode = current_mode_;
    
    if (old_mode != mode) {
        // Sync settings before switching
        sync_mode_settings();
        
        current_mode_ = mode;
        
        // Notify callback of mode change
        notify_mode_change(old_mode, mode);
        
        core::utils::Logger::info("Interface mode changed from {} to {}", 
                                static_cast<int>(old_mode), 
                                static_cast<int>(mode));
    }
}

InterfaceMode ModeManager::get_interface_mode() const {
    return current_mode_;
}

bool ModeManager::is_simple_mode() const {
    return current_mode_ == InterfaceMode::SIMPLE;
}

bool ModeManager::is_expert_mode() const {
    return current_mode_ == InterfaceMode::EXPERT;
}

const SimpleModeSettings& ModeManager::get_simple_settings() const {
    return simple_settings_;
}

void ModeManager::set_simple_settings(const SimpleModeSettings& settings) {
    simple_settings_ = settings;
    notify_setting_change("simple_settings");
}

void ModeManager::set_quality_preset(QualityPreset preset) {
    simple_settings_.quality_preset = preset;
    apply_quality_preset_to_simple(preset);
    notify_setting_change("quality_preset");
}

void ModeManager::set_simple_material(const std::string& material) {
    simple_settings_.material_type = material;
    notify_setting_change("material_type");
}

void ModeManager::set_simple_printer(const std::string& profile_name) {
    simple_settings_.selected_printer_profile = profile_name;
    notify_setting_change("printer_profile");
}

void ModeManager::set_simple_infill(int percentage) {
    simple_settings_.infill_percentage = std::clamp(percentage, 0, 100);
    notify_setting_change("infill_percentage");
}

void ModeManager::set_simple_supports(bool enable) {
    simple_settings_.enable_supports = enable;
    notify_setting_change("enable_supports");
}

void ModeManager::set_simple_ai_optimization(bool enable) {
    simple_settings_.enable_ai_optimization = enable;
    notify_setting_change("enable_ai_optimization");
}

const ExpertModeSettings& ModeManager::get_expert_settings() const {
    return expert_settings_;
}

void ModeManager::set_expert_settings(const ExpertModeSettings& settings) {
    expert_settings_ = settings;
    notify_setting_change("expert_settings");
}

const printers::PrinterProfile& ModeManager::get_expert_printer_profile() const {
    return expert_settings_.printer_profile;
}

void ModeManager::set_expert_printer_profile(const printers::PrinterProfile& profile) {
    expert_settings_.printer_profile = profile;
    notify_setting_change("printer_profile");
}

const ExpertModeSettings::AlgorithmSettings& ModeManager::get_algorithm_settings() const {
    return expert_settings_.algorithms;
}

void ModeManager::set_algorithm_settings(const ExpertModeSettings::AlgorithmSettings& settings) {
    expert_settings_.algorithms = settings;
    notify_setting_change("algorithm_settings");
}

const ExpertModeSettings::AISettings& ModeManager::get_ai_settings() const {
    return expert_settings_.ai;
}

void ModeManager::set_ai_settings(const ExpertModeSettings::AISettings& settings) {
    expert_settings_.ai = settings;
    notify_setting_change("ai_settings");
}

ExpertModeSettings ModeManager::convert_simple_to_expert() const {
    ExpertModeSettings expert;
    
    // Load printer profile from database
    // TODO: Integration with printer database
    // expert.printer_profile = printer_db.get_profile(simple_settings_.selected_printer_profile);
    
    // Convert quality preset to detailed settings
    apply_quality_preset_to_expert(simple_settings_.quality_preset);
    
    // Material settings
    expert.material.material_type = simple_settings_.material_type;
    
    // Set temperatures based on material
    if (simple_settings_.material_type == "PLA") {
        expert.nozzle_temperature = 210;
        expert.bed_temperature = 60;
        expert.first_layer_nozzle_temp = 215;
        expert.first_layer_bed_temp = 65;
    } else if (simple_settings_.material_type == "ABS") {
        expert.nozzle_temperature = 250;
        expert.bed_temperature = 100;
        expert.first_layer_nozzle_temp = 255;
        expert.first_layer_bed_temp = 105;
    } else if (simple_settings_.material_type == "PETG") {
        expert.nozzle_temperature = 235;
        expert.bed_temperature = 80;
        expert.first_layer_nozzle_temp = 240;
        expert.first_layer_bed_temp = 85;
    }
    
    // Infill settings
    expert.infill_density = simple_settings_.infill_percentage / 100.0;
    
    // Support settings
    expert.enable_support_material = simple_settings_.enable_supports;
    
    // AI settings
    expert.ai.enable_genetic_optimization = simple_settings_.enable_ai_optimization;
    expert.ai.enable_neural_prediction = simple_settings_.enable_ai_optimization;
    expert.ai.enable_reinforcement_learning = simple_settings_.enable_ai_optimization;
    
    // Algorithm settings
    expert.algorithms.enable_smart_width_distribution = simple_settings_.enable_ai_optimization;
    expert.algorithms.enable_tsinghua_pathfinding = simple_settings_.enable_ai_optimization;
    expert.algorithms.enable_critical_zone_enhancement = simple_settings_.enable_ai_optimization;
    
    return expert;
}

SimpleModeSettings ModeManager::convert_expert_to_simple() const {
    SimpleModeSettings simple;
    
    // Printer profile
    simple.selected_printer_profile = expert_settings_.printer_profile.model_name;
    
    // Material
    simple.material.material_type = expert_settings_.material.material_type;
    
    // Determine quality preset from layer height and speeds
    if (expert_settings_.layer_height >= 0.3) {
        simple.quality_preset = QualityPreset::DRAFT;
    } else if (expert_settings_.layer_height >= 0.2) {
        simple.quality_preset = QualityPreset::STANDARD;
    } else if (expert_settings_.layer_height >= 0.15) {
        simple.quality_preset = QualityPreset::FINE;
    } else {
        simple.quality_preset = QualityPreset::ULTRA_FINE;
    }
    
    // Infill percentage
    simple.infill_percentage = static_cast<int>(expert_settings_.infill_density * 100);
    
    // Supports
    simple.enable_supports = expert_settings_.enable_support_material;
    
    // AI optimization (if any AI features are enabled)
    simple.enable_ai_optimization = expert_settings_.ai.enable_genetic_optimization ||
                                   expert_settings_.ai.enable_neural_prediction ||
                                   expert_settings_.ai.enable_reinforcement_learning ||
                                   expert_settings_.algorithms.enable_smart_width_distribution ||
                                   expert_settings_.algorithms.enable_tsinghua_pathfinding ||
                                   expert_settings_.algorithms.enable_critical_zone_enhancement;
    
    return simple;
}

void ModeManager::sync_mode_settings() {
    if (current_mode_ == InterfaceMode::SIMPLE) {
        // Convert simple settings to expert for consistency
        expert_settings_ = convert_simple_to_expert();
    } else {
        // Convert expert settings to simple for consistency
        simple_settings_ = convert_expert_to_simple();
    }
}

std::vector<std::string> ModeManager::get_quality_preset_names() const {
    return {
        "Draft (Fast)",
        "Standard (Balanced)", 
        "Fine (High Quality)",
        "Ultra Fine (Maximum Quality)"
    };
}

std::string ModeManager::get_quality_preset_description(QualityPreset preset) const {
    switch (preset) {
        case QualityPreset::DRAFT:
            return "Fast printing with 0.3mm layers. Good for prototypes and rough models.";
        case QualityPreset::STANDARD:
            return "Balanced speed and quality with 0.2mm layers. Best for most prints.";
        case QualityPreset::FINE:
            return "High quality with 0.15mm layers. Slower but smoother surfaces.";
        case QualityPreset::ULTRA_FINE:
            return "Maximum quality with 0.1mm layers. Very slow but excellent detail.";
        default:
            return "Unknown preset";
    }
}

std::unordered_map<std::string, double> ModeManager::load_quality_preset_parameters(QualityPreset preset) const {
    std::unordered_map<std::string, double> params;
    
    switch (preset) {
        case QualityPreset::DRAFT:
            params["layer_height"] = 0.3;
            params["outer_perimeter_speed"] = 60;
            params["inner_perimeter_speed"] = 80;
            params["infill_speed"] = 100;
            params["top_solid_speed"] = 50;
            break;
            
        case QualityPreset::STANDARD:
            params["layer_height"] = 0.2;
            params["outer_perimeter_speed"] = 50;
            params["inner_perimeter_speed"] = 60;
            params["infill_speed"] = 80;
            params["top_solid_speed"] = 40;
            break;
            
        case QualityPreset::FINE:
            params["layer_height"] = 0.15;
            params["outer_perimeter_speed"] = 40;
            params["inner_perimeter_speed"] = 50;
            params["infill_speed"] = 60;
            params["top_solid_speed"] = 30;
            break;
            
        case QualityPreset::ULTRA_FINE:
            params["layer_height"] = 0.1;
            params["outer_perimeter_speed"] = 30;
            params["inner_perimeter_speed"] = 40;
            params["infill_speed"] = 50;
            params["top_solid_speed"] = 20;
            break;
    }
    
    return params;
}

std::vector<std::string> ModeManager::get_visible_settings() const {
    std::vector<std::string> visible;
    
    if (current_mode_ == InterfaceMode::SIMPLE) {
        visible = {
            "printer_profile",
            "material_type",
            "quality_preset",
            "infill_percentage",
            "enable_supports",
            "enable_ai_optimization"
        };
    } else {
        visible = {
            "printer_profile",
            "layer_height",
            "first_layer_height",
            "nozzle_diameter",
            "extrusion_width",
            "nozzle_temperature",
            "bed_temperature",
            "first_layer_nozzle_temp",
            "first_layer_bed_temp",
            "outer_perimeter_speed",
            "inner_perimeter_speed",
            "infill_speed",
            "top_solid_speed",
            "support_speed",
            "travel_speed",
            "perimeter_count",
            "top_layers",
            "bottom_layers",
            "infill_density",
            "infill_pattern",
            "enable_support_material",
            "support_threshold",
            "support_pattern",
            "support_density",
            "algorithm_settings",
            "ai_settings",
            "material_settings",
            "bed_settings"
        };
    }
    
    return visible;
}

bool ModeManager::is_setting_visible(const std::string& setting_name) const {
    auto visible = get_visible_settings();
    return std::find(visible.begin(), visible.end(), setting_name) != visible.end();
}

std::string ModeManager::get_setting_display_value(const std::string& setting_name) const {
    std::stringstream ss;
    
    if (current_mode_ == InterfaceMode::SIMPLE) {
        if (setting_name == "printer_profile") {
            return simple_settings_.selected_printer_profile;
        } else if (setting_name == "material_type") {
            return simple_settings_.material_type;
        } else if (setting_name == "quality_preset") {
            auto names = get_quality_preset_names();
            return names[static_cast<int>(simple_settings_.quality_preset)];
        } else if (setting_name == "infill_percentage") {
            ss << simple_settings_.infill_percentage << "%";
            return ss.str();
        } else if (setting_name == "enable_supports") {
            return simple_settings_.enable_supports ? "Enabled" : "Disabled";
        } else if (setting_name == "enable_ai_optimization") {
            return simple_settings_.enable_ai_optimization ? "Enabled" : "Disabled";
        }
    } else {
        if (setting_name == "layer_height") {
            ss << expert_settings_.layer_height << "mm";
            return ss.str();
        } else if (setting_name == "nozzle_temperature") {
            ss << expert_settings_.nozzle_temperature << "°C";
            return ss.str();
        } else if (setting_name == "bed_temperature") {
            ss << expert_settings_.bed_temperature << "°C";
            return ss.str();
        } else if (setting_name == "infill_density") {
            ss << (expert_settings_.infill_density * 100) << "%";
            return ss.str();
        }
        // ... Add more expert settings as needed
    }
    
    return "Unknown";
}

bool ModeManager::set_setting_from_string(const std::string& setting_name, const std::string& value) {
    try {
        if (current_mode_ == InterfaceMode::SIMPLE) {
            if (setting_name == "material_type") {
                set_simple_material(value);
                return true;
            } else if (setting_name == "infill_percentage") {
                int percentage = std::stoi(value);
                set_simple_infill(percentage);
                return true;
            } else if (setting_name == "enable_supports") {
                bool enable = (value == "true" || value == "Enabled" || value == "1");
                set_simple_supports(enable);
                return true;
            } else if (setting_name == "enable_ai_optimization") {
                bool enable = (value == "true" || value == "Enabled" || value == "1");
                set_simple_ai_optimization(enable);
                return true;
            }
        } else {
            if (setting_name == "layer_height") {
                expert_settings_.layer_height = std::stod(value);
                notify_setting_change("layer_height");
                return true;
            } else if (setting_name == "nozzle_temperature") {
                expert_settings_.nozzle_temperature = std::stoi(value);
                notify_setting_change("nozzle_temperature");
                return true;
            } else if (setting_name == "bed_temperature") {
                expert_settings_.bed_temperature = std::stoi(value);
                notify_setting_change("bed_temperature");
                return true;
            }
            // ... Add more expert settings as needed
        }
    } catch (const std::exception& e) {
        core::utils::Logger::error("Failed to set setting '{}' to '{}': {}", 
                                 setting_name, value, e.what());
        return false;
    }
    
    return false;
}

void ModeManager::set_mode_change_callback(ModeChangeCallback callback) {
    mode_change_callback_ = callback;
}

void ModeManager::set_settings_change_callback(SettingsChangeCallback callback) {
    settings_change_callback_ = callback;
}

void ModeManager::initialize_default_settings() {
    // Initialize simple mode defaults
    simple_settings_.selected_printer_profile = "Prusa i3 MK3S+";
    simple_settings_.material_type = "PLA";
    simple_settings_.quality_preset = QualityPreset::STANDARD;
    simple_settings_.infill_percentage = 20;
    simple_settings_.enable_supports = true;
    simple_settings_.auto_detect_overhangs = true;
    simple_settings_.enable_ai_optimization = true;
    
    // Initialize expert mode defaults
    expert_settings_.layer_height = 0.2;
    expert_settings_.first_layer_height = 0.3;
    expert_settings_.nozzle_diameter = 0.4;
    expert_settings_.extrusion_width = 0.45;
    expert_settings_.nozzle_temperature = 210;
    expert_settings_.bed_temperature = 60;
    expert_settings_.first_layer_nozzle_temp = 215;
    expert_settings_.first_layer_bed_temp = 65;
    
    expert_settings_.outer_perimeter_speed = 50;
    expert_settings_.inner_perimeter_speed = 60;
    expert_settings_.infill_speed = 80;
    expert_settings_.top_solid_speed = 40;
    expert_settings_.support_speed = 50;
    expert_settings_.travel_speed = 150;
    
    expert_settings_.perimeter_count = 2;
    expert_settings_.top_layers = 3;
    expert_settings_.bottom_layers = 3;
    expert_settings_.detect_thin_walls = true;
    expert_settings_.ensure_vertical_shell_thickness = true;
    
    expert_settings_.infill_density = 0.20;
    expert_settings_.infill_pattern = "grid";
    expert_settings_.infill_every_layers = 1;
    expert_settings_.infill_overlap = 0.1;
    
    expert_settings_.enable_support_material = false;
    expert_settings_.support_threshold = 45.0;
    expert_settings_.support_pattern = "rectilinear";
    expert_settings_.support_density = 0.15;
    expert_settings_.support_interface_layers = 3;
    expert_settings_.support_xy_distance = 0.6;
    expert_settings_.support_z_distance = 0.2;
    
    // Initialize algorithm settings
    expert_settings_.algorithms = get_default_algorithm_settings();
    
    // Initialize AI settings
    expert_settings_.ai = get_default_ai_settings();
    
    // Initialize material settings
    expert_settings_.material.material_type = "PLA";
    expert_settings_.material.filament_diameter = 1.75;
    expert_settings_.material.extrusion_multiplier = 1.0;
    expert_settings_.material.linear_advance_factor = 0.0;
    expert_settings_.material.enable_pressure_advance = false;
    
    // Initialize bed settings
    expert_settings_.bed.enable_bed_leveling = true;
    expert_settings_.bed.bed_shape = "rectangular";
    expert_settings_.bed.bed_size_x = 220.0;
    expert_settings_.bed.bed_size_y = 220.0;
    expert_settings_.bed.bed_max_z = 250.0;
    expert_settings_.bed.bed_adhesion_type = "brim";
    expert_settings_.bed.brim_width = 3;
    expert_settings_.bed.skirt_distance = 6.0;
    expert_settings_.bed.skirt_loops = 1;
}

void ModeManager::apply_quality_preset_to_simple(QualityPreset preset) {
    auto params = load_quality_preset_parameters(preset);
    
    // Update hidden advanced settings in simple mode
    simple_settings_.advanced.layer_height = params["layer_height"];
    simple_settings_.advanced.print_speed = static_cast<int>(params["outer_perimeter_speed"]);
    
    // Set temperature based on material
    if (simple_settings_.material_type == "PLA") {
        simple_settings_.advanced.nozzle_temperature = 210;
        simple_settings_.advanced.bed_temperature = 60;
    } else if (simple_settings_.material_type == "ABS") {
        simple_settings_.advanced.nozzle_temperature = 250;
        simple_settings_.advanced.bed_temperature = 100;
    } else if (simple_settings_.material_type == "PETG") {
        simple_settings_.advanced.nozzle_temperature = 235;
        simple_settings_.advanced.bed_temperature = 80;
    }
}

void ModeManager::apply_quality_preset_to_expert(QualityPreset preset) {
    auto params = load_quality_preset_parameters(preset);
    
    expert_settings_.layer_height = params["layer_height"];
    expert_settings_.outer_perimeter_speed = static_cast<int>(params["outer_perimeter_speed"]);
    expert_settings_.inner_perimeter_speed = static_cast<int>(params["inner_perimeter_speed"]);
    expert_settings_.infill_speed = static_cast<int>(params["infill_speed"]);
    expert_settings_.top_solid_speed = static_cast<int>(params["top_solid_speed"]);
}

ExpertModeSettings::AlgorithmSettings ModeManager::get_default_algorithm_settings() const {
    ExpertModeSettings::AlgorithmSettings settings;
    
    settings.enable_smart_width_distribution = true;
    settings.visibility_weight = 0.3;
    settings.optimization_iterations = 50;
    
    settings.enable_tsinghua_pathfinding = true;
    settings.cluster_count = 8;
    settings.optimization_tolerance = 0.01;
    
    settings.enable_critical_zone_enhancement = true;
    settings.width_multiplier = 1.5;
    settings.temperature_boost_factor = 5.0;
    
    return settings;
}

ExpertModeSettings::AISettings ModeManager::get_default_ai_settings() const {
    ExpertModeSettings::AISettings settings;
    
    settings.enable_genetic_optimization = true;
    settings.enable_neural_prediction = true;
    settings.enable_reinforcement_learning = true;
    
    // Initialize genetic algorithm config with defaults
    settings.genetic_config.population_size = 100;
    settings.genetic_config.max_generations = 50;
    settings.genetic_config.crossover_rate = 0.8;
    settings.genetic_config.mutation_rate = 0.1;
    
    settings.quality_prediction_threshold = 0.8;
    settings.enable_real_time_adjustment = true;
    
    settings.exploration_rate = 0.1;
    settings.learning_rate = 0.001;
    
    return settings;
}

void ModeManager::notify_mode_change(InterfaceMode old_mode, InterfaceMode new_mode) {
    if (mode_change_callback_) {
        mode_change_callback_(old_mode, new_mode);
    }
}

void ModeManager::notify_setting_change(const std::string& setting_name) {
    if (settings_change_callback_) {
        settings_change_callback_(setting_name);
    }
}

// UIPanelManager implementation

void UIPanelManager::configure_panel(PanelType panel, const PanelVisibility& config) {
    panel_configs_[panel] = config;
}

std::vector<UIPanelManager::PanelType> UIPanelManager::get_visible_panels(InterfaceMode mode) const {
    std::vector<PanelType> visible_panels;
    
    for (const auto& [panel, config] : panel_configs_) {
        bool should_show = (mode == InterfaceMode::SIMPLE && config.visible_in_simple) ||
                          (mode == InterfaceMode::EXPERT && config.visible_in_expert);
        
        if (should_show) {
            visible_panels.push_back(panel);
        }
    }
    
    // Sort by display order
    std::sort(visible_panels.begin(), visible_panels.end(),
        [this](PanelType a, PanelType b) {
            return panel_configs_.at(a).display_order < panel_configs_.at(b).display_order;
        });
    
    return visible_panels;
}

bool UIPanelManager::is_panel_visible(PanelType panel, InterfaceMode mode) const {
    auto it = panel_configs_.find(panel);
    if (it == panel_configs_.end()) {
        return false;
    }
    
    const PanelVisibility& config = it->second;
    return (mode == InterfaceMode::SIMPLE && config.visible_in_simple) ||
           (mode == InterfaceMode::EXPERT && config.visible_in_expert);
}

void UIPanelManager::initialize_default_panel_configs() {
    // Configure default panel visibility
    configure_panel(PanelType::PRINTER_SELECTION, {true, true, false, false, 0});
    configure_panel(PanelType::MATERIAL_SETTINGS, {true, true, false, false, 1});
    configure_panel(PanelType::QUALITY_SETTINGS, {true, true, false, false, 2});
    configure_panel(PanelType::PRINT_SETTINGS, {true, true, true, false, 3});
    configure_panel(PanelType::ADVANCED_ALGORITHMS, {false, true, true, true, 4});
    configure_panel(PanelType::AI_OPTIMIZATION, {true, true, true, false, 5});
    configure_panel(PanelType::SUPPORT_SETTINGS, {true, true, true, false, 6});
    configure_panel(PanelType::OUTPUT_SETTINGS, {false, true, true, false, 7});
    configure_panel(PanelType::PREVIEW_PANEL, {true, true, false, false, 8});
}

// SettingsValidator implementation

SettingsValidator::ValidationResult SettingsValidator::validate_simple_settings(
    const SimpleModeSettings& settings) const {
    
    ValidationResult result;
    
    // Validate infill percentage
    if (settings.infill_percentage < 0 || settings.infill_percentage > 100) {
        result.errors.push_back("Infill percentage must be between 0 and 100");
        result.is_valid = false;
    }
    
    // Validate material type
    if (settings.material_type.empty()) {
        result.errors.push_back("Material type must be specified");
        result.is_valid = false;
    }
    
    // Validate printer profile
    if (settings.selected_printer_profile.empty()) {
        result.errors.push_back("Printer profile must be selected");
        result.is_valid = false;
    }
    
    // Warnings for unusual settings
    if (settings.infill_percentage > 80) {
        result.warnings.push_back("High infill percentage will increase print time significantly");
    }
    
    if (settings.infill_percentage < 5 && settings.material_type != "TPU") {
        result.warnings.push_back("Very low infill may result in weak prints");
    }
    
    return result;
}

SettingsValidator::ValidationResult SettingsValidator::validate_expert_settings(
    const ExpertModeSettings& settings) const {
    
    ValidationResult result;
    
    // Validate layer height
    if (!validate_layer_settings(settings.layer_height, settings.nozzle_diameter)) {
        result.errors.push_back("Layer height should be between 0.1mm and 80% of nozzle diameter");
        result.is_valid = false;
    }
    
    // Validate temperatures
    if (!validate_temperature_settings(settings.nozzle_temperature, 
                                     settings.bed_temperature, 
                                     settings.material.material_type)) {
        result.errors.push_back("Temperature settings are outside safe range for material");
        result.is_valid = false;
    }
    
    // Validate speeds
    if (!validate_speed_settings(settings)) {
        result.errors.push_back("Speed settings may cause print quality issues");
        result.is_valid = false;
    }
    
    // Additional validations...
    
    return result;
}

std::unordered_map<std::string, double> SettingsValidator::get_recommended_settings(
    const std::string& material,
    const printers::PrinterProfile& printer_profile) const {
    
    std::unordered_map<std::string, double> recommended;
    
    // Material-specific recommendations
    if (material == "PLA") {
        recommended["nozzle_temperature"] = 210;
        recommended["bed_temperature"] = 60;
        recommended["print_speed"] = 50;
    } else if (material == "ABS") {
        recommended["nozzle_temperature"] = 250;
        recommended["bed_temperature"] = 100;
        recommended["print_speed"] = 40;
    } else if (material == "PETG") {
        recommended["nozzle_temperature"] = 235;
        recommended["bed_temperature"] = 80;
        recommended["print_speed"] = 45;
    }
    
    // Printer-specific adjustments based on extruder type
    if (printer_profile.extruder_type == printers::ExtruderType::BOWDEN) {
        recommended["retraction_distance"] = 4.0;
        recommended["retraction_speed"] = 45;
    } else if (printer_profile.extruder_type == printers::ExtruderType::DIRECT_DRIVE) {
        recommended["retraction_distance"] = 1.0;
        recommended["retraction_speed"] = 35;
    }
    
    return recommended;
}

bool SettingsValidator::validate_temperature_settings(int nozzle_temp, int bed_temp, 
                                                    const std::string& material) const {
    // Material-specific temperature ranges
    if (material == "PLA") {
        return (nozzle_temp >= 180 && nozzle_temp <= 230) && 
               (bed_temp >= 0 && bed_temp <= 80);
    } else if (material == "ABS") {
        return (nozzle_temp >= 220 && nozzle_temp <= 280) && 
               (bed_temp >= 60 && bed_temp <= 120);
    } else if (material == "PETG") {
        return (nozzle_temp >= 220 && nozzle_temp <= 260) && 
               (bed_temp >= 60 && bed_temp <= 90);
    }
    
    // Generic safe ranges
    return (nozzle_temp >= 160 && nozzle_temp <= 300) && 
           (bed_temp >= 0 && bed_temp <= 150);
}

bool SettingsValidator::validate_speed_settings(const ExpertModeSettings& settings) const {
    // Check that perimeter speeds are reasonable
    if (settings.outer_perimeter_speed > 80 || settings.outer_perimeter_speed < 10) {
        return false;
    }
    
    // Check that travel speed is not too high
    if (settings.travel_speed > 300) {
        return false;
    }
    
    // Check speed relationships
    if (settings.outer_perimeter_speed > settings.inner_perimeter_speed) {
        return false; // Outer should be slower than inner
    }
    
    return true;
}

bool SettingsValidator::validate_layer_settings(double layer_height, double nozzle_diameter) const {
    return layer_height >= 0.1 && layer_height <= (nozzle_diameter * 0.8);
}

} // namespace ui
} // namespace mako