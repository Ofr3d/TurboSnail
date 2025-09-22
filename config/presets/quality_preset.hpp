/**
 * @file quality_preset.hpp
 * @brief Quality presets that combine material and printer profiles
 */

#pragma once

#include "material_profile.hpp"
#include "printer_profile.hpp"
#include <string>
#include <map>

namespace turbo_snail::config {

/**
 * @brief Quality levels for print presets
 */
enum class QualityLevel {
    DRAFT,      // Fast printing, 0.3mm layers, minimal infill
    STANDARD,   // Balanced quality/speed, 0.2mm layers
    FINE,       // High quality, 0.15mm layers, more perimeters
    ULTRA_FINE  // Maximum quality, 0.1mm layers, slow speeds
};

/**
 * @brief Complete quality preset combining material, printer, and quality level
 */
struct QualityPreset {
    std::string name;                     // "PLA Standard - Draft", "PETG Fine - Prusa i3"
    std::string description;              // User-friendly description
    
    // Referenced profiles
    std::string material_profile_name;
    std::string printer_profile_name;
    QualityLevel quality_level;
    
    // Layer settings
    double layer_height = 0.2;            // mm
    double first_layer_height = 0.3;      // mm
    
    // Speed settings (mm/s)
    double print_speed = 50.0;
    double first_layer_speed = 25.0;
    double travel_speed = 100.0;
    double infill_speed = 60.0;
    double perimeter_speed = 40.0;
    
    // Quality settings
    int perimeter_count = 2;
    double infill_density = 0.15;         // 0.0-1.0
    int infill_pattern = 0;               // 0=lines, 1=grid, 2=cubic
    
    // Support settings
    bool generate_supports = true;
    double support_density = 0.2;
    double support_overhang_threshold = 50.0; // degrees
    
    // Adhesion settings
    std::string bed_adhesion_type = "brim"; // "none", "brim", "raft", "skirt"
    int brim_width = 5;                    // mm
    
    // Temperature overrides (optional, use material defaults if 0)
    int nozzle_temperature_override = 0;
    int bed_temperature_override = 0;
    
    // Estimated performance
    double estimated_print_speed_factor = 1.0; // Relative to standard
    double estimated_quality_score = 0.8;      // 0.0-1.0
    double estimated_success_rate = 0.95;      // 0.0-1.0
    
    // Metadata
    std::string created_date;
    bool is_oem_preset = true;
    bool requires_experimental_features = false;
};

/**
 * @brief Quality preset manager for comprehensive print configurations
 */
class QualityPresetManager {
public:
    /**
     * @brief Load all available quality presets
     * @return Vector of all quality presets (OEM + custom)
     */
    static std::vector<QualityPreset> load_quality_presets();
    
    /**
     * @brief Get preset by name
     * @param name Preset name
     * @return Quality preset, or default if not found
     */
    static QualityPreset get_quality_preset(const std::string& name);
    
    /**
     * @brief Get presets compatible with specific printer
     * @param printer_name Name of printer profile
     * @return Vector of compatible presets
     */
    static std::vector<QualityPreset> get_presets_for_printer(const std::string& printer_name);
    
    /**
     * @brief Get presets for specific material type
     * @param material_type "PLA", "ABS", "PETG", etc.
     * @return Vector of compatible presets
     */
    static std::vector<QualityPreset> get_presets_for_material(const std::string& material_type);
    
    /**
     * @brief Generate automatic preset from material and printer
     * @param material Material profile
     * @param printer Printer profile  
     * @param quality_level Desired quality level
     * @return Generated quality preset
     */
    static QualityPreset generate_automatic_preset(
        const MaterialProfile& material,
        const PrinterProfile& printer,
        QualityLevel quality_level
    );
    
    /**
     * @brief Get recommended preset for model characteristics
     * @param model_complexity 0.0-1.0, based on geometric analysis
     * @param print_priority "speed", "quality", "reliability"
     * @param printer_name Target printer
     * @return Recommended preset name
     */
    static std::string recommend_preset(
        double model_complexity,
        const std::string& print_priority,
        const std::string& printer_name
    );
    
    /**
     * @brief Save custom quality preset
     * @param preset Custom preset to save
     * @return True if saved successfully
     */
    static bool save_custom_preset(const QualityPreset& preset);
    
    /**
     * @brief Get all available preset names organized by category
     * @return Map of category -> preset names
     */
    static std::map<std::string, std::vector<std::string>> get_categorized_presets();

private:
    static std::vector<QualityPreset> oem_presets_;
    static std::vector<QualityPreset> custom_presets_;
    
    /**
     * @brief Initialize OEM preset database
     */
    static void initialize_oem_presets();
    
    /**
     * @brief Calculate optimal settings for quality level
     * @param material Source material profile
     * @param printer Target printer profile
     * @param quality_level Desired quality
     * @return Optimized settings
     */
    static QualityPreset calculate_optimal_settings(
        const MaterialProfile& material,
        const PrinterProfile& printer, 
        QualityLevel quality_level
    );
};

/**
 * @brief Utility functions for quality preset management
 */
namespace preset_utils {
    /**
     * @brief Convert quality level to string
     */
    std::string quality_level_to_string(QualityLevel level);
    
    /**
     * @brief Parse quality level from string
     */
    QualityLevel quality_level_from_string(const std::string& str);
    
    /**
     * @brief Generate preset name from components
     */
    std::string generate_preset_name(
        const std::string& material_type,
        const std::string& printer_name,
        QualityLevel quality_level
    );
    
    /**
     * @brief Validate preset compatibility
     */
    bool validate_preset_compatibility(
        const QualityPreset& preset,
        const MaterialProfile& material,
        const PrinterProfile& printer,
        std::string& error_message
    );
}

} // namespace turbo_snail::config