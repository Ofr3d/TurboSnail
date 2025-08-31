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
     * @brief Register all wall and perimeter parameters
     */
    static void register_wall_parameters(ParameterControlSystem& param_system) {
        // === BASIC PERIMETER SETTINGS ===
        
        param_system.register_parameter({
            .id = "perimeter.count",
            .display_name = "Perimeter Count",
            .description = "Number of wall loops around the object perimeter",
            .tooltip = "More walls increase strength but reduce print speed (1-10)",
            .category = "Walls & Perimeters",
            .subcategory = "Basic Settings",
            .default_value = 2,
            .min_value = 1,
            .max_value = 20,
            .step_size = 1,
            .unit = "loops",
            .format = "%d",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_strength = true,
            .affects_speed = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        param_system.register_parameter({
            .id = "perimeter.line_width",
            .display_name = "Perimeter Line Width",
            .description = "Width of perimeter extrusion lines",
            .tooltip = "Typically 80-120% of nozzle diameter (0.2-1.0mm)",
            .category = "Walls & Perimeters",
            .subcategory = "Basic Settings",
            .default_value = 0.4,
            .min_value = 0.1,
            .max_value = 2.0,
            .step_size = 0.05,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_strength = true
        });
        
        param_system.register_parameter({
            .id = "perimeter.external_line_width",
            .display_name = "External Perimeter Line Width",
            .description = "Width of outer perimeter for surface quality",
            .tooltip = "Finer width improves surface finish (0.2-0.8mm)",
            .category = "Walls & Perimeters",
            .subcategory = "Quality Control",
            .default_value = 0.35,
            .min_value = 0.1,
            .max_value = 1.5,
            .step_size = 0.05,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "perimeter.internal_line_width",
            .display_name = "Internal Perimeter Line Width",
            .description = "Width of inner perimeter lines for efficiency",
            .tooltip = "Can be wider than external for faster printing (0.3-1.2mm)",
            .category = "Walls & Perimeters",
            .subcategory = "Efficiency",
            .default_value = 0.45,
            .min_value = 0.15,
            .max_value = 2.0,
            .step_size = 0.05,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_speed = true
        });
        
        // === WALL GENERATION ENGINE ===
        
        param_system.register_parameter({
            .id = "perimeter.wall_generator",
            .display_name = "Wall Generator",
            .description = "Algorithm for generating perimeter paths",
            .tooltip = "Arachne produces variable width, Classic uses fixed width",
            .category = "Walls & Perimeters",
            .subcategory = "Advanced Algorithms",
            .default_value = "arachne",
            .enum_values = {"classic", "arachne"},
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "perimeter.wall_order",
            .display_name = "Wall Printing Order",
            .description = "Sequence for printing perimeter walls",
            .tooltip = "Inner-outer for strength, outer-inner for quality",
            .category = "Walls & Perimeters",
            .subcategory = "Print Order",
            .default_value = "inner_outer",
            .enum_values = {"inner_outer", "outer_inner", "inner_outer_inner"},
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "perimeter.external_perimeters_first",
            .display_name = "External Perimeters First",
            .description = "Print outer walls before inner walls and infill",
            .tooltip = "Improves surface quality but may reduce dimensional accuracy",
            .category = "Walls & Perimeters",
            .subcategory = "Print Order",
            .default_value = false,
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === GAP FILL & THIN WALLS ===
        
        param_system.register_parameter({
            .id = "perimeter.gap_fill_enabled",
            .display_name = "Enable Gap Fill",
            .description = "Fill small gaps between perimeters",
            .tooltip = "Fills gaps smaller than perimeter width for better strength",
            .category = "Walls & Perimeters",
            .subcategory = "Gap Fill",
            .default_value = true,
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_strength = true
        });
        
        param_system.register_parameter({
            .id = "perimeter.min_wall_width",
            .display_name = "Minimum Wall Width",
            .description = "Minimum width to generate a wall",
            .tooltip = "Walls thinner than this are skipped or gap-filled (0.1-0.8mm)",
            .category = "Walls & Perimeters",
            .subcategory = "Gap Fill",
            .default_value = 0.2,
            .min_value = 0.05,
            .max_value = 1.0,
            .step_size = 0.05,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "perimeter.thin_wall_min_width",
            .display_name = "Thin Wall Minimum Width",
            .description = "Minimum width for single-wall thin features",
            .tooltip = "Features thinner than this may be skipped (0.05-0.4mm)",
            .category = "Walls & Perimeters",
            .subcategory = "Gap Fill",
            .default_value = 0.15,
            .min_value = 0.02,
            .max_value = 0.5,
            .step_size = 0.01,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === WALL PRECISION ===
        
        param_system.register_parameter({
            .id = "perimeter.precise_wall_spacing",
            .display_name = "Precise Wall Spacing",
            .description = "Fine-tune space between inner and outer walls",
            .tooltip = "Compensates for material thermal expansion effects",
            .category = "Walls & Perimeters",
            .subcategory = "Precision",
            .default_value = 0.0,
            .min_value = -0.2,
            .max_value = 0.2,
            .step_size = 0.01,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "perimeter.wall_thickness_compensation",
            .display_name = "Wall Thickness Compensation",
            .description = "Compensate for nozzle size vs actual extrusion width",
            .tooltip = "Adjusts wall spacing for dimensional accuracy (-0.2 to 0.2mm)",
            .category = "Walls & Perimeters",
            .subcategory = "Precision",
            .default_value = 0.0,
            .min_value = -0.3,
            .max_value = 0.3,
            .step_size = 0.01,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
    }
    
    /**
     * @brief Register all infill and internal structure parameters
     */
    static void register_infill_parameters(ParameterControlSystem& param_system) {
        // === BASIC INFILL SETTINGS ===
        
        param_system.register_parameter({
            .id = "infill.density",
            .display_name = "Infill Density",
            .description = "Percentage of internal volume to fill with material",
            .tooltip = "Higher density increases strength but uses more material (0-100%)",
            .category = "Infill & Internal Structure",
            .subcategory = "Basic Settings",
            .default_value = 0.15,
            .min_value = 0.0,
            .max_value = 1.0,
            .step_size = 0.05,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_strength = true,
            .affects_speed = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        param_system.register_parameter({
            .id = "infill.pattern",
            .display_name = "Infill Pattern",
            .description = "Geometric pattern for internal fill structure",
            .tooltip = "Different patterns offer various strength and speed trade-offs",
            .category = "Infill & Internal Structure",
            .subcategory = "Pattern Selection",
            .default_value = "grid",
            .enum_values = {"grid", "lines", "triangular", "stars", "cubic", "line", "concentric", "honeycomb", "3dhoneycomb", "gyroid", "hilbertcurve", "archimedeanchords", "octagramspiral", "lightning"},
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_strength = true,
            .affects_speed = true,
            .enable_preview = true,
            .preview_type = "3d"
        });
        
        param_system.register_parameter({
            .id = "infill.line_width",
            .display_name = "Infill Line Width",
            .description = "Width of infill extrusion lines",
            .tooltip = "Can be wider than perimeters for faster printing (0.2-1.5mm)",
            .category = "Infill & Internal Structure",
            .subcategory = "Basic Settings",
            .default_value = 0.4,
            .min_value = 0.1,
            .max_value = 2.0,
            .step_size = 0.05,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "infill.angle",
            .display_name = "Infill Angle",
            .description = "Rotation angle of infill pattern",
            .tooltip = "45° provides balanced strength, 0°/90° for directional strength",
            .category = "Infill & Internal Structure",
            .subcategory = "Pattern Control",
            .default_value = 45.0,
            .min_value = 0.0,
            .max_value = 180.0,
            .step_size = 15.0,
            .unit = "°",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_strength = true
        });
        
        // === ADVANCED INFILL FEATURES ===
        
        param_system.register_parameter({
            .id = "infill.combine_layers",
            .display_name = "Combine Infill Layers",
            .description = "Print infill every N layers instead of every layer",
            .tooltip = "Speeds up printing by combining infill into thicker layers",
            .category = "Infill & Internal Structure",
            .subcategory = "Efficiency",
            .default_value = 1,
            .min_value = 1,
            .max_value = 5,
            .step_size = 1,
            .unit = "layers",
            .format = "%d",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "infill.combined_max_layer_height",
            .display_name = "Combined Infill Max Layer Height",
            .description = "Maximum height for combined infill layers",
            .tooltip = "Limits thickness of combined infill for quality (0.2-1.0mm)",
            .category = "Infill & Internal Structure",
            .subcategory = "Efficiency",
            .default_value = 0.6,
            .min_value = 0.1,
            .max_value = 2.0,
            .step_size = 0.1,
            .unit = "mm",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"infill.combine_layers"}
        });
        
        param_system.register_parameter({
            .id = "infill.overlap_percentage",
            .display_name = "Infill/Wall Overlap",
            .description = "Overlap between infill and perimeter walls",
            .tooltip = "Ensures good bonding between walls and infill (0-50%)",
            .category = "Infill & Internal Structure",
            .subcategory = "Bonding",
            .default_value = 0.15,
            .min_value = 0.0,
            .max_value = 0.5,
            .step_size = 0.05,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_strength = true
        });
        
        // === SOLID INFILL CONTROL ===
        
        param_system.register_parameter({
            .id = "infill.solid_threshold_angle",
            .display_name = "Solid Infill Threshold Angle",
            .description = "Angle threshold for generating solid infill",
            .tooltip = "Surfaces steeper than this angle get solid infill (30-90°)",
            .category = "Infill & Internal Structure",
            .subcategory = "Solid Regions",
            .default_value = 70.0,
            .min_value = 0.0,
            .max_value = 90.0,
            .step_size = 5.0,
            .unit = "°",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "infill.top_bottom_fill_pattern",
            .display_name = "Top/Bottom Fill Pattern",
            .description = "Pattern for solid top and bottom layers",
            .tooltip = "Specialized patterns for surface quality",
            .category = "Infill & Internal Structure",
            .subcategory = "Solid Regions",
            .default_value = "monotonic",
            .enum_values = {"rectilinear", "monotonic", "concentric", "hilbertcurve", "archimedeanchords", "octagramspiral"},
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === TOP/BOTTOM LAYERS ===
        
        param_system.register_parameter({
            .id = "infill.top_solid_layers",
            .display_name = "Top Solid Layers",
            .description = "Number of solid layers on top surfaces",
            .tooltip = "More layers improve surface quality but increase print time (2-8)",
            .category = "Infill & Internal Structure",
            .subcategory = "Solid Regions",
            .default_value = 4,
            .min_value = 0,
            .max_value = 20,
            .step_size = 1,
            .unit = "layers",
            .format = "%d",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "infill.bottom_solid_layers",
            .display_name = "Bottom Solid Layers",
            .description = "Number of solid layers on bottom surfaces",
            .tooltip = "More layers improve strength and surface quality (2-8)",
            .category = "Infill & Internal Structure",
            .subcategory = "Solid Regions",
            .default_value = 4,
            .min_value = 0,
            .max_value = 20,
            .step_size = 1,
            .unit = "layers",
            .format = "%d",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true
        });
    }
    
    /**
     * @brief Register all speed and motion control parameters
     */
    static void register_speed_parameters(ParameterControlSystem& param_system) {
        // === BASIC SPEED SETTINGS ===
        
        param_system.register_parameter({
            .id = "speed.print_speed",
            .display_name = "Print Speed",
            .description = "Default printing speed for most features",
            .tooltip = "Balance between quality and speed (20-200mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "Basic Speeds",
            .default_value = 50.0,
            .min_value = 1.0,
            .max_value = 300.0,
            .step_size = 5.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "speed.travel_speed",
            .display_name = "Travel Speed",
            .description = "Speed for non-printing movements",
            .tooltip = "Faster travel reduces print time (50-300mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "Basic Speeds",
            .default_value = 150.0,
            .min_value = 10.0,
            .max_value = 500.0,
            .step_size = 10.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "speed.first_layer_speed",
            .display_name = "First Layer Speed",
            .description = "Slow speed for first layer adhesion",
            .tooltip = "Slower speed improves bed adhesion (10-50mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "First Layer",
            .default_value = 30.0,
            .min_value = 5.0,
            .max_value = 100.0,
            .step_size = 5.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === FEATURE-SPECIFIC SPEEDS ===
        
        param_system.register_parameter({
            .id = "speed.external_perimeter_speed",
            .display_name = "External Perimeter Speed",
            .description = "Speed for outer walls (surface quality)",
            .tooltip = "Slower for better surface finish (15-80mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "Perimeter Speeds",
            .default_value = 40.0,
            .min_value = 5.0,
            .max_value = 150.0,
            .step_size = 5.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "speed.internal_perimeter_speed",
            .display_name = "Internal Perimeter Speed",
            .description = "Speed for inner walls (efficiency)",
            .tooltip = "Can be faster than external for efficiency (20-120mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "Perimeter Speeds",
            .default_value = 60.0,
            .min_value = 10.0,
            .max_value = 200.0,
            .step_size = 5.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "speed.infill_speed",
            .display_name = "Infill Speed",
            .description = "Speed for internal fill patterns",
            .tooltip = "Can be fast since it's internal (30-150mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "Fill Speeds",
            .default_value = 80.0,
            .min_value = 10.0,
            .max_value = 250.0,
            .step_size = 5.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "speed.solid_infill_speed",
            .display_name = "Solid Infill Speed",
            .description = "Speed for solid top/bottom layers",
            .tooltip = "Affects surface quality on visible layers (20-100mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "Fill Speeds",
            .default_value = 50.0,
            .min_value = 5.0,
            .max_value = 150.0,
            .step_size = 5.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === MOTION DYNAMICS ===
        
        param_system.register_parameter({
            .id = "speed.acceleration",
            .display_name = "Print Acceleration",
            .description = "Acceleration for printing moves",
            .tooltip = "Lower values reduce vibrations (500-5000mm/s²)",
            .category = "Speed & Motion Control",
            .subcategory = "Motion Dynamics",
            .default_value = 1500.0,
            .min_value = 100.0,
            .max_value = 10000.0,
            .step_size = 100.0,
            .unit = "mm/s²",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "speed.travel_acceleration",
            .display_name = "Travel Acceleration",
            .description = "Acceleration for travel moves",
            .tooltip = "Can be higher than print acceleration (1000-8000mm/s²)",
            .category = "Speed & Motion Control",
            .subcategory = "Motion Dynamics",
            .default_value = 3000.0,
            .min_value = 200.0,
            .max_value = 15000.0,
            .step_size = 100.0,
            .unit = "mm/s²",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "speed.jerk_xy",
            .display_name = "Jerk (XY)",
            .description = "Instantaneous velocity change limit for XY axes",
            .tooltip = "Lower values reduce vibrations (5-20mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "Motion Dynamics",
            .default_value = 10.0,
            .min_value = 1.0,
            .max_value = 50.0,
            .step_size = 1.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "speed.jerk_z",
            .display_name = "Jerk (Z)",
            .description = "Instantaneous velocity change limit for Z axis",
            .tooltip = "Usually lower than XY jerk (0.2-5mm/s)",
            .category = "Speed & Motion Control",
            .subcategory = "Motion Dynamics",
            .default_value = 0.4,
            .min_value = 0.1,
            .max_value = 10.0,
            .step_size = 0.1,
            .unit = "mm/s",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
    }
    
    /**
     * @brief Register all temperature and thermal management parameters
     */
    static void register_temperature_parameters(ParameterControlSystem& param_system) {
        // === BASIC TEMPERATURE SETTINGS ===
        
        param_system.register_parameter({
            .id = "temperature.nozzle_temperature",
            .display_name = "Nozzle Temperature",
            .description = "Hotend temperature for printing",
            .tooltip = "Material-specific printing temperature (150-300°C)",
            .category = "Temperature Management",
            .subcategory = "Basic Temperatures",
            .default_value = 210.0,
            .min_value = 150.0,
            .max_value = 350.0,
            .step_size = 5.0,
            .unit = "°C",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "temperature.bed_temperature",
            .display_name = "Bed Temperature",
            .description = "Heated bed temperature for adhesion",
            .tooltip = "Bed temperature for first layer adhesion (0-120°C)",
            .category = "Temperature Management",
            .subcategory = "Basic Temperatures",
            .default_value = 60.0,
            .min_value = 0.0,
            .max_value = 150.0,
            .step_size = 5.0,
            .unit = "°C",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "temperature.first_layer_nozzle_temp",
            .display_name = "First Layer Nozzle Temperature",
            .description = "Nozzle temperature for first layer",
            .tooltip = "Often 5-10°C higher than normal temperature",
            .category = "Temperature Management",
            .subcategory = "First Layer",
            .default_value = 215.0,
            .min_value = 150.0,
            .max_value = 350.0,
            .step_size = 5.0,
            .unit = "°C",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "temperature.first_layer_bed_temp",
            .display_name = "First Layer Bed Temperature",
            .description = "Bed temperature for first layer adhesion",
            .tooltip = "May be higher than subsequent layers",
            .category = "Temperature Management",
            .subcategory = "First Layer",
            .default_value = 65.0,
            .min_value = 0.0,
            .max_value = 150.0,
            .step_size = 5.0,
            .unit = "°C",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === CHAMBER TEMPERATURE ===
        
        param_system.register_parameter({
            .id = "temperature.chamber_temperature",
            .display_name = "Chamber Temperature",
            .description = "Enclosure/chamber temperature",
            .tooltip = "For enclosed printers - improves ABS/ASA quality (0-80°C)",
            .category = "Temperature Management",
            .subcategory = "Chamber Control",
            .default_value = 0.0,
            .min_value = 0.0,
            .max_value = 100.0,
            .step_size = 5.0,
            .unit = "°C",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === ADVANCED TEMPERATURE CONTROL ===
        
        param_system.register_parameter({
            .id = "temperature.temperature_tower_enabled",
            .display_name = "Temperature Tower Calibration",
            .description = "Enable automatic temperature tower generation",
            .tooltip = "Generate test prints with different temperatures",
            .category = "Temperature Management",
            .subcategory = "Calibration",
            .default_value = false,
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "temperature.temp_tower_start",
            .display_name = "Temperature Tower Start Temperature",
            .description = "Starting temperature for temperature tower",
            .tooltip = "Highest temperature to test",
            .category = "Temperature Management",
            .subcategory = "Calibration",
            .default_value = 230.0,
            .min_value = 150.0,
            .max_value = 350.0,
            .step_size = 5.0,
            .unit = "°C",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .depends_on = {"temperature.temperature_tower_enabled"}
        });
        
        param_system.register_parameter({
            .id = "temperature.temp_tower_step",
            .display_name = "Temperature Tower Step",
            .description = "Temperature decrease per segment",
            .tooltip = "How much to reduce temperature each segment (5-15°C)",
            .category = "Temperature Management",
            .subcategory = "Calibration",
            .default_value = 10.0,
            .min_value = 2.0,
            .max_value = 20.0,
            .step_size = 1.0,
            .unit = "°C",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .depends_on = {"temperature.temperature_tower_enabled"}
        });
    }
    
    /**
     * @brief Register all cooling and fan control parameters
     */
    static void register_cooling_parameters(ParameterControlSystem& param_system) {
        // === BASIC COOLING SETTINGS ===
        
        param_system.register_parameter({
            .id = "cooling.enable_cooling",
            .display_name = "Enable Part Cooling",
            .description = "Use part cooling fan during printing",
            .tooltip = "Essential for overhangs and bridges",
            .category = "Cooling & Part Fans",
            .subcategory = "Basic Settings",
            .default_value = true,
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "cooling.fan_speed",
            .display_name = "Part Cooling Fan Speed",
            .description = "Default part cooling fan speed",
            .tooltip = "Fan speed for most layers (0-100%)",
            .category = "Cooling & Part Fans",
            .subcategory = "Basic Settings",
            .default_value = 100.0,
            .min_value = 0.0,
            .max_value = 100.0,
            .step_size = 5.0,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"cooling.enable_cooling"}
        });
        
        param_system.register_parameter({
            .id = "cooling.max_fan_speed",
            .display_name = "Maximum Fan Speed",
            .description = "Maximum part cooling fan speed",
            .tooltip = "Upper limit for automatic fan control (0-100%)",
            .category = "Cooling & Part Fans",
            .subcategory = "Fan Limits",
            .default_value = 100.0,
            .min_value = 0.0,
            .max_value = 100.0,
            .step_size = 5.0,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "cooling.min_fan_speed",
            .display_name = "Minimum Fan Speed",
            .description = "Minimum part cooling fan speed when active",
            .tooltip = "Lower limit for automatic fan control (0-50%)",
            .category = "Cooling & Part Fans",
            .subcategory = "Fan Limits",
            .default_value = 20.0,
            .min_value = 0.0,
            .max_value = 50.0,
            .step_size = 5.0,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === LAYER-BASED COOLING ===
        
        param_system.register_parameter({
            .id = "cooling.cooling_start_layer",
            .display_name = "Start Cooling at Layer",
            .description = "Layer number to start part cooling",
            .tooltip = "Skip cooling for first few layers to improve adhesion (1-5)",
            .category = "Cooling & Part Fans",
            .subcategory = "Layer Control",
            .default_value = 2,
            .min_value = 1,
            .max_value = 10,
            .step_size = 1,
            .unit = "layer",
            .format = "%d",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "cooling.first_layer_fan_speed",
            .display_name = "First Layer Fan Speed",
            .description = "Fan speed for first layer",
            .tooltip = "Usually 0% for better adhesion",
            .category = "Cooling & Part Fans",
            .subcategory = "First Layer",
            .default_value = 0.0,
            .min_value = 0.0,
            .max_value = 100.0,
            .step_size = 5.0,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === BRIDGE COOLING ===
        
        param_system.register_parameter({
            .id = "cooling.bridge_fan_speed",
            .display_name = "Bridge Fan Speed",
            .description = "Fan speed for bridging areas",
            .tooltip = "High cooling for better bridge quality (80-100%)",
            .category = "Cooling & Part Fans",
            .subcategory = "Bridge Cooling",
            .default_value = 100.0,
            .min_value = 0.0,
            .max_value = 100.0,
            .step_size = 5.0,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        param_system.register_parameter({
            .id = "cooling.overhang_fan_speed",
            .display_name = "Overhang Fan Speed",
            .description = "Fan speed for overhanging features",
            .tooltip = "Increased cooling for better overhang quality",
            .category = "Cooling & Part Fans",
            .subcategory = "Overhang Cooling",
            .default_value = 100.0,
            .min_value = 0.0,
            .max_value = 100.0,
            .step_size = 5.0,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true
        });
        
        // === MINIMUM LAYER TIME ===
        
        param_system.register_parameter({
            .id = "cooling.min_layer_time",
            .display_name = "Minimum Layer Time",
            .description = "Minimum time to spend on each layer",
            .tooltip = "Allows cooling time for small layers (5-30 seconds)",
            .category = "Cooling & Part Fans",
            .subcategory = "Layer Timing",
            .default_value = 10.0,
            .min_value = 0.0,
            .max_value = 60.0,
            .step_size = 1.0,
            .unit = "s",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "cooling.slowdown_below_layer_time",
            .display_name = "Slowdown Below Layer Time",
            .description = "Layer time threshold for automatic slowdown",
            .tooltip = "Print slower if layer time is below this (5-20 seconds)",
            .category = "Cooling & Part Fans",
            .subcategory = "Layer Timing",
            .default_value = 15.0,
            .min_value = 0.0,
            .max_value = 60.0,
            .step_size = 1.0,
            .unit = "s",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "cooling.min_print_speed",
            .display_name = "Minimum Print Speed",
            .description = "Minimum speed when slowing down for cooling",
            .tooltip = "Never slow down below this speed (5-30 mm/s)",
            .category = "Cooling & Part Fans",
            .subcategory = "Layer Timing",
            .default_value = 10.0,
            .min_value = 1.0,
            .max_value = 50.0,
            .step_size = 1.0,
            .unit = "mm/s",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_speed = true
        });
    }
    
    /**
     * @brief Register all support generation and control parameters
     */
    static void register_support_parameters(ParameterControlSystem& param_system) {
        // === BASIC SUPPORT SETTINGS ===
        
        param_system.register_parameter({
            .id = "support.enable_support",
            .display_name = "Generate Support",
            .description = "Enable automatic support generation",
            .tooltip = "Generate supports for overhangs and bridges",
            .category = "Support Generation & Control",
            .subcategory = "Basic Settings",
            .default_value = true,
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true
        });
        
        param_system.register_parameter({
            .id = "support.overhang_threshold",
            .display_name = "Overhang Threshold",
            .description = "Angle threshold for support generation",
            .tooltip = "Generate supports for overhangs steeper than this angle (20-70°)",
            .category = "Support Generation & Control", 
            .subcategory = "Detection",
            .default_value = 45.0,
            .min_value = 10.0,
            .max_value = 80.0,
            .step_size = 5.0,
            .unit = "°",
            .format = "%.0f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.enable_support"}
        });
        
        param_system.register_parameter({
            .id = "support.support_type",
            .display_name = "Support Type",
            .description = "Type of support structure to generate",
            .tooltip = "Tree supports use less material and are easier to remove",
            .category = "Support Generation & Control",
            .subcategory = "Structure Type", 
            .default_value = "tree",
            .enum_values = {"classic", "tree", "organic", "intelligent"},
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true,
            .depends_on = {"support.enable_support"}
        });
        
        // === SUPPORT DENSITY AND PATTERN ===
        
        param_system.register_parameter({
            .id = "support.support_density",
            .display_name = "Support Density",
            .description = "Density of support infill pattern",
            .tooltip = "Higher density provides better support but uses more material (5-50%)",
            .category = "Support Generation & Control",
            .subcategory = "Density & Pattern",
            .default_value = 0.15,
            .min_value = 0.05,
            .max_value = 0.8,
            .step_size = 0.05,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .affects_speed = true,
            .depends_on = {"support.enable_support"}
        });
        
        param_system.register_parameter({
            .id = "support.support_pattern",
            .display_name = "Support Pattern",
            .description = "Infill pattern for support structures",
            .tooltip = "Different patterns offer various strength and removal characteristics",
            .category = "Support Generation & Control",
            .subcategory = "Density & Pattern",
            .default_value = "grid",
            .enum_values = {"grid", "lines", "zigzag", "triangular", "concentric"},
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.enable_support"}
        });
        
        // === SUPPORT INTERFACE ===
        
        param_system.register_parameter({
            .id = "support.interface_layers",
            .display_name = "Support Interface Layers",
            .description = "Number of dense interface layers",
            .tooltip = "Dense layers at top/bottom of supports for better surface quality (1-5)",
            .category = "Support Generation & Control",
            .subcategory = "Interface",
            .default_value = 2,
            .min_value = 0,
            .max_value = 10,
            .step_size = 1,
            .unit = "layers",
            .format = "%d",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.enable_support"}
        });
        
        param_system.register_parameter({
            .id = "support.interface_density",
            .display_name = "Support Interface Density",
            .description = "Density of support interface layers",
            .tooltip = "Higher density improves surface quality (30-100%)",
            .category = "Support Generation & Control",
            .subcategory = "Interface",
            .default_value = 0.8,
            .min_value = 0.1,
            .max_value = 1.0,
            .step_size = 0.1,
            .unit = "%",
            .format = "%.0f%%",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.interface_layers"}
        });
        
        // === SUPPORT DISTANCES ===
        
        param_system.register_parameter({
            .id = "support.z_distance",
            .display_name = "Support Z Distance",
            .description = "Vertical gap between support and model",
            .tooltip = "Gap for easy support removal (0.1-0.3mm)",
            .category = "Support Generation & Control",
            .subcategory = "Spacing",
            .default_value = 0.2,
            .min_value = 0.0,
            .max_value = 1.0,
            .step_size = 0.05,
            .unit = "mm",
            .format = "%.2f",
            .visible_in_simple = true,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.enable_support"}
        });
        
        param_system.register_parameter({
            .id = "support.xy_distance",
            .display_name = "Support XY Distance",
            .description = "Horizontal gap between support and model",
            .tooltip = "Clearance around model sides (0.5-2.0mm)",
            .category = "Support Generation & Control",
            .subcategory = "Spacing",
            .default_value = 0.8,
            .min_value = 0.0,
            .max_value = 3.0,
            .step_size = 0.1,
            .unit = "mm",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.enable_support"}
        });
        
        // === TREE SUPPORT SETTINGS ===
        
        param_system.register_parameter({
            .id = "support.tree_branch_angle",
            .display_name = "Tree Branch Angle",
            .description = "Maximum angle for tree support branches",
            .tooltip = "Steeper angles use less material but may be less stable (20-60°)",
            .category = "Support Generation & Control",
            .subcategory = "Tree Supports",
            .default_value = 40.0,
            .min_value = 10.0,
            .max_value = 70.0,
            .step_size = 5.0,
            .unit = "°",
            .format = "%.0f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.support_type"}
        });
        
        param_system.register_parameter({
            .id = "support.tree_branch_diameter",
            .display_name = "Tree Branch Diameter",
            .description = "Diameter of tree support branches",
            .tooltip = "Thicker branches are stronger but use more material (1-5mm)",
            .category = "Support Generation & Control", 
            .subcategory = "Tree Supports",
            .default_value = 2.0,
            .min_value = 0.5,
            .max_value = 8.0,
            .step_size = 0.5,
            .unit = "mm",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.support_type"}
        });
        
        param_system.register_parameter({
            .id = "support.tree_tip_diameter",
            .display_name = "Tree Tip Diameter", 
            .description = "Diameter of tree support contact points",
            .tooltip = "Smaller tips are easier to remove (0.5-3mm)",
            .category = "Support Generation & Control",
            .subcategory = "Tree Supports",
            .default_value = 1.0,
            .min_value = 0.2,
            .max_value = 5.0,
            .step_size = 0.1,
            .unit = "mm",
            .format = "%.1f",
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.support_type"}
        });
        
        // === INTELLIGENT SUPPORT FEATURES ===
        
        param_system.register_parameter({
            .id = "support.perpendicular_contact_optimization",
            .display_name = "Perpendicular Contact Optimization",
            .description = "Optimize support contacts for perpendicular removal",
            .tooltip = "MakoSlicer's intelligent support system for easier removal",
            .category = "Support Generation & Control",
            .subcategory = "Intelligent Features",
            .default_value = true,
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.support_type"}
        });
        
        param_system.register_parameter({
            .id = "support.accessibility_analysis",
            .display_name = "Support Accessibility Analysis",
            .description = "Analyze support accessibility for removal",
            .tooltip = "Prevent supports that would be impossible to remove",
            .category = "Support Generation & Control",
            .subcategory = "Intelligent Features", 
            .default_value = true,
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.support_type"}
        });
        
        param_system.register_parameter({
            .id = "support.minimal_contact_area",
            .display_name = "Minimal Contact Area",
            .description = "Minimize support contact area for easier removal",
            .tooltip = "Reduces scarring on supported surfaces",
            .category = "Support Generation & Control",
            .subcategory = "Intelligent Features",
            .default_value = true,
            .visible_in_simple = false,
            .visible_in_expert = true,
            .affects_quality = true,
            .depends_on = {"support.support_type"}
        });
    }
    
    /**
     * @brief Register all standard slicing parameters with full user control
     */
    static void register_all_standard_parameters(ParameterControlSystem& param_system) {
        register_adaptive_layer_parameters(param_system);
        register_critical_zone_parameters(param_system);
        register_ai_parameters(param_system);
        register_wall_parameters(param_system);
        register_infill_parameters(param_system);
        register_speed_parameters(param_system);
        register_temperature_parameters(param_system);
        register_cooling_parameters(param_system);
        register_support_parameters(param_system);
        
        // Add more parameter categories as needed...
        // register_adhesion_parameters(param_system);
        // register_multimaterial_parameters(param_system);
        // register_calibration_parameters(param_system);
        // etc.
    }
};

} // namespace ui  
} // namespace mako