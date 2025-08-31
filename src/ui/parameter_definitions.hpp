#pragma once

#include "parameter_control_system.hpp"

namespace mako {
namespace ui {

/**
 * @brief Comprehensive Parameter Definitions for MakoSlicer
 * 
 * Defines all user-adjustable parameters with proper constraints,
 * descriptions, and UI presentation information.
 */
class ParameterDefinitions {
public:
    /**
     * @brief Register all adaptive layer height parameters
     * @param param_system Parameter control system to register with
     */
    static void register_adaptive_layer_parameters(ParameterControlSystem& param_system) {
        // === COSMETIC LAYER OPTIMIZATION ===
        
        param_system.register_parameter({
            .id = "adaptive_layers.standard_layer_height",
            .display_name = "Standard Layer Height",
            .description = "Base layer height for normal surfaces that don't require special treatment",
            .tooltip = "Standard layer height used for most of the print (0.1-0.4mm)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Base Settings",
            .default_value = 0.2,
            .min_value = 0.05,
            .max_value = 0.6,
            .step_size = 0.01,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.fine_layer_height",
            .display_name = "Fine Layer Height (Cosmetic)",
            .description = "Fine layer height for visible horizontal surfaces requiring smooth finish",
            .tooltip = "Layer height used for cosmetic surfaces close to horizontal (0.05-0.15mm)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Cosmetic Quality",
            .default_value = 0.1,
            .min_value = 0.05,
            .max_value = 0.2,
            .step_size = 0.01,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.draft_layer_height", 
            .display_name = "Draft Layer Height (Hidden)",
            .description = "Thicker layer height for hidden surfaces to improve print speed",
            .tooltip = "Layer height for internal/hidden areas (0.2-0.5mm)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Efficiency",
            .default_value = 0.3,
            .min_value = 0.15,
            .max_value = 0.6,
            .step_size = 0.05,
            .unit = "mm", 
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_speed = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        // === SURFACE DETECTION THRESHOLDS ===
        
        param_system.register_parameter({
            .id = "adaptive_layers.horizontal_threshold",
            .display_name = "Horizontal Surface Threshold",
            .description = "Maximum angle from horizontal (in degrees) to be considered cosmetic surface",
            .tooltip = "Surfaces within this angle from horizontal get fine layers (5-45°)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Surface Detection",
            .default_value = 15.0,
            .min_value = 0.0,
            .max_value = 45.0,
            .step_size = 1.0,
            .unit = "°",
            .format = "%.1f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.visibility_threshold",
            .display_name = "Visibility Threshold",
            .description = "Minimum visibility score for a surface to receive cosmetic treatment",
            .tooltip = "Only surfaces more visible than this threshold get fine layers (0.0-1.0)",
            .category = "Adaptive Layer Heights", 
            .subcategory = "Surface Detection",
            .default_value = 0.3,
            .min_value = 0.0,
            .max_value = 1.0,
            .step_size = 0.05,
            .unit = "",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.curvature_sensitivity",
            .display_name = "Curvature Sensitivity",
            .description = "Sensitivity to surface curvature for detail detection",
            .tooltip = "Higher values detect more curved surfaces as needing fine layers (0.1-1.0)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Surface Detection", 
            .default_value = 0.5,
            .min_value = 0.1,
            .max_value = 1.0,
            .step_size = 0.1,
            .unit = "",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === TRANSITION CONTROL ===
        
        param_system.register_parameter({
            .id = "adaptive_layers.transition_zone_height",
            .display_name = "Transition Zone Height",
            .description = "Height of gradient transition zones between different layer heights",
            .tooltip = "Vertical distance over which layer height changes smoothly (1-5mm)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Transitions",
            .default_value = 2.0,
            .min_value = 0.5,
            .max_value = 10.0,
            .step_size = 0.5,
            .unit = "mm",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .enable_preview = true,
            .preview_type = "graph"
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.min_layers_per_zone",
            .display_name = "Minimum Layers per Zone", 
            .description = "Minimum number of layers in each height zone",
            .tooltip = "Prevents too frequent layer height changes (2-10 layers)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Transitions",
            .default_value = 3,
            .min_value = 1,
            .max_value = 20,
            .step_size = 1,
            .unit = "layers",
            .format = "%d",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.enable_gradient_transitions",
            .display_name = "Enable Gradient Transitions",
            .description = "Use smooth gradient transitions between different layer heights",
            .tooltip = "Smoothly change layer height to avoid visible steps",
            .category = "Adaptive Layer Heights",
            .subcategory = "Transitions",
            .default_value = true,
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === QUALITY vs SPEED BALANCE ===
        
        param_system.register_parameter({
            .id = "adaptive_layers.cosmetic_weight",
            .display_name = "Cosmetic Quality Weight",
            .description = "Emphasis on cosmetic quality vs print speed",
            .tooltip = "Higher values prioritize surface quality over speed (0.0-1.0)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Quality Balance",
            .default_value = 0.7,
            .min_value = 0.0,
            .max_value = 1.0,
            .step_size = 0.1,
            .unit = "",
            .format = "%.1f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true,
            .enable_preview = true,
            .preview_type = "graph"
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.efficiency_weight",
            .display_name = "Efficiency Weight",
            .description = "Emphasis on print efficiency vs cosmetic quality",
            .tooltip = "Higher values prioritize speed over surface quality (0.0-1.0)",
            .category = "Adaptive Layer Heights", 
            .subcategory = "Quality Balance",
            .default_value = 0.3,
            .min_value = 0.0,
            .max_value = 1.0,
            .step_size = 0.1,
            .unit = "",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true,
            .depends_on = {"adaptive_layers.cosmetic_weight"}
        });
        
        // === SPECIAL FEATURES ===
        
        param_system.register_parameter({
            .id = "adaptive_layers.enable_text_enhancement",
            .display_name = "Text/Logo Enhancement",
            .description = "Apply extra fine layers for text and logo regions",
            .tooltip = "Automatically detect and enhance text/logo areas with ultra-fine layers",
            .category = "Adaptive Layer Heights",
            .subcategory = "Special Features", 
            .default_value = true,
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.text_layer_height",
            .display_name = "Text Layer Height",
            .description = "Ultra-fine layer height for text and logo regions",
            .tooltip = "Very fine layers for crisp text and logos (0.05-0.1mm)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Special Features",
            .default_value = 0.08,
            .min_value = 0.05,
            .max_value = 0.15,
            .step_size = 0.01,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"adaptive_layers.enable_text_enhancement"}
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.enable_edge_enhancement",
            .display_name = "Sharp Edge Enhancement", 
            .description = "Apply fine layers for sharp edges and fine details",
            .tooltip = "Detect and enhance sharp geometric features with finer layers",
            .category = "Adaptive Layer Heights",
            .subcategory = "Special Features",
            .default_value = true,
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.edge_detection_threshold",
            .display_name = "Edge Detection Threshold",
            .description = "Angle threshold for detecting sharp edges requiring enhancement",
            .tooltip = "Edges sharper than this angle get fine layers (30-120°)",
            .category = "Adaptive Layer Heights",
            .subcategory = "Special Features",
            .default_value = 60.0,
            .min_value = 20.0,
            .max_value = 120.0, 
            .step_size = 5.0,
            .unit = "°",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"adaptive_layers.enable_edge_enhancement"}
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.enable_overhang_adaptation",
            .display_name = "Overhang Layer Adaptation",
            .description = "Adjust layers for better overhang surface quality",
            .tooltip = "Optimize layer heights for overhanging surfaces",
            .category = "Adaptive Layer Heights",
            .subcategory = "Special Features",
            .default_value = true,
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "adaptive_layers.overhang_threshold",
            .display_name = "Overhang Detection Angle",
            .description = "Angle threshold for detecting overhangs requiring adaptation",
            .tooltip = "Surfaces at this angle or steeper are considered overhangs (30-60°)",
            .category = "Adaptive Layer Heights", 
            .subcategory = "Special Features",
            .default_value = 45.0,
            .min_value = 25.0,
            .max_value = 70.0,
            .step_size = 5.0,
            .unit = "°",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"adaptive_layers.enable_overhang_adaptation"}
        });
    }
    
    /**
     * @brief Register all critical zone enhancement parameters
     */
    static void register_critical_zone_parameters(ParameterControlSystem& param_system) {
        param_system.register_parameter({
            .id = "critical_zones.width_multiplier",
            .display_name = "Critical Zone Width Multiplier",
            .description = "Width multiplier for critical zones to improve adhesion",
            .tooltip = "How much wider to make critical zones (1.0-3.0x)",
            .category = "Critical Zone Enhancement",
            .subcategory = "Strength",
            .default_value = 1.5,
            .min_value = 1.0,
            .max_value = 3.0,
            .step_size = 0.1,
            .unit = "x",
            .format = "%.1f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_strength = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        param_system.register_parameter({
            .id = "critical_zones.temperature_boost",
            .display_name = "Temperature Boost Factor", 
            .description = "Temperature increase factor for critical zones",
            .tooltip = "How much to boost temperature in critical areas (0-10°C per severity)",
            .category = "Critical Zone Enhancement",
            .subcategory = "Temperature",
            .default_value = 5.0,
            .min_value = 0.0,
            .max_value = 15.0,
            .step_size = 1.0,
            .unit = "°C",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_strength = true
        });
        
        param_system.register_parameter({
            .id = "critical_zones.detection_sensitivity",
            .display_name = "Critical Zone Detection Sensitivity",
            .description = "Sensitivity for detecting potential failure zones",
            .tooltip = "Higher values detect more areas as critical (0.1-1.0)",
            .category = "Critical Zone Enhancement",
            .subcategory = "Detection",
            .default_value = 0.6,
            .min_value = 0.1,
            .max_value = 1.0,
            .step_size = 0.1,
            .unit = "",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_strength = true
        });
    }
    
    /**
     * @brief Register all AI algorithm parameters
     */
    static void register_ai_parameters(ParameterControlSystem& param_system) {
        // Genetic Algorithm Parameters
        param_system.register_parameter({
            .id = "ai.genetic.population_size",
            .display_name = "GA Population Size",
            .description = "Population size for genetic algorithm optimization", 
            .tooltip = "Larger populations find better solutions but take longer (50-500)",
            .category = "Genetic Algorithm",
            .subcategory = "Core Parameters",
            .default_value = 100,
            .min_value = 20,
            .max_value = 1000,
            .step_size = 10,
            .unit = "individuals",
            .format = "%d",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "ai.genetic.max_generations",
            .display_name = "Maximum Generations",
            .description = "Maximum number of genetic algorithm generations",
            .tooltip = "More generations improve results but take longer (20-200)",
            .category = "Genetic Algorithm",
            .subcategory = "Core Parameters",
            .default_value = 50,
            .min_value = 10,
            .max_value = 500,
            .step_size = 5,
            .unit = "generations",
            .format = "%d",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "ai.genetic.crossover_rate",
            .display_name = "Crossover Rate",
            .description = "Probability of crossover between parent solutions",
            .tooltip = "Higher rates increase exploration but may lose good solutions (0.5-0.9)",
            .category = "Genetic Algorithm", 
            .subcategory = "Advanced",
            .default_value = 0.8,
            .min_value = 0.1,
            .max_value = 1.0,
            .step_size = 0.05,
            .unit = "",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "ai.genetic.mutation_rate",
            .display_name = "Mutation Rate", 
            .description = "Probability of random mutations in solutions",
            .tooltip = "Controls exploration vs exploitation balance (0.01-0.3)",
            .category = "Genetic Algorithm",
            .subcategory = "Advanced",
            .default_value = 0.1,
            .min_value = 0.001,
            .max_value = 0.5,
            .step_size = 0.01,
            .unit = "",
            .format = "%.3f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // Neural Network Parameters  
        param_system.register_parameter({
            .id = "ai.neural.quality_threshold",
            .display_name = "Quality Prediction Threshold",
            .description = "Minimum predicted quality score to accept print parameters",
            .tooltip = "Parameters below this threshold trigger re-optimization (0.5-0.95)",
            .category = "Neural Networks",
            .subcategory = "Quality Control",
            .default_value = 0.8,
            .min_value = 0.3,
            .max_value = 0.99,
            .step_size = 0.05,
            .unit = "",
            .format = "%.2f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "ai.neural.confidence_threshold",
            .display_name = "Confidence Threshold",
            .description = "Minimum confidence level for neural network predictions",
            .tooltip = "Low confidence predictions are flagged for user review (0.7-0.99)",
            .category = "Neural Networks",
            .subcategory = "Reliability",
            .default_value = 0.9,
            .min_value = 0.5,
            .max_value = 0.99,
            .step_size = 0.05,
            .unit = "",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
    }
    
    /**
     * @brief Register all standard slicing parameters with full user control
     */
    static void register_all_standard_parameters(ParameterControlSystem& param_system) {
        register_adaptive_layer_parameters(param_system);
        register_critical_zone_parameters(param_system);
        register_ai_parameters(param_system);
        
        // Add more parameter categories as needed...
        // register_speed_parameters(param_system);
        // register_temperature_parameters(param_system);
        // register_infill_parameters(param_system);
        // etc.
    }
};

} // namespace ui  
} // namespace mako