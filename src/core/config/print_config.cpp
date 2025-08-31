#include "print_config.hpp"
#include "../../utils/logging.hpp"
#include <fstream>
#include <sstream>

namespace mako {
namespace config {

bool PrintConfig::validate() const {
    return get_validation_errors().empty();
}

std::vector<std::string> PrintConfig::get_validation_errors() const {
    std::vector<std::string> errors;
    
    if (layer_height <= 0) errors.push_back("Layer height must be positive");
    if (line_width <= 0) errors.push_back("Line width must be positive");
    if (nozzle_diameter <= 0) errors.push_back("Nozzle diameter must be positive");
    if (print_speed <= 0) errors.push_back("Print speed must be positive");
    if (nozzle_temperature < 0) errors.push_back("Nozzle temperature cannot be negative");
    if (infill_density < 0 || infill_density > 1) errors.push_back("Infill density must be between 0 and 1");
    
    return errors;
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
    
    file << "# Mako Slicer Configuration\n";
    file << "layer_height=" << layer_height << "\n";
    file << "line_width=" << line_width << "\n";
    file << "nozzle_diameter=" << nozzle_diameter << "\n";
    file << "print_speed=" << print_speed << "\n";
    file << "nozzle_temperature=" << nozzle_temperature << "\n";
    file << "bed_temperature=" << bed_temperature << "\n";
    file << "infill_density=" << infill_density << "\n";
    file << "perimeter_count=" << perimeter_count << "\n";
    
    return true;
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
    
    // Parse basic settings
    if (key == "layer_height") {
        print_config_.layer_height = std::stod(value);
    } else if (key == "line_width") {
        print_config_.line_width = std::stod(value);
    } else if (key == "nozzle_diameter") {
        print_config_.nozzle_diameter = std::stod(value);
    } else if (key == "print_speed") {
        print_config_.print_speed = std::stod(value);
    } else if (key == "nozzle_temperature") {
        print_config_.nozzle_temperature = std::stod(value);
    } else if (key == "bed_temperature") {
        print_config_.bed_temperature = std::stod(value);
    } else if (key == "infill_density") {
        print_config_.infill_density = std::stod(value);
    } else if (key == "perimeter_count") {
        print_config_.perimeter_count = std::stoi(value);
    } else {
        return false; // Unknown key
    }
    
    return true;
}

} // namespace config
} // namespace mako