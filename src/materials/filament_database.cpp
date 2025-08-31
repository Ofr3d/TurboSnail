#include "filament_database.hpp"
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <QtNetwork/QNetworkRequest>
#include <fstream>
#include <algorithm>
#include <cmath>

namespace mako {
namespace materials {

std::vector<FilamentColor> ColorPalette::standard_colors_;

FilamentDatabase::FilamentDatabase(QObject* parent) 
    : QObject(parent)
    , network_manager_(new QNetworkAccessManager(this)) {
    
    // Setup cache directory
    QString app_data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    cache_directory_ = (app_data + "/filament_cache/").toStdString();
    QDir().mkpath(QString::fromStdString(cache_directory_));
    
    connect(network_manager_, &QNetworkAccessManager::finished,
            this, &FilamentDatabase::onWebUpdateFinished);
}

FilamentDatabase::~FilamentDatabase() = default;

bool FilamentDatabase::initialize() {
    // Load manufacturer API endpoints
    loadManufacturerAPIs();
    
    // Load built-in database
    loadBuiltInDatabase();
    
    // Load local cache
    loadLocalDatabase();
    
    // Initialize color palette
    ColorPalette::generateStandardPalette();
    
    return !filaments_.empty();
}

void FilamentDatabase::loadBuiltInDatabase() {
    createCommonFilaments();
    createPrusaFilaments();
    createPolymakerFilaments();
    createElegooFilaments();
    createBambuLabFilaments();
    createHatchboxFilaments();
    createeSUNFilaments();
}

void FilamentDatabase::createCommonFilaments() {
    // Create comprehensive set of common filaments
    
    // Generic PLA profiles
    FilamentSpec generic_pla;
    generic_pla.material_id = "generic_pla_white";
    generic_pla.manufacturer = "Generic";
    generic_pla.material_type = "PLA";
    generic_pla.product_name = "PLA White";
    generic_pla.nozzle_temp_optimal = 210.0;
    generic_pla.bed_temp_optimal = 60.0;
    generic_pla.print_speed_max = 60.0;
    generic_pla.retraction_distance = 2.0;
    generic_pla.fan_speed_max = 100.0;
    generic_pla.color.color_name = "White";
    generic_pla.color.hex_code = "FFFFFF";
    generic_pla.color.red = 255;
    generic_pla.color.green = 255;
    generic_pla.color.blue = 255;
    generic_pla.price_per_kg = 20.0;
    
    addCustomFilament(generic_pla);
    
    // Generic PETG
    FilamentSpec generic_petg;
    generic_petg.material_id = "generic_petg_clear";
    generic_petg.manufacturer = "Generic";
    generic_petg.material_type = "PETG";
    generic_petg.product_name = "PETG Clear";
    generic_petg.nozzle_temp_optimal = 235.0;
    generic_petg.bed_temp_optimal = 75.0;
    generic_petg.print_speed_max = 50.0;
    generic_petg.retraction_distance = 1.5;
    generic_petg.fan_speed_max = 50.0;
    generic_petg.color.color_name = "Clear";
    generic_petg.color.hex_code = "F0F0F0";
    generic_petg.color.is_transparent = true;
    generic_petg.color.opacity = 0.8;
    generic_petg.price_per_kg = 30.0;
    
    addCustomFilament(generic_petg);
    
    // Generic ABS
    FilamentSpec generic_abs;
    generic_abs.material_id = "generic_abs_black";
    generic_abs.manufacturer = "Generic";
    generic_abs.material_type = "ABS";
    generic_abs.product_name = "ABS Black";
    generic_abs.nozzle_temp_optimal = 250.0;
    generic_abs.bed_temp_optimal = 90.0;
    generic_abs.chamber_temp_max = 60.0;
    generic_abs.print_speed_max = 45.0;
    generic_abs.retraction_distance = 2.5;
    generic_abs.fan_speed_max = 30.0;
    generic_abs.requires_enclosure = true;
    generic_abs.color.color_name = "Black";
    generic_abs.color.hex_code = "000000";
    generic_abs.color.red = 0;
    generic_abs.color.green = 0;
    generic_abs.color.blue = 0;
    generic_abs.price_per_kg = 25.0;
    
    addCustomFilament(generic_abs);
}

void FilamentDatabase::createPrusaFilaments() {
    // Prusa PLA profiles with accurate specifications
    FilamentSpec prusa_pla;
    prusa_pla.manufacturer = "Prusa Research";
    prusa_pla.brand_name = "Prusament";
    prusa_pla.material_type = "PLA";
    prusa_pla.nozzle_temp_optimal = 215.0;
    prusa_pla.bed_temp_optimal = 60.0;
    prusa_pla.print_speed_max = 80.0;
    prusa_pla.retraction_distance = 0.8;  // Optimized for Prusa direct drive
    prusa_pla.fan_speed_max = 100.0;
    prusa_pla.price_per_kg = 24.99;
    prusa_pla.data_source = "Manufacturer";
    prusa_pla.verified_data = true;
    
    // Create multiple colors
    std::vector<std::pair<std::string, std::string>> prusa_colors = {
        {"Galaxy Black", "000000"},
        {"Vanilla White", "F8F8F0"},
        {"Prusa Orange", "FF8C00"},
        {"Prussian Blue", "003153"},
        {"Lipstick Red", "DC143C"},
        {"Jungle Green", "228B22"},
        {"Mystic Brown", "8B4513"}
    };
    
    for (const auto& [color_name, hex] : prusa_colors) {
        FilamentSpec variant = prusa_pla;
        variant.material_id = "prusa_pla_" + color_name;
        std::transform(variant.material_id.begin(), variant.material_id.end(), 
                      variant.material_id.begin(), ::tolower);
        std::replace(variant.material_id.begin(), variant.material_id.end(), ' ', '_');
        
        variant.product_name = "Prusament PLA " + color_name;
        variant.color.color_name = color_name;
        variant.color.hex_code = hex;
        auto [r, g, b] = ColorPalette::hexToRgb(hex);
        variant.color.red = r;
        variant.color.green = g;
        variant.color.blue = b;
        
        addCustomFilament(variant);
    }
}

void FilamentDatabase::createBambuLabFilaments() {
    // Bambu Lab PLA-CF (Carbon Fiber)
    FilamentSpec bambu_pla_cf;
    bambu_pla_cf.material_id = "bambu_pla_cf_black";
    bambu_pla_cf.manufacturer = "Bambu Lab";
    bambu_pla_cf.material_type = "PLA-CF";
    bambu_pla_cf.product_name = "PLA-CF Black";
    bambu_pla_cf.nozzle_temp_optimal = 220.0;
    bambu_pla_cf.bed_temp_optimal = 45.0;
    bambu_pla_cf.print_speed_max = 70.0;
    bambu_pla_cf.retraction_distance = 0.5;
    bambu_pla_cf.is_carbon_filled = true;
    bambu_pla_cf.compatible_nozzles = {"hardened steel", "stainless steel"};
    bambu_pla_cf.color.color_name = "Carbon Black";
    bambu_pla_cf.color.hex_code = "1C1C1C";
    bambu_pla_cf.color.finish = FilamentColor::Finish::TEXTURED;
    bambu_pla_cf.price_per_kg = 89.99;
    
    addCustomFilament(bambu_pla_cf);
    
    // Bambu Lab PAHT-CF (High Temperature Carbon Fiber)
    FilamentSpec bambu_paht_cf;
    bambu_paht_cf.material_id = "bambu_paht_cf_black";
    bambu_paht_cf.manufacturer = "Bambu Lab";
    bambu_paht_cf.material_type = "PAHT-CF";
    bambu_paht_cf.product_name = "PAHT-CF Black";
    bambu_paht_cf.nozzle_temp_optimal = 280.0;
    bambu_paht_cf.bed_temp_optimal = 90.0;
    bambu_paht_cf.chamber_temp_max = 60.0;
    bambu_paht_cf.requires_enclosure = true;
    bambu_paht_cf.requires_heated_chamber = true;
    bambu_paht_cf.is_carbon_filled = true;
    bambu_paht_cf.compatible_nozzles = {"hardened steel"};
    bambu_paht_cf.price_per_kg = 149.99;
    
    addCustomFilament(bambu_paht_cf);
}

void FilamentDatabase::createPolymakerFilaments() {
    // PolyLite PLA with wide color range
    FilamentSpec polymaker_pla;
    polymaker_pla.manufacturer = "Polymaker";
    polymaker_pla.brand_name = "PolyLite";
    polymaker_pla.material_type = "PLA";
    polymaker_pla.nozzle_temp_optimal = 210.0;
    polymaker_pla.bed_temp_optimal = 25.0;  // No heated bed required
    polymaker_pla.print_speed_max = 60.0;
    polymaker_pla.retraction_distance = 1.0;
    polymaker_pla.price_per_kg = 29.99;
    
    // Create silk PLA variants
    std::vector<std::pair<std::string, std::string>> silk_colors = {
        {"Silk Gold", "FFD700"},
        {"Silk Silver", "C0C0C0"},
        {"Silk Copper", "B87333"},
        {"Silk Purple", "8A2BE2"},
        {"Silk Blue", "4169E1"}
    };
    
    for (const auto& [color_name, hex] : silk_colors) {
        FilamentSpec variant = polymaker_pla;
        variant.material_id = "polymaker_silk_" + color_name;
        std::transform(variant.material_id.begin(), variant.material_id.end(),
                      variant.material_id.begin(), ::tolower);
        std::replace(variant.material_id.begin(), variant.material_id.end(), ' ', '_');
        
        variant.product_name = "PolyLite PLA " + color_name;
        variant.color.color_name = color_name;
        variant.color.hex_code = hex;
        variant.color.finish = FilamentColor::Finish::SILK;
        variant.color.is_metallic = (color_name.find("Gold") != std::string::npos ||
                                   color_name.find("Silver") != std::string::npos ||
                                   color_name.find("Copper") != std::string::npos);
        
        addCustomFilament(variant);
    }
}

std::vector<FilamentColor> ColorPalette::generateStandardPalette() {
    if (standard_colors_.empty()) {
        initializeStandardColors();
    }
    return standard_colors_;
}

void ColorPalette::initializeStandardColors() {
    standard_colors_.clear();
    
    // Basic colors
    struct BasicColor {
        std::string name;
        std::string hex;
        FilamentColor::Finish finish;
    };
    
    std::vector<BasicColor> basic_colors = {
        // Standard colors
        {"White", "FFFFFF", FilamentColor::Finish::MATTE},
        {"Black", "000000", FilamentColor::Finish::MATTE},
        {"Red", "FF0000", FilamentColor::Finish::MATTE},
        {"Green", "00FF00", FilamentColor::Finish::MATTE},
        {"Blue", "0000FF", FilamentColor::Finish::MATTE},
        {"Yellow", "FFFF00", FilamentColor::Finish::MATTE},
        {"Cyan", "00FFFF", FilamentColor::Finish::MATTE},
        {"Magenta", "FF00FF", FilamentColor::Finish::MATTE},
        {"Orange", "FFA500", FilamentColor::Finish::MATTE},
        {"Purple", "800080", FilamentColor::Finish::MATTE},
        
        // Pastel colors
        {"Light Pink", "FFB6C1", FilamentColor::Finish::MATTE},
        {"Light Blue", "ADD8E6", FilamentColor::Finish::MATTE},
        {"Light Green", "90EE90", FilamentColor::Finish::MATTE},
        {"Light Yellow", "FFFFE0", FilamentColor::Finish::MATTE},
        {"Lavender", "E6E6FA", FilamentColor::Finish::MATTE},
        
        // Metallic colors
        {"Gold", "FFD700", FilamentColor::Finish::METALLIC},
        {"Silver", "C0C0C0", FilamentColor::Finish::METALLIC},
        {"Copper", "B87333", FilamentColor::Finish::METALLIC},
        {"Bronze", "CD7F32", FilamentColor::Finish::METALLIC},
        {"Rose Gold", "E8B4B8", FilamentColor::Finish::METALLIC},
        
        // Silk colors
        {"Silk Red", "DC143C", FilamentColor::Finish::SILK},
        {"Silk Blue", "4169E1", FilamentColor::Finish::SILK},
        {"Silk Green", "228B22", FilamentColor::Finish::SILK},
        {"Silk Purple", "8A2BE2", FilamentColor::Finish::SILK},
        {"Silk Orange", "FF8C00", FilamentColor::Finish::SILK},
        
        // Transparent colors
        {"Clear", "F0F0F0", FilamentColor::Finish::GLOSSY},
        {"Translucent Red", "FF6B6B", FilamentColor::Finish::GLOSSY},
        {"Translucent Blue", "6BB6FF", FilamentColor::Finish::GLOSSY},
        {"Translucent Green", "6BFF6B", FilamentColor::Finish::GLOSSY},
        
        // Wood and stone textures
        {"Wood Brown", "8B4513", FilamentColor::Finish::TEXTURED},
        {"Bamboo", "DEB887", FilamentColor::Finish::TEXTURED},
        {"Stone Gray", "708090", FilamentColor::Finish::TEXTURED},
        {"Marble White", "F8F8FF", FilamentColor::Finish::TEXTURED}
    };
    
    for (const auto& basic : basic_colors) {
        FilamentColor color;
        color.color_name = basic.name;
        color.hex_code = basic.hex;
        color.finish = basic.finish;
        
        auto [r, g, b] = hexToRgb(basic.hex);
        color.red = r;
        color.green = g;
        color.blue = b;
        
        // Set special properties based on name
        color.is_transparent = (basic.name.find("Translucent") != std::string::npos ||
                              basic.name.find("Clear") != std::string::npos);
        color.is_metallic = (basic.finish == FilamentColor::Finish::METALLIC);
        color.is_wood_filled = (basic.name.find("Wood") != std::string::npos ||
                              basic.name.find("Bamboo") != std::string::npos);
        
        if (color.is_transparent) {
            color.opacity = 0.7;
        }
        
        standard_colors_.push_back(color);
    }
}

std::vector<FilamentColor> ColorPalette::generateTransitionColors(
    const FilamentColor& start_color, const FilamentColor& end_color, int steps) {
    
    std::vector<FilamentColor> transitions;
    
    for (int i = 0; i <= steps; ++i) {
        double ratio = static_cast<double>(i) / steps;
        
        FilamentColor transition;
        transition.red = static_cast<int>(start_color.red * (1.0 - ratio) + end_color.red * ratio);
        transition.green = static_cast<int>(start_color.green * (1.0 - ratio) + end_color.green * ratio);
        transition.blue = static_cast<int>(start_color.blue * (1.0 - ratio) + end_color.blue * ratio);
        transition.hex_code = rgbToHex(transition.red, transition.green, transition.blue);
        
        transition.color_name = start_color.color_name + " to " + end_color.color_name + 
                               " " + std::to_string(i + 1) + "/" + std::to_string(steps + 1);
        
        // Interpolate other properties
        transition.opacity = start_color.opacity * (1.0 - ratio) + end_color.opacity * ratio;
        transition.gloss_level = start_color.gloss_level * (1.0 - ratio) + end_color.gloss_level * ratio;
        
        // Take finish from start color
        transition.finish = start_color.finish;
        
        transitions.push_back(transition);
    }
    
    return transitions;
}

std::string ColorPalette::rgbToHex(int red, int green, int blue) {
    char hex[7];
    snprintf(hex, sizeof(hex), "%02X%02X%02X", 
            std::clamp(red, 0, 255),
            std::clamp(green, 0, 255), 
            std::clamp(blue, 0, 255));
    return std::string(hex);
}

std::tuple<int, int, int> ColorPalette::hexToRgb(const std::string& hex) {
    std::string clean_hex = hex;
    if (clean_hex[0] == '#') {
        clean_hex = clean_hex.substr(1);
    }
    
    if (clean_hex.length() != 6) {
        return {0, 0, 0};
    }
    
    int red = std::stoi(clean_hex.substr(0, 2), nullptr, 16);
    int green = std::stoi(clean_hex.substr(2, 2), nullptr, 16);
    int blue = std::stoi(clean_hex.substr(4, 2), nullptr, 16);
    
    return {red, green, blue};
}

void FilamentDatabase::addCustomFilament(const FilamentSpec& filament) {
    filaments_.push_back(filament);
    filament_lookup_[filament.material_id] = filament;
}

std::vector<FilamentSpec> FilamentDatabase::searchFilaments(
    const std::string& material_type, const std::string& manufacturer,
    const std::string& color, double min_temp, double max_temp) const {
    
    std::vector<FilamentSpec> results;
    
    for (const auto& filament : filaments_) {
        bool matches = true;
        
        if (!material_type.empty() && filament.material_type != material_type) {
            matches = false;
        }
        
        if (!manufacturer.empty() && filament.manufacturer.find(manufacturer) == std::string::npos) {
            matches = false;
        }
        
        if (!color.empty() && filament.color.color_name.find(color) == std::string::npos) {
            matches = false;
        }
        
        if (min_temp > 0 && filament.nozzle_temp_optimal < min_temp) {
            matches = false;
        }
        
        if (max_temp > 0 && filament.nozzle_temp_optimal > max_temp) {
            matches = false;
        }
        
        if (matches) {
            results.push_back(filament);
        }
    }
    
    return results;
}

const FilamentSpec* FilamentDatabase::getFilament(const std::string& material_id) const {
    auto it = filament_lookup_.find(material_id);
    return (it != filament_lookup_.end()) ? &it->second : nullptr;
}

std::vector<std::string> FilamentDatabase::getManufacturers() const {
    std::vector<std::string> manufacturers;
    std::set<std::string> unique_manufacturers;
    
    for (const auto& filament : filaments_) {
        unique_manufacturers.insert(filament.manufacturer);
    }
    
    manufacturers.assign(unique_manufacturers.begin(), unique_manufacturers.end());
    return manufacturers;
}

std::vector<std::string> FilamentDatabase::getMaterialTypes() const {
    std::vector<std::string> types;
    std::set<std::string> unique_types;
    
    for (const auto& filament : filaments_) {
        unique_types.insert(filament.material_type);
    }
    
    types.assign(unique_types.begin(), unique_types.end());
    return types;
}

std::vector<FilamentColor> FilamentDatabase::getAvailableColors(const std::string& material_type) const {
    std::vector<FilamentColor> colors;
    std::set<std::string> seen_colors;
    
    for (const auto& filament : filaments_) {
        if (material_type.empty() || filament.material_type == material_type) {
            std::string color_key = filament.color.hex_code + "_" + std::to_string(static_cast<int>(filament.color.finish));
            if (seen_colors.find(color_key) == seen_colors.end()) {
                colors.push_back(filament.color);
                seen_colors.insert(color_key);
            }
        }
    }
    
    return colors;
}

std::unordered_map<std::string, double> FilamentDatabase::getRecommendedSettings(
    const FilamentSpec& filament, const std::string& printer_profile) const {
    
    std::unordered_map<std::string, double> settings;
    
    // Base settings from filament
    settings["nozzle_temperature"] = filament.nozzle_temp_optimal;
    settings["bed_temperature"] = filament.bed_temp_optimal;
    settings["chamber_temperature"] = filament.chamber_temp_max;
    settings["print_speed"] = filament.print_speed_max;
    settings["first_layer_speed"] = filament.first_layer_speed;
    settings["retraction_distance"] = filament.retraction_distance;
    settings["retraction_speed"] = filament.retraction_speed;
    settings["fan_speed"] = filament.fan_speed_max;
    settings["flow_multiplier"] = filament.flow_multiplier;
    settings["linear_advance_k"] = filament.linear_advance_k;
    
    // Printer-specific adjustments would go here
    // This would integrate with the printer profile system
    
    return settings;
}

// MaterialManager implementation
MaterialManager::MaterialManager(QObject* parent)
    : QObject(parent)
    , database_(new FilamentDatabase(this)) {
    
    database_->initialize();
}

void MaterialManager::setExtruderMaterial(int extruder_index, const std::string& material_id) {
    if (extruder_index < 0) return;
    
    // Ensure vector is large enough
    if (selected_materials_.size() <= static_cast<size_t>(extruder_index)) {
        selected_materials_.resize(extruder_index + 1);
    }
    
    selected_materials_[extruder_index] = material_id;
    
    if (extruder_index == 0) {
        auto* filament = database_->getFilament(material_id);
        if (filament) {
            primary_material_ = *filament;
        }
    }
    
    emit materialChanged(extruder_index, QString::fromStdString(material_id));
}

const FilamentSpec* MaterialManager::getExtruderMaterial(int extruder_index) const {
    if (extruder_index < 0 || extruder_index >= static_cast<int>(selected_materials_.size())) {
        return nullptr;
    }
    
    return database_->getFilament(selected_materials_[extruder_index]);
}

void MaterialManager::initializeMMU(const std::string& system_type, int num_slots) {
    mmu_system_.system_type = system_type;
    mmu_system_.total_slots = num_slots;
    mmu_system_.slots.resize(num_slots);
    
    for (int i = 0; i < num_slots; ++i) {
        mmu_system_.slots[i].slot_index = i;
        mmu_system_.slots[i].has_filament = false;
    }
    
    // Enable features based on system type
    if (system_type == "bambu_ams") {
        mmu_system_.humidity_monitoring = true;
        mmu_system_.auto_material_detection = true;
        mmu_system_.target_humidity = 15; // AMS targets very low humidity
    }
    
    emit amsStatusUpdated();
}

void MaterialManager::updateAMSSlot(int slot_index, const AMSSlot& slot_data) {
    if (slot_index < 0 || slot_index >= static_cast<int>(mmu_system_.slots.size())) {
        return;
    }
    
    mmu_system_.slots[slot_index] = slot_data;
    
    // Check if material needs drying
    if (slot_data.has_filament && slot_data.current_humidity > 0) {
        bool needs_drying = materialNeedsDrying(slot_data.loaded_filament, slot_data.current_humidity);
        if (needs_drying && !mmu_system_.slots[slot_index].needs_drying) {
            mmu_system_.slots[slot_index].needs_drying = true;
            emit materialNeedsDrying(slot_index);
        }
    }
    
    emit amsStatusUpdated();
}

bool MaterialManager::materialNeedsDrying(const FilamentSpec& material, double current_humidity) const {
    if (!material.hygroscopic) return false;
    
    // Different materials have different humidity thresholds
    double max_humidity = material.max_storage_humidity;
    
    // More sensitive materials
    if (material.material_type == "PLA") {
        max_humidity = 45.0; // PLA can handle higher humidity
    } else if (material.material_type == "PETG") {
        max_humidity = 25.0; // PETG is more sensitive
    } else if (material.material_type == "PA" || material.material_type == "Nylon") {
        max_humidity = 15.0; // Nylon is very hygroscopic
    } else if (material.material_type.find("PVA") != std::string::npos) {
        max_humidity = 10.0; // PVA dissolves in moisture
    }
    
    return current_humidity > max_humidity;
}

std::pair<int, int> MaterialManager::getDryingParameters(const FilamentSpec& material) const {
    int temp = material.drying_temp;
    int hours = material.drying_time_hours;
    
    // Override with specific material knowledge
    if (material.material_type == "PLA") {
        temp = 40; hours = 4;
    } else if (material.material_type == "PETG") {
        temp = 65; hours = 4;
    } else if (material.material_type == "ABS") {
        temp = 70; hours = 2;
    } else if (material.material_type == "PA" || material.material_type == "Nylon") {
        temp = 80; hours = 12;
    } else if (material.material_type.find("TPU") != std::string::npos) {
        temp = 50; hours = 8;
    }
    
    return {temp, hours};
}

void MaterialManager::calculateMaterialUsage(const std::vector<double>& extruder_volumes) {
    material_usage_.clear();
    total_material_cost_ = 0.0;
    total_material_weight_ = 0.0;
    
    for (size_t i = 0; i < extruder_volumes.size() && i < selected_materials_.size(); ++i) {
        auto* material = getExtruderMaterial(static_cast<int>(i));
        if (!material) continue;
        
        double volume_mm3 = extruder_volumes[i];
        double volume_cm3 = volume_mm3 / 1000.0;
        double weight_g = volume_cm3 * material->density;
        double cost = (weight_g / 1000.0) * material->price_per_kg;
        
        material_usage_[static_cast<int>(i)] = volume_mm3;
        total_material_weight_ += weight_g;
        total_material_cost_ += cost;
    }
    
    emit materialUsageCalculated();
}

// Stub implementations for remaining methods
void FilamentDatabase::loadManufacturerAPIs() {
    manufacturer_apis_["prusa"] = "https://api.prusa3d.com/materials/";
    manufacturer_apis_["bambu"] = "https://api.bambulab.com/materials/";
    manufacturer_apis_["polymaker"] = "https://api.polymaker.com/filaments/";
}

void FilamentDatabase::updateFromWeb(const std::string& manufacturer) {
    // Implementation would fetch from manufacturer APIs
    emit updateProgress(0);
}

void FilamentDatabase::onWebUpdateFinished() {
    // Handle web update completion
    emit databaseUpdated();
}

void FilamentDatabase::onWebUpdateError(QNetworkReply::NetworkError error) {
    emit updateError(QString("Network error: %1").arg(static_cast<int>(error)));
}

void FilamentDatabase::loadLocalDatabase() {
    // Load cached filament data from local files
}

// Create remaining manufacturer databases
void FilamentDatabase::createElegooFilaments() {
    // Elegoo filament profiles
}

void FilamentDatabase::createHatchboxFilaments() {
    // Hatchbox filament profiles  
}

void FilamentDatabase::createeSUNFilaments() {
    // eSUN filament profiles
}

} // namespace materials
} // namespace mako

#include "filament_database.moc"