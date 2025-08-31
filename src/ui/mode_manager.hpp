#pragma once

#include "../printers/printer_database.hpp"
#include "../ai/optimization/genetic_optimizer.hpp"
#include "../algorithms/critical_zones/zone_detector.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

namespace mako {
namespace ui {

/**
 * @brief User interface modes for MakoSlicer
 */
enum class InterfaceMode {
    SIMPLE,     // Beginner-friendly with essential settings only
    EXPERT      // Full control with all advanced features
};

/**
 * @brief Quality preset levels for simple mode
 */
enum class QualityPreset {
    DRAFT,      // Fast printing, lower quality
    STANDARD,   // Balanced speed and quality
    FINE,       // High quality, slower printing
    ULTRA_FINE  // Maximum quality, longest print time
};

/**
 * @brief Simple mode configuration
 * Contains only essential settings that beginners need
 */
struct SimpleModeSettings {
    // Basic printer selection
    std::string selected_printer_profile;
    
    // Material selection
    std::string material_type = "PLA";
    
    // Quality preset
    QualityPreset quality_preset = QualityPreset::STANDARD;
    
    // Infill density (0-100%)
    int infill_percentage = 20;
    
    // Support material
    bool enable_supports = true;
    bool auto_detect_overhangs = true;
    
    // AI assistance
    bool enable_ai_optimization = true;
    
    // Advanced settings (hidden but configurable)
    struct HiddenAdvanced {
        double layer_height = 0.2;
        int print_speed = 50;
        int nozzle_temperature = 210;
        int bed_temperature = 60;
        int perimeter_count = 2;
        std::string infill_pattern = "grid";
    } advanced;
};

/**
 * @brief Expert mode configuration
 * Provides access to all advanced features and parameters
 */
struct ExpertModeSettings {
    // Printer configuration
    printers::PrinterProfile printer_profile;
    
    // Layer and extrusion settings
    double layer_height = 0.2;
    double first_layer_height = 0.3;
    double nozzle_diameter = 0.4;
    double extrusion_width = 0.45;
    
    // Temperature settings
    int nozzle_temperature = 210;
    int bed_temperature = 60;
    int first_layer_nozzle_temp = 215;
    int first_layer_bed_temp = 65;
    
    // Speed settings
    int outer_perimeter_speed = 40;
    int inner_perimeter_speed = 60;
    int infill_speed = 80;
    int top_solid_speed = 30;
    int support_speed = 50;
    int travel_speed = 150;
    
    // Perimeter and shell settings
    int perimeter_count = 2;
    int top_layers = 3;
    int bottom_layers = 3;
    bool detect_thin_walls = true;
    bool ensure_vertical_shell_thickness = true;
    
    // Infill settings
    double infill_density = 0.20;
    std::string infill_pattern = "grid";
    int infill_every_layers = 1;
    double infill_overlap = 0.1;
    
    // Support settings
    bool enable_support_material = false;
    double support_threshold = 45.0; // degrees
    std::string support_pattern = "rectilinear";
    double support_density = 0.15;
    int support_interface_layers = 3;
    double support_xy_distance = 0.6;
    double support_z_distance = 0.2;
    
    // Advanced algorithms
    struct AlgorithmSettings {
        // Smart width distribution
        bool enable_smart_width_distribution = true;
        double visibility_weight = 0.3;
        int optimization_iterations = 50;
        
        // Tsinghua pathfinding
        bool enable_tsinghua_pathfinding = true;
        int cluster_count = 8;
        double optimization_tolerance = 0.01;
        
        // Critical zone enhancement
        bool enable_critical_zone_enhancement = true;
        double width_multiplier = 1.5;
        double temperature_boost_factor = 5.0;
        
    } algorithms;
    
    // AI optimization settings
    struct AISettings {
        bool enable_genetic_optimization = true;
        bool enable_neural_prediction = true;
        bool enable_reinforcement_learning = true;
        
        // Genetic algorithm parameters
        ai::GeneticOptimizer::OptimizationConfig genetic_config;
        
        // Neural network settings
        double quality_prediction_threshold = 0.8;
        bool enable_real_time_adjustment = true;
        
        // Reinforcement learning settings
        double exploration_rate = 0.1;
        double learning_rate = 0.001;
        
    } ai;
    
    // Advanced material settings
    struct MaterialSettings {
        std::string material_type = "PLA";
        double filament_diameter = 1.75;
        double extrusion_multiplier = 1.0;
        double linear_advance_factor = 0.0;
        bool enable_pressure_advance = false;
        
        // Temperature tower settings
        bool enable_temperature_tower = false;
        int temp_tower_start = 200;
        int temp_tower_end = 230;
        int temp_tower_step = 5;
        
    } material;
    
    // Print bed settings
    struct BedSettings {
        bool enable_bed_leveling = true;
        std::string bed_shape = "rectangular";
        double bed_size_x = 220.0;
        double bed_size_y = 220.0;
        double bed_max_z = 250.0;
        
        // Bed adhesion
        std::string bed_adhesion_type = "brim";
        int brim_width = 3;
        double skirt_distance = 6.0;
        int skirt_loops = 1;
        
    } bed;
};

/**
 * @brief Mode Manager for switching between Simple and Expert interfaces
 */
class ModeManager {
public:
    /**
     * @brief Constructor with default simple mode
     */
    ModeManager();
    
    /**
     * @brief Switch between interface modes
     * @param mode Target interface mode
     */
    void set_interface_mode(InterfaceMode mode);
    
    /**
     * @brief Get current interface mode
     * @return Current interface mode
     */
    InterfaceMode get_interface_mode() const;
    
    /**
     * @brief Check if currently in simple mode
     * @return true if in simple mode
     */
    bool is_simple_mode() const;
    
    /**
     * @brief Check if currently in expert mode
     * @return true if expert mode
     */
    bool is_expert_mode() const;
    
    // Simple mode methods
    
    /**
     * @brief Get simple mode settings
     * @return Current simple mode configuration
     */
    const SimpleModeSettings& get_simple_settings() const;
    
    /**
     * @brief Update simple mode settings
     * @param settings New simple mode configuration
     */
    void set_simple_settings(const SimpleModeSettings& settings);
    
    /**
     * @brief Set quality preset in simple mode
     * @param preset Quality preset level
     */
    void set_quality_preset(QualityPreset preset);
    
    /**
     * @brief Set material type in simple mode
     * @param material Material name (PLA, ABS, PETG, etc.)
     */
    void set_simple_material(const std::string& material);
    
    /**
     * @brief Set printer profile in simple mode
     * @param profile_name Printer profile name
     */
    void set_simple_printer(const std::string& profile_name);
    
    /**
     * @brief Set infill percentage in simple mode
     * @param percentage Infill percentage (0-100)
     */
    void set_simple_infill(int percentage);
    
    /**
     * @brief Enable/disable supports in simple mode
     * @param enable Whether to enable supports
     */
    void set_simple_supports(bool enable);
    
    /**
     * @brief Enable/disable AI optimization in simple mode
     * @param enable Whether to enable AI features
     */
    void set_simple_ai_optimization(bool enable);
    
    // Expert mode methods
    
    /**
     * @brief Get expert mode settings
     * @return Current expert mode configuration
     */
    const ExpertModeSettings& get_expert_settings() const;
    
    /**
     * @brief Update expert mode settings
     * @param settings New expert mode configuration
     */
    void set_expert_settings(const ExpertModeSettings& settings);
    
    /**
     * @brief Get expert printer profile
     * @return Current printer profile
     */
    const printers::PrinterProfile& get_expert_printer_profile() const;
    
    /**
     * @brief Set expert printer profile
     * @param profile New printer profile
     */
    void set_expert_printer_profile(const printers::PrinterProfile& profile);
    
    /**
     * @brief Get algorithm settings for expert mode
     * @return Current algorithm configuration
     */
    const ExpertModeSettings::AlgorithmSettings& get_algorithm_settings() const;
    
    /**
     * @brief Update algorithm settings
     * @param settings New algorithm configuration
     */
    void set_algorithm_settings(const ExpertModeSettings::AlgorithmSettings& settings);
    
    /**
     * @brief Get AI settings for expert mode
     * @return Current AI configuration
     */
    const ExpertModeSettings::AISettings& get_ai_settings() const;
    
    /**
     * @brief Update AI settings
     * @param settings New AI configuration
     */
    void set_ai_settings(const ExpertModeSettings::AISettings& settings);
    
    // Mode conversion methods
    
    /**
     * @brief Convert simple settings to expert settings
     * Automatically maps simple mode choices to detailed expert parameters
     * @return Equivalent expert mode settings
     */
    ExpertModeSettings convert_simple_to_expert() const;
    
    /**
     * @brief Convert expert settings to simple settings
     * Automatically detects appropriate simple mode equivalents
     * @return Equivalent simple mode settings
     */
    SimpleModeSettings convert_expert_to_simple() const;
    
    /**
     * @brief Sync settings when switching modes
     * Ensures settings are preserved across mode switches
     */
    void sync_mode_settings();
    
    // Preset management
    
    /**
     * @brief Get available quality presets
     * @return List of quality preset names
     */
    std::vector<std::string> get_quality_preset_names() const;
    
    /**
     * @brief Get quality preset description
     * @param preset Quality preset
     * @return Human-readable description
     */
    std::string get_quality_preset_description(QualityPreset preset) const;
    
    /**
     * @brief Load quality preset parameters
     * @param preset Quality preset to load
     * @return Detailed print parameters for the preset
     */
    std::unordered_map<std::string, double> load_quality_preset_parameters(QualityPreset preset) const;
    
    // UI helpers
    
    /**
     * @brief Get visible settings for current mode
     * @return List of setting names that should be shown in UI
     */
    std::vector<std::string> get_visible_settings() const;
    
    /**
     * @brief Check if setting should be visible in current mode
     * @param setting_name Name of the setting
     * @return true if setting should be visible
     */
    bool is_setting_visible(const std::string& setting_name) const;
    
    /**
     * @brief Get setting value as string for UI display
     * @param setting_name Name of the setting
     * @return String representation of setting value
     */
    std::string get_setting_display_value(const std::string& setting_name) const;
    
    /**
     * @brief Set setting value from string (for UI input)
     * @param setting_name Name of the setting
     * @param value String representation of new value
     * @return true if value was valid and set successfully
     */
    bool set_setting_from_string(const std::string& setting_name, const std::string& value);
    
    // Event callbacks
    
    /**
     * @brief Callback for mode change events
     */
    using ModeChangeCallback = std::function<void(InterfaceMode old_mode, InterfaceMode new_mode)>;
    
    /**
     * @brief Callback for settings change events
     */
    using SettingsChangeCallback = std::function<void(const std::string& setting_name)>;
    
    /**
     * @brief Set mode change callback
     * @param callback Callback function to call when mode changes
     */
    void set_mode_change_callback(ModeChangeCallback callback);
    
    /**
     * @brief Set settings change callback
     * @param callback Callback function to call when settings change
     */
    void set_settings_change_callback(SettingsChangeCallback callback);
    
private:
    InterfaceMode current_mode_;
    SimpleModeSettings simple_settings_;
    ExpertModeSettings expert_settings_;
    
    // Callbacks
    ModeChangeCallback mode_change_callback_;
    SettingsChangeCallback settings_change_callback_;
    
    // Helper methods
    void initialize_default_settings();
    void apply_quality_preset_to_simple(QualityPreset preset);
    void apply_quality_preset_to_expert(QualityPreset preset);
    ExpertModeSettings::AlgorithmSettings get_default_algorithm_settings() const;
    ExpertModeSettings::AISettings get_default_ai_settings() const;
    void notify_mode_change(InterfaceMode old_mode, InterfaceMode new_mode);
    void notify_setting_change(const std::string& setting_name);
};

/**
 * @brief UI Panel Manager for organizing interface elements
 */
class UIPanelManager {
public:
    /**
     * @brief UI panel types
     */
    enum class PanelType {
        PRINTER_SELECTION,
        MATERIAL_SETTINGS,
        QUALITY_SETTINGS,
        PRINT_SETTINGS,
        ADVANCED_ALGORITHMS,
        AI_OPTIMIZATION,
        SUPPORT_SETTINGS,
        OUTPUT_SETTINGS,
        PREVIEW_PANEL
    };
    
    /**
     * @brief Panel visibility configuration
     */
    struct PanelVisibility {
        bool visible_in_simple = true;
        bool visible_in_expert = true;
        bool collapsible = true;
        bool default_collapsed = false;
        int display_order = 0;
    };
    
    /**
     * @brief Configure panel visibility for different modes
     * @param panel Panel type
     * @param config Visibility configuration
     */
    void configure_panel(PanelType panel, const PanelVisibility& config);
    
    /**
     * @brief Get visible panels for current mode
     * @param mode Current interface mode
     * @return List of visible panels in display order
     */
    std::vector<PanelType> get_visible_panels(InterfaceMode mode) const;
    
    /**
     * @brief Check if panel should be visible in mode
     * @param panel Panel type
     * @param mode Interface mode
     * @return true if panel should be visible
     */
    bool is_panel_visible(PanelType panel, InterfaceMode mode) const;
    
private:
    std::unordered_map<PanelType, PanelVisibility> panel_configs_;
    void initialize_default_panel_configs();
};

/**
 * @brief Settings validation and constraint system
 */
class SettingsValidator {
public:
    /**
     * @brief Validation result
     */
    struct ValidationResult {
        bool is_valid = true;
        std::vector<std::string> warnings;
        std::vector<std::string> errors;
    };
    
    /**
     * @brief Validate simple mode settings
     * @param settings Simple mode settings to validate
     * @return Validation result
     */
    ValidationResult validate_simple_settings(const SimpleModeSettings& settings) const;
    
    /**
     * @brief Validate expert mode settings
     * @param settings Expert mode settings to validate
     * @return Validation result
     */
    ValidationResult validate_expert_settings(const ExpertModeSettings& settings) const;
    
    /**
     * @brief Get recommended settings for material and printer combination
     * @param material Material type
     * @param printer_profile Printer profile
     * @return Recommended settings map
     */
    std::unordered_map<std::string, double> get_recommended_settings(
        const std::string& material,
        const printers::PrinterProfile& printer_profile) const;
    
private:
    bool validate_temperature_settings(int nozzle_temp, int bed_temp, const std::string& material) const;
    bool validate_speed_settings(const ExpertModeSettings& settings) const;
    bool validate_layer_settings(double layer_height, double nozzle_diameter) const;
};

} // namespace ui
} // namespace mako