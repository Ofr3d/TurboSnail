#pragma once

#include "smart_tooltip_system.hpp"

namespace mako {
namespace ui {

/**
 * @brief Rich Tooltip Content Examples for MakoSlicer Parameters
 * 
 * Provides comprehensive, user-friendly explanations for all parameters
 * with examples, recommendations, and expert tips.
 */
class TooltipContentExamples {
public:
    /**
     * @brief Get adaptive layer height tooltip examples
     */
    static std::unordered_map<std::string, SmartTooltipSystem::TooltipContent> 
    get_adaptive_layer_tooltips() {
        std::unordered_map<std::string, SmartTooltipSystem::TooltipContent> tooltips;
        
        // Standard Layer Height
        tooltips["adaptive_layers.standard_layer_height"] = {
            .title = "Standard Layer Height",
            .brief_description = "Base layer thickness for normal surfaces",
            .detailed_description = "This controls the thickness of each layer for most of your print. "
                                  "Smaller values give better quality but take longer to print. "
                                  "Larger values print faster but with visible layer lines.",
            .current_value = "0.20mm",
            .recommended_range = "0.10-0.30mm",
            .unit = "mm",
            .examples = {
                "0.10mm - Ultra high quality, very slow",
                "0.20mm - Good balance of quality and speed",
                "0.30mm - Fast printing, visible layers"
            },
            .common_use_case = "Most users find 0.20mm gives the best balance of quality and print time",
            .expert_tip = "Use 50-80% of your nozzle diameter for best results. 0.4mm nozzle → 0.2-0.32mm layers",
            .impact = {
                .affects_quality = true,
                .affects_speed = true,
                .affects_strength = true,
                .impact_description = "Smaller layers = better quality but slower printing. Affects layer adhesion strength."
            },
            .related_parameters = {"adaptive_layers.fine_layer_height", "adaptive_layers.draft_layer_height"},
            .icon = "layer_height",
            .color_theme = "quality",
            .show_preview = true,
            .preview_type = "3d"
        };
        
        // Horizontal Surface Threshold  
        tooltips["adaptive_layers.horizontal_threshold"] = {
            .title = "Horizontal Surface Threshold",
            .brief_description = "Angle to detect surfaces needing fine layers",
            .detailed_description = "Surfaces within this angle from horizontal will get fine layers for smooth finish. "
                                  "Smaller angles target only the most horizontal surfaces. "
                                  "Larger angles include more sloped surfaces but may slow printing.",
            .current_value = "15°",
            .recommended_range = "5-30°",
            .unit = "degrees",
            .examples = {
                "5° - Only perfectly flat tops/bottoms get fine layers",
                "15° - Good balance, includes slightly sloped visible surfaces", 
                "30° - Many surfaces get fine treatment, slower printing"
            },
            .common_use_case = "15° works well for most models, capturing important top surfaces without overdoing it",
            .expert_tip = "For architectural models with many horizontal surfaces, try 20-25°. "
                         "For organic shapes with few flat areas, 8-12° is often sufficient.",
            .impact = {
                .affects_quality = true,
                .affects_speed = true,
                .impact_description = "Lower values = fewer surfaces get fine layers (faster). "
                                    "Higher values = more surfaces enhanced (better quality, slower)."
            },
            .related_parameters = {"adaptive_layers.fine_layer_height", "adaptive_layers.visibility_threshold"},
            .conflicts_with = {"adaptive_layers.efficiency_weight"},
            .icon = "angle_detection",
            .color_theme = "quality",
            .show_preview = true,
            .preview_type = "3d"
        };
        
        // Fine Layer Height
        tooltips["adaptive_layers.fine_layer_height"] = {
            .title = "Fine Layer Height (Cosmetic)",
            .brief_description = "Ultra-fine layers for smooth visible surfaces",
            .detailed_description = "Layer height used for important visible surfaces like tops, bottoms, and outer walls. "
                                  "This creates smooth, professional-looking surfaces where it matters most. "
                                  "Much finer than standard layers for premium quality.",
            .current_value = "0.10mm",
            .recommended_range = "0.05-0.15mm",
            .unit = "mm",
            .examples = {
                "0.05mm - Mirror-smooth finish, very slow",
                "0.10mm - Excellent quality, reasonable time",
                "0.15mm - Good improvement over standard"
            },
            .common_use_case = "0.10mm provides excellent surface quality without excessive print time",
            .expert_tip = "Keep this at 25-40% of your nozzle diameter. For 0.4mm nozzle, 0.08-0.12mm works best. "
                         "Going too fine may cause under-extrusion.",
            .impact = {
                .affects_quality = true,
                .affects_speed = true,
                .impact_description = "Dramatically improves surface smoothness on visible areas. "
                                    "Only affects selected surfaces, so speed impact is moderate."
            },
            .related_parameters = {"adaptive_layers.horizontal_threshold", "adaptive_layers.standard_layer_height"},
            .icon = "fine_layers",
            .color_theme = "quality",
            .show_preview = true,
            .preview_type = "comparison"
        };
        
        // Visibility Threshold
        tooltips["adaptive_layers.visibility_threshold"] = {
            .title = "Visibility Threshold",  
            .brief_description = "How visible must a surface be to get fine layers",
            .detailed_description = "Only surfaces more visible than this threshold receive fine layer treatment. "
                                  "MakoSlicer analyzes your model from multiple viewing angles to determine visibility. "
                                  "Higher values target only the most visible surfaces.",
            .current_value = "0.30",
            .recommended_range = "0.1-0.8",
            .unit = "visibility score",
            .examples = {
                "0.1 - Even partially hidden surfaces get fine layers",
                "0.3 - Good balance, focuses on clearly visible surfaces",
                "0.7 - Only the most prominent surfaces enhanced"
            },
            .common_use_case = "0.3 captures important visible surfaces without wasting time on hidden areas",
            .expert_tip = "For display models viewed from one direction, try 0.5-0.7. "
                         "For functional parts handled from all sides, use 0.2-0.4.",
            .impact = {
                .affects_quality = true,
                .affects_speed = true,
                .impact_description = "Higher values focus fine layers on most visible surfaces only (faster). "
                                    "Lower values enhance more surfaces (better overall quality, slower)."
            },
            .related_parameters = {"adaptive_layers.horizontal_threshold", "adaptive_layers.cosmetic_weight"},
            .icon = "visibility",
            .color_theme = "advanced",
            .show_preview = true,
            .preview_type = "3d"
        };
        
        // Transition Zone Height
        tooltips["adaptive_layers.transition_zone_height"] = {
            .title = "Transition Zone Height",
            .brief_description = "Distance for smooth layer height changes", 
            .detailed_description = "When changing from one layer height to another, MakoSlicer creates a smooth transition "
                                  "over this vertical distance. This prevents visible steps or abrupt quality changes. "
                                  "Longer transitions are smoother but affect more of the print.",
            .current_value = "2.0mm",
            .recommended_range = "1.0-5.0mm", 
            .unit = "mm",
            .examples = {
                "1.0mm - Quick transitions, may show slight steps",
                "2.0mm - Smooth transitions, good balance",
                "4.0mm - Very gradual, imperceptible changes"
            },
            .common_use_case = "2-3mm provides smooth transitions without affecting too much of the print",
            .expert_tip = "Make this roughly 10-15x your layer height difference. "
                         "For 0.2→0.1mm change, use 1-1.5mm. For 0.3→0.1mm, use 2-3mm.",
            .impact = {
                .affects_quality = true,
                .impact_description = "Longer transitions create smoother quality changes but affect more layers. "
                                    "Shorter transitions may show slight quality steps."
            },
            .related_parameters = {"adaptive_layers.min_layers_per_zone", "adaptive_layers.enable_gradient_transitions"},
            .icon = "transition",
            .color_theme = "advanced",
            .show_preview = true,
            .preview_type = "graph"
        };
        
        // Cosmetic Weight
        tooltips["adaptive_layers.cosmetic_weight"] = {
            .title = "Cosmetic Quality Weight",
            .brief_description = "Balance between surface quality and print speed",
            .detailed_description = "Controls how much MakoSlicer prioritizes cosmetic quality over printing speed. "
                                  "Higher values apply fine layers more aggressively for better appearance. "
                                  "Lower values focus more on efficient printing with selective quality improvements.",
            .current_value = "0.70",
            .recommended_range = "0.3-0.9",
            .unit = "priority weight",
            .examples = {
                "0.3 - Speed-focused, minimal cosmetic enhancement",
                "0.7 - Quality-focused, good cosmetic improvements", 
                "0.9 - Maximum quality, extensive fine layer usage"
            },
            .common_use_case = "0.7 gives excellent visual results while keeping print times reasonable",
            .expert_tip = "For prototypes and test prints, try 0.3-0.5. "
                         "For final parts and display models, use 0.7-0.9. "
                         "This directly affects how many surfaces get enhanced.",
            .impact = {
                .affects_quality = true,
                .affects_speed = true,
                .impact_description = "Higher values enhance more surfaces for better quality but longer print times. "
                                    "Works with efficiency_weight to balance priorities."
            },
            .related_parameters = {"adaptive_layers.efficiency_weight", "adaptive_layers.visibility_threshold"},
            .icon = "balance", 
            .color_theme = "balance",
            .show_preview = true,
            .preview_type = "graph"
        };
        
        return tooltips;
    }
    
    /**
     * @brief Get AI parameter tooltip examples
     */
    static std::unordered_map<std::string, SmartTooltipSystem::TooltipContent>
    get_ai_parameter_tooltips() {
        std::unordered_map<std::string, SmartTooltipSystem::TooltipContent> tooltips;
        
        // Genetic Algorithm Population Size
        tooltips["ai.genetic.population_size"] = {
            .title = "Genetic Algorithm Population Size",
            .brief_description = "Number of solutions evaluated simultaneously",
            .detailed_description = "The genetic algorithm maintains a population of potential solutions and evolves them "
                                  "to find optimal print parameters. Larger populations explore more possibilities "
                                  "but take longer to compute. Smaller populations are faster but may miss good solutions.",
            .current_value = "100",
            .recommended_range = "50-200",
            .unit = "individuals",
            .examples = {
                "50 - Fast optimization, good for simple models",
                "100 - Good balance of quality and speed",
                "200 - Thorough search, best for complex models"
            },
            .common_use_case = "100 individuals works well for most models, providing good optimization in reasonable time",
            .expert_tip = "Increase for complex models with many features. Decrease for quick previews or simple shapes. "
                         "Each individual represents a complete set of print parameters being tested.",
            .impact = {
                .affects_quality = true,
                .affects_speed = true,
                .impact_description = "Larger populations find better parameter combinations but take longer to compute. "
                                    "Quality improvements vs time tradeoff."
            },
            .related_parameters = {"ai.genetic.max_generations", "ai.genetic.crossover_rate"},
            .icon = "ai_population",
            .color_theme = "ai",
            .show_preview = true,
            .preview_type = "graph"
        };
        
        // Neural Network Quality Threshold
        tooltips["ai.neural.quality_threshold"] = {
            .title = "Quality Prediction Threshold",
            .brief_description = "Minimum quality score to accept AI recommendations",
            .detailed_description = "MakoSlicer's neural network predicts print quality for different parameter sets. "
                                  "Only parameter combinations scoring above this threshold are accepted. "
                                  "Higher thresholds ensure better quality but may require longer optimization.",
            .current_value = "0.80",
            .recommended_range = "0.6-0.95",
            .unit = "quality score",
            .examples = {
                "0.6 - Accept moderate quality predictions, faster results",
                "0.8 - Good quality threshold, balanced approach",  
                "0.95 - Only accept excellent predictions, may take longer"
            },
            .common_use_case = "0.8 provides high quality results while allowing reasonable optimization times",
            .expert_tip = "For critical parts, use 0.85-0.9. For prototypes, 0.6-0.7 is often sufficient. "
                         "If optimization fails to find solutions, temporarily lower this threshold.",
            .impact = {
                .affects_quality = true,
                .affects_speed = true,
                .impact_description = "Higher thresholds ensure better predicted quality but may increase optimization time "
                                    "or cause optimization to fail on difficult models."
            },
            .related_parameters = {"ai.neural.confidence_threshold", "ai.genetic.max_generations"},
            .icon = "ai_quality",
            .color_theme = "ai",
            .show_preview = true,
            .preview_type = "graph"
        };
        
        return tooltips;
    }
    
    /**
     * @brief Get critical zone parameter tooltips
     */
    static std::unordered_map<std::string, SmartTooltipSystem::TooltipContent>
    get_critical_zone_tooltips() {
        std::unordered_map<std::string, SmartTooltipSystem::TooltipContent> tooltips;
        
        // Critical Zone Width Multiplier
        tooltips["critical_zones.width_multiplier"] = {
            .title = "Critical Zone Width Multiplier",
            .brief_description = "How much wider to make critical zones for strength",
            .detailed_description = "Critical zones are areas where layers meet infill or where stress concentrates. "
                                  "Making these areas wider improves adhesion and prevents layer separation. "
                                  "Higher values create stronger parts but use more material and time.",
            .current_value = "1.5x", 
            .recommended_range = "1.2-2.5x",
            .unit = "multiplier",
            .examples = {
                "1.2x - Subtle strengthening, minimal impact",
                "1.5x - Good strength improvement, moderate material use",
                "2.0x - Significant reinforcement, higher material cost"
            },
            .common_use_case = "1.5x provides excellent strength improvement with reasonable material usage",
            .expert_tip = "For functional parts under stress, try 1.7-2.0x. "
                         "For decorative items, 1.2-1.4x is usually sufficient. "
                         "This multiplier affects extrusion width, not layer height.",
            .impact = {
                .affects_strength = true,
                .affects_material_usage = true,
                .affects_speed = true,
                .impact_description = "Higher values create stronger parts but use more material and take longer to print. "
                                    "Focuses reinforcement where it's most needed."
            },
            .related_parameters = {"critical_zones.temperature_boost", "critical_zones.detection_sensitivity"},
            .icon = "strength",
            .color_theme = "strength",
            .show_preview = true,
            .preview_type = "3d"
        };
        
        return tooltips;
    }
};

} // namespace ui
} // namespace mako