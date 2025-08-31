#pragma once

#include "../../core/geometry/geometry_types.hpp"
#include <vector>
#include <unordered_map>

namespace mako {
namespace algorithms {

/**
 * @brief Smart Adaptive Layer Height System for Cosmetic Surface Optimization
 * 
 * This revolutionary algorithm dynamically adjusts layer height based on surface visibility
 * and orientation to achieve optimal cosmetic quality while maintaining efficiency.
 * 
 * Key Innovation:
 * - Visible surfaces close to horizontal get finer layers for smooth finish
 * - Hidden surfaces use standard layers for efficiency
 * - Gradient transitions prevent visible layer changes
 */
class CosmeticLayerOptimizer {
public:
    /**
     * @brief Surface analysis result for layer optimization
     */
    struct SurfaceAnalysis {
        geometry::Point3D surface_normal;
        double visibility_score;        // 0.0 = hidden, 1.0 = fully visible
        double horizontal_deviation;    // 0.0 = perfectly horizontal, 1.0 = vertical
        bool is_cosmetic_critical;      // Whether this surface affects visual quality
        double curvature;              // Surface curvature for detail detection
    };
    
    /**
     * @brief Adaptive layer configuration
     */
    struct AdaptiveLayerConfig {
        // Base layer heights
        double standard_layer_height = 0.2;    // Standard layer height (mm)
        double fine_layer_height = 0.1;        // Fine layer height for cosmetic surfaces (mm)
        double draft_layer_height = 0.3;       // Draft layer height for hidden surfaces (mm)
        
        // Surface detection parameters
        double horizontal_threshold = 15.0;     // Degrees from horizontal for cosmetic detection
        double visibility_threshold = 0.3;      // Minimum visibility score for cosmetic treatment
        double curvature_sensitivity = 0.5;     // Sensitivity to surface curvature details
        
        // Transition parameters
        double transition_zone_height = 2.0;    // Height of gradient transition zones (mm)
        int min_layers_per_zone = 3;           // Minimum layers in each zone
        bool enable_gradient_transitions = true; // Smooth transitions between layer heights
        
        // Quality vs speed balance
        double cosmetic_weight = 0.7;          // Emphasis on cosmetic quality (0.0-1.0)
        double efficiency_weight = 0.3;        // Emphasis on print efficiency (0.0-1.0)
        
        // Advanced features
        bool enable_text_enhancement = true;    // Extra fine layers for text/logos
        bool enable_edge_enhancement = true;    // Fine layers for sharp edges
        bool enable_overhang_adaptation = true; // Adjust layers for overhang quality
    };
    
    /**
     * @brief Optimized layer information
     */
    struct OptimizedLayer {
        double z_height;                    // Layer Z position (mm)
        double layer_height;               // Height of this layer (mm)
        double print_speed_multiplier;     // Speed adjustment for this layer (1.0 = normal)
        SurfaceAnalysis surface_analysis;  // Surface characteristics
        
        // Quality predictions
        double predicted_surface_quality;   // Expected surface quality (0.0-1.0)
        double estimated_time_impact;      // Time impact vs standard layer (multiplier)
        
        // Layer classification
        enum class LayerType {
            STANDARD,           // Normal layer height
            FINE_COSMETIC,      // Fine layer for visible surfaces
            DRAFT_HIDDEN,       // Thick layer for hidden areas
            TRANSITION,         // Gradient transition layer
            TEXT_DETAIL,        // Ultra-fine for text/logos
            OVERHANG_SUPPORT    // Optimized for overhang quality
        } type = LayerType::STANDARD;
    };
    
    /**
     * @brief Constructor
     * @param config Adaptive layer configuration
     */
    explicit CosmeticLayerOptimizer(const AdaptiveLayerConfig& config = AdaptiveLayerConfig{});
    
    /**
     * @brief Analyze mesh for cosmetic surface optimization
     * @param mesh Input mesh geometry
     * @param view_directions Primary viewing directions for visibility analysis
     * @return Surface analysis results
     */
    std::vector<SurfaceAnalysis> analyze_cosmetic_surfaces(
        const geometry::Mesh& mesh,
        const std::vector<geometry::Point3D>& view_directions = {
            {0, 1, 0},  // Front view
            {1, 0, 0},  // Side view
            {0, 0, 1}   // Top view
        });
    
    /**
     * @brief Generate optimized layer heights for cosmetic quality
     * @param mesh Input mesh geometry
     * @param surface_analysis Surface analysis results
     * @return Vector of optimized layers
     */
    std::vector<OptimizedLayer> optimize_layer_heights(
        const geometry::Mesh& mesh,
        const std::vector<SurfaceAnalysis>& surface_analysis);
    
    /**
     * @brief Apply smart layer height adaptation
     * @param mesh Input mesh
     * @return Optimized layer configuration
     */
    std::vector<OptimizedLayer> apply_adaptive_layers(const geometry::Mesh& mesh);
    
    /**
     * @brief Calculate visibility score for surface
     * @param surface_normal Surface normal vector
     * @param surface_position Surface center position
     * @param view_directions Viewing directions to consider
     * @param mesh Full mesh for occlusion testing
     * @return Visibility score (0.0 = hidden, 1.0 = fully visible)
     */
    double calculate_visibility_score(
        const geometry::Point3D& surface_normal,
        const geometry::Point3D& surface_position,
        const std::vector<geometry::Point3D>& view_directions,
        const geometry::Mesh& mesh);
    
    /**
     * @brief Detect text and logo regions requiring ultra-fine layers
     * @param mesh Input mesh
     * @return Vector of regions requiring text enhancement
     */
    std::vector<geometry::BoundingBox> detect_text_regions(const geometry::Mesh& mesh);
    
    /**
     * @brief Create smooth transitions between layer heights
     * @param layers Input layers with varying heights
     * @return Layers with smooth transitions applied
     */
    std::vector<OptimizedLayer> apply_gradient_transitions(
        const std::vector<OptimizedLayer>& layers);
    
    /**
     * @brief Estimate quality improvement from adaptive layers
     * @param standard_layers Standard uniform layers
     * @param adaptive_layers Optimized adaptive layers
     * @return Quality improvement metrics
     */
    struct QualityImprovement {
        double surface_quality_gain;     // Improvement in surface quality (0.0-1.0)
        double time_cost_factor;        // Time increase factor (1.0 = no change)
        double material_usage_change;   // Material usage change (1.0 = no change)
        double dimensional_accuracy_gain; // Improvement in dimensional accuracy
        std::vector<std::string> improvements; // Description of improvements
    };
    
    QualityImprovement estimate_quality_improvement(
        const std::vector<OptimizedLayer>& standard_layers,
        const std::vector<OptimizedLayer>& adaptive_layers);
    
    /**
     * @brief Generate G-code modifications for adaptive layers
     * @param layers Optimized layer configuration
     * @return G-code commands for layer height changes
     */
    std::vector<std::string> generate_adaptive_gcode(
        const std::vector<OptimizedLayer>& layers);
    
    // Configuration methods
    
    /**
     * @brief Update configuration
     * @param config New configuration
     */
    void set_config(const AdaptiveLayerConfig& config);
    
    /**
     * @brief Get current configuration
     * @return Current configuration
     */
    const AdaptiveLayerConfig& get_config() const;
    
    /**
     * @brief Enable specific cosmetic enhancement
     * @param feature_name Name of feature to enable
     * @param enable Whether to enable the feature
     */
    void enable_cosmetic_feature(const std::string& feature_name, bool enable);
    
private:
    AdaptiveLayerConfig config_;
    
    // Internal analysis methods
    double calculate_horizontal_deviation(const geometry::Point3D& normal);
    double calculate_surface_curvature(const geometry::Triangle& triangle, 
                                     const geometry::Mesh& mesh);
    bool is_surface_cosmetic_critical(const SurfaceAnalysis& analysis);
    
    // Transition optimization
    std::vector<OptimizedLayer> create_transition_layers(
        double start_height, double end_height,
        double start_layer_height, double end_layer_height,
        double transition_zone_height);
    
    // Quality prediction
    double predict_surface_quality(const OptimizedLayer& layer);
    double calculate_time_impact(const OptimizedLayer& layer);
    
    // Special feature detection
    bool is_text_or_logo_region(const geometry::Point3D& position, 
                               const geometry::Mesh& mesh);
    bool requires_overhang_optimization(const geometry::Triangle& triangle,
                                       const geometry::Mesh& mesh);
    
    // Ray casting for visibility
    bool is_point_visible(const geometry::Point3D& point,
                         const geometry::Point3D& view_direction,
                         const geometry::Mesh& mesh);
};

/**
 * @brief Integration with existing slicing pipeline
 */
class AdaptiveLayerIntegration {
public:
    /**
     * @brief Integrate adaptive layers with existing slicer
     * @param mesh Input mesh
     * @param base_config Base slicing configuration
     * @return Modified configuration with adaptive layers
     */
    static std::unordered_map<std::string, double> integrate_with_slicer(
        const geometry::Mesh& mesh,
        const std::unordered_map<std::string, double>& base_config);
    
    /**
     * @brief Validate adaptive layer configuration
     * @param layers Proposed layer configuration
     * @param printer_constraints Printer capability constraints
     * @return Validation result and any necessary adjustments
     */
    static bool validate_adaptive_config(
        const std::vector<CosmeticLayerOptimizer::OptimizedLayer>& layers,
        const std::unordered_map<std::string, double>& printer_constraints);
};

} // namespace algorithms
} // namespace mako