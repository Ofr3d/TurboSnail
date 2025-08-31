#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace mako {
namespace config {

// Print quality settings
enum class PrintQuality {
    DRAFT,     // Fast, lower quality
    NORMAL,    // Balanced
    HIGH,      // Slow, high quality
    CUSTOM     // User-defined
};

// Print configuration parameters
struct PrintConfig {
    // Basic settings
    double layer_height = 0.2;           // mm
    double first_layer_height = 0.3;     // mm
    double line_width = 0.4;             // mm
    double nozzle_diameter = 0.4;        // mm
    
    // Speed settings (mm/s)
    double print_speed = 50.0;
    double travel_speed = 150.0;
    double first_layer_speed = 30.0;
    double perimeter_speed = 40.0;
    double infill_speed = 60.0;
    double support_speed = 40.0;
    
    // Temperature settings (°C)
    double nozzle_temperature = 210.0;
    double bed_temperature = 60.0;
    double chamber_temperature = 0.0;
    
    // Perimeter settings
    int perimeter_count = 2;
    double perimeter_overlap = 0.1;      // mm
    bool external_perimeters_first = false;
    
    // Infill settings
    double infill_density = 0.15;        // 15%
    std::string infill_pattern = "grid";
    double infill_overlap = 0.1;         // mm
    int solid_infill_threshold = 70;     // Angle in degrees
    
    // Support settings
    bool enable_support = true;
    double support_overhang_threshold = 45.0; // degrees
    double support_density = 0.15;
    std::string support_pattern = "grid";
    double support_distance = 0.2;       // mm from model
    
    // Retraction settings
    double retraction_distance = 2.0;    // mm
    double retraction_speed = 40.0;      // mm/s
    double retraction_lift = 0.0;        // mm Z-lift
    
    // Cooling settings
    bool enable_cooling = true;
    double fan_speed = 100.0;            // 0-100%
    int cooling_start_layer = 2;
    double min_layer_time = 10.0;        // seconds
    
    // Quality settings
    PrintQuality quality_preset = PrintQuality::NORMAL;
    double resolution = 0.01;            // mm
    bool adaptive_layer_heights = false;
    
    // Advanced settings
    bool enable_ai_optimization = false;
    bool enable_smart_width_distribution = true;
    bool enable_intelligent_toolpath = true;
    bool enable_critical_zone_enhancement = true;
    
    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
    
    // Serialization
    bool save_to_file(const std::string& filepath) const;
    bool load_from_file(const std::string& filepath);
    
    // Presets
    static PrintConfig get_quality_preset(PrintQuality quality, double nozzle_diameter = 0.4);
    void apply_quality_preset(PrintQuality quality);
    
    // Material-specific adjustments
    void apply_material_settings(const std::string& material_type);
};

// Configuration manager
class ConfigManager {
public:
    static ConfigManager& instance() {
        static ConfigManager instance;
        return instance;
    }
    
    // Configuration file management
    bool load_config(const std::string& config_file);
    bool save_config(const std::string& config_file) const;
    
    // Profile management
    bool load_printer_profile(const std::string& profile_file);
    bool load_material_profile(const std::string& material_file);
    
    // Current configuration access
    PrintConfig& get_print_config() { return print_config_; }
    const PrintConfig& get_print_config() const { return print_config_; }
    
    // Default configurations
    void reset_to_defaults();
    std::vector<std::string> get_available_presets() const;
    
private:
    ConfigManager() = default;
    PrintConfig print_config_;
    
    // Configuration parsing helpers
    bool parse_config_line(const std::string& line);
    std::string serialize_config() const;
};

} // namespace config
} // namespace mako