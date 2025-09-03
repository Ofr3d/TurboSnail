/**
 * @file dynamic_layer_height.hpp
 * @brief Dynamic layer height system for adaptive printing and scarf features
 * 
 * Implements intelligent layer height variation for:
 * - Scarf joint creation (seamless layer transitions)
 * - Surface quality optimization (curved surfaces)
 * - Detail preservation (fine features with variable resolution)
 * - Overhang improvement (reduced stair-stepping)
 * - Print speed optimization (thicker layers where appropriate)
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include <vector>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace slicing {

/**
 * @brief Layer height adaptation strategies
 */
enum class HeightStrategy {
    UNIFORM,              // Traditional fixed layer height
    ADAPTIVE_SURFACE,     // Adapt to surface curvature and detail
    SCARF_OPTIMIZED,      // Optimize for scarf joint quality
    SPEED_PRIORITY,       // Maximize print speed with acceptable quality
    DETAIL_PRIORITY,      // Maximum detail preservation
    OVERHANG_OPTIMIZED    // Optimize for overhang surface quality
};

/**
 * @brief Scarf joint types and configurations
 */
enum class ScarfType {
    NONE,                 // No scarf joint
    LINEAR_TRANSITION,    // Linear height transition
    CURVED_TRANSITION,    // Smooth curved transition
    STEPPED_TRANSITION,   // Stepped transition with quality zones
    ADAPTIVE_TRANSITION   // AI-optimized transition based on geometry
};

/**
 * @brief Layer height constraints for safe printing
 */
struct LayerHeightConstraints {
    double min_height = 0.05;        // mm - minimum safe layer height
    double max_height = 0.35;        // mm - maximum layer height
    double nominal_height = 0.20;    // mm - preferred layer height
    double nozzle_diameter = 0.40;   // mm - nozzle diameter for validation
    
    // Adaptive constraints
    double min_height_factor = 0.125; // Min as factor of nozzle diameter (12.5%)
    double max_height_factor = 0.875; // Max as factor of nozzle diameter (87.5%)
    
    // Quality thresholds
    double fine_detail_threshold = 0.5;   // mm - below this use fine layers
    double coarse_threshold = 5.0;        // mm - above this can use thick layers
    double curvature_threshold = 0.1;     // rad - curvature requiring adaptation
    
    // Transition control
    double max_height_change = 0.1;       // mm - max change between adjacent layers
    double transition_smoothness = 2.0;   // layers - distance for smooth transitions
    bool enforce_smooth_transitions = true;
    
    // Safety margins
    double safety_margin = 0.02;          // mm - safety buffer for constraints
    bool validate_overhang_angles = true; // Check overhang printability
};

/**
 * @brief Dynamic layer with adaptive height information
 */
struct DynamicLayer {
    double z_height = 0.20;              // mm - actual layer height for this layer
    double z_position = 0.0;             // mm - absolute Z position
    geometry::Polygons contours;         // Layer boundary polygons
    
    // Adaptation information
    HeightStrategy strategy_used = HeightStrategy::UNIFORM;
    ScarfType scarf_type = ScarfType::NONE;
    double quality_priority = 1.0;       // Quality priority for this layer (0.0-1.0)
    double speed_priority = 0.0;         // Speed priority for this layer (0.0-1.0)
    
    // Geometric analysis
    double average_curvature = 0.0;      // Average curvature in this layer
    double max_curvature = 0.0;          // Maximum curvature in this layer
    double detail_density = 0.0;         // Amount of fine detail (0.0-1.0)
    double overhang_area = 0.0;          // Area of overhangs (mm²)
    
    // Quality metrics
    double surface_quality_score = 1.0;  // Predicted surface quality (0.0-1.0)
    double dimensional_accuracy = 1.0;   // Predicted dimensional accuracy (0.0-1.0)
    double print_reliability = 1.0;      // Print success probability (0.0-1.0)
    
    // Scarf joint information
    bool has_scarf_joint = false;        // This layer has scarf transition
    double scarf_start_ratio = 0.0;      // Where scarf starts (0.0-1.0)
    double scarf_end_ratio = 1.0;        // Where scarf ends (0.0-1.0)
    double scarf_angle = 0.0;            // Scarf joint angle (radians)
    
    // Performance estimates
    double estimated_print_time = 0.0;   // minutes - layer print time
    double material_usage = 0.0;         // mm³ - material volume for layer
    
    // Transition information
    bool is_transition_layer = false;    // Part of height transition
    double transition_progress = 0.0;    // Progress through transition (0.0-1.0)
    double height_change_rate = 0.0;     // Rate of height change (mm/layer)
};

/**
 * @brief Analysis result for dynamic layer height optimization
 */
struct LayerHeightAnalysis {
    std::vector<DynamicLayer> layers;    // Complete layer sequence with heights
    
    // Global statistics
    double average_layer_height = 0.20;  // mm - average height used
    double height_variation = 0.0;       // Standard deviation of heights
    int uniform_layers = 0;              // Layers using standard height
    int adaptive_layers = 0;             // Layers with adapted height
    int scarf_layers = 0;                // Layers with scarf joints
    
    // Quality predictions
    double overall_surface_quality = 1.0;   // Overall surface quality score
    double dimensional_accuracy = 1.0;      // Overall dimensional accuracy
    double print_success_probability = 1.0;  // Overall print success chance
    
    // Performance metrics
    double total_print_time = 0.0;       // minutes - estimated total time
    double total_material = 0.0;         // mm³ - total material volume
    double time_vs_uniform = 1.0;        // Time factor vs uniform layers
    double quality_vs_uniform = 1.0;     // Quality factor vs uniform layers
    
    // Optimization results
    int layers_optimized = 0;            // Number of layers that were optimized
    double height_optimization_ratio = 0.0; // Ratio of adaptive to uniform layers
    std::vector<std::string> optimization_notes; // Human-readable optimization log
};

/**
 * @brief Parameters for dynamic layer height generation
 */
struct DynamicHeightParams {
    // Strategy selection
    HeightStrategy strategy = HeightStrategy::ADAPTIVE_SURFACE;
    bool enable_scarf_joints = true;
    bool enable_curvature_adaptation = true;
    bool enable_detail_preservation = true;
    
    // Height constraints
    LayerHeightConstraints constraints;
    
    // Quality vs speed balance
    double quality_priority = 0.7;          // 0.0=speed, 1.0=quality
    double surface_quality_importance = 0.8; // How important is surface finish
    double dimensional_accuracy_importance = 0.9; // How important is precision
    double print_speed_importance = 0.3;     // How important is speed
    
    // Scarf joint parameters
    ScarfType preferred_scarf_type = ScarfType::CURVED_TRANSITION;
    double scarf_joint_angle = M_PI / 6.0;  // 30 degrees default scarf angle
    double scarf_transition_length = 5.0;   // mm - length of scarf transition
    bool enable_adaptive_scarf_angle = true; // Optimize scarf angle per situation
    
    // Curvature adaptation
    double curvature_sensitivity = 1.0;     // How responsive to curvature (0.5-2.0)
    double detail_enhancement_factor = 1.5; // Height reduction for fine details
    bool enable_overhang_optimization = true; // Adapt for overhang quality
    
    // Transition smoothing
    double transition_smoothness = 2.0;     // layers - smoothing distance
    bool enforce_gradual_transitions = true; // Prevent abrupt height changes
    double max_transition_rate = 0.05;      // mm/layer max change rate
    
    // Performance settings
    bool enable_parallel_analysis = true;
    double analysis_resolution = 0.1;      // mm - geometry analysis resolution
    int max_adaptation_layers = 1000;      // Limit complexity for large models
    
    // Advanced features
    bool enable_ai_height_optimization = false; // ML-based height optimization
    bool enable_material_flow_compensation = true; // Adjust for flow variations
    bool enable_thermal_considerations = false; // Consider cooling/heating effects
    
    // Validation and safety
    bool validate_layer_adhesion = true;    // Check inter-layer bonding
    bool validate_print_reliability = true; // Overall reliability checks
    double safety_factor = 1.1;            // Safety multiplier for constraints
};

/**
 * @brief Dynamic layer height generator for adaptive printing
 */
class DynamicLayerHeightGenerator {
public:
    /**
     * @brief Constructor
     */
    DynamicLayerHeightGenerator();
    
    /**
     * @brief Destructor
     */
    ~DynamicLayerHeightGenerator();
    
    /**
     * @brief Generate adaptive layer heights for entire model
     * @param model_contours Layer contours for entire model (Z-sorted)
     * @param z_positions Original uniform Z positions
     * @param params Dynamic height parameters
     * @return Complete layer height analysis with optimized heights
     */
    LayerHeightAnalysis generate_adaptive_layers(
        const std::vector<geometry::Polygons>& model_contours,
        const std::vector<double>& z_positions,
        const DynamicHeightParams& params
    );
    
    /**
     * @brief Analyze surface curvature for layer height optimization
     * @param contours Layer boundary polygons
     * @param z_position Current Z height
     * @param params Analysis parameters
     * @return Recommended layer height based on curvature analysis
     */
    double analyze_surface_curvature(
        const geometry::Polygons& contours,
        double z_position,
        const DynamicHeightParams& params
    );
    
    /**
     * @brief Generate scarf joints between layers
     * @param from_layer Source layer for scarf transition
     * @param to_layer Target layer for scarf transition  
     * @param scarf_type Type of scarf joint to create
     * @param params Scarf generation parameters
     * @return Vector of intermediate layers creating smooth scarf transition
     */
    std::vector<DynamicLayer> generate_scarf_transition(
        const DynamicLayer& from_layer,
        const DynamicLayer& to_layer,
        ScarfType scarf_type,
        const DynamicHeightParams& params
    );
    
    /**
     * @brief Optimize layer heights for fine details
     * @param contours Layer boundaries containing details
     * @param base_height Starting layer height
     * @param params Detail optimization parameters
     * @return Optimized height for detail preservation
     */
    double optimize_for_details(
        const geometry::Polygons& contours,
        double base_height,
        const DynamicHeightParams& params
    );
    
    /**
     * @brief Smooth layer height transitions
     * @param layers Input layers with potentially abrupt height changes
     * @param smoothing_distance Distance over which to smooth transitions
     * @return Smoothed layers with gradual height changes
     */
    std::vector<DynamicLayer> smooth_height_transitions(
        const std::vector<DynamicLayer>& layers,
        double smoothing_distance
    );

private:
    // Geometric analysis algorithms
    double calculate_layer_curvature(
        const geometry::Polygons& contours,
        double resolution
    );
    
    double detect_fine_details(
        const geometry::Polygons& contours,
        double detail_threshold
    );
    
    double calculate_overhang_area(
        const geometry::Polygons& current_layer,
        const geometry::Polygons& previous_layer
    );
    
    // Height optimization algorithms
    double optimize_height_for_quality(
        const geometry::Polygons& contours,
        double base_height,
        const DynamicHeightParams& params
    );
    
    double optimize_height_for_speed(
        const geometry::Polygons& contours,
        double base_height,
        const DynamicHeightParams& params
    );
    
    double calculate_optimal_scarf_angle(
        const DynamicLayer& from_layer,
        const DynamicLayer& to_layer,
        const DynamicHeightParams& params
    );
    
    // Scarf joint generation
    std::vector<geometry::Point2D> generate_scarf_profile(
        ScarfType type,
        double start_height,
        double end_height,
        double transition_length
    );
    
    DynamicLayer create_scarf_layer(
        const DynamicLayer& base_layer,
        double height_ratio,
        double scarf_progress,
        const DynamicHeightParams& params
    );
    
    // Quality and performance prediction
    double predict_surface_quality(
        const DynamicLayer& layer,
        const DynamicHeightParams& params
    );
    
    double predict_dimensional_accuracy(
        const DynamicLayer& layer,
        const DynamicHeightParams& params
    );
    
    double predict_print_reliability(
        const DynamicLayer& layer,
        const DynamicHeightParams& params
    );
    
    double estimate_layer_print_time(
        const DynamicLayer& layer,
        const config::PrintConfig& print_config
    );
    
    // Constraint validation and correction
    bool validate_layer_height(double height, const LayerHeightConstraints& constraints);
    double correct_invalid_height(double height, const LayerHeightConstraints& constraints);
    
    bool validate_height_transition(
        double from_height,
        double to_height,
        const LayerHeightConstraints& constraints
    );
    
    std::pair<double, double> correct_transition(
        double from_height,
        double to_height,
        const LayerHeightConstraints& constraints
    );
    
    // Advanced analysis
    double calculate_thermal_considerations(
        const DynamicLayer& layer,
        const DynamicHeightParams& params
    );
    
    double analyze_material_flow_impact(
        double height,
        const geometry::Polygons& contours
    );
    
    // Utility functions
    double interpolate_height(
        double from_height,
        double to_height,
        double progress,
        ScarfType transition_type
    );
    
    std::vector<double> create_smooth_transition_curve(
        double start_height,
        double end_height,
        int num_steps,
        double smoothness
    );
    
    // Statistics and debugging
    struct AnalysisStats {
        int layers_analyzed = 0;
        int height_adaptations = 0;
        int scarf_joints_created = 0;
        double total_analysis_time = 0.0;
        double average_quality_improvement = 0.0;
        double average_time_impact = 0.0;
    };
    
    AnalysisStats stats_;
    
    // Progress reporting
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);
};

/**
 * @brief High-level convenience functions for common layer height tasks
 */

/**
 * @brief Simple adaptive layer heights with automatic parameters
 * @param model_contours All layer contours for the model
 * @param base_height Starting layer height
 * @param quality_focus Quality vs speed balance (0.0-1.0)
 * @return Optimized layer heights
 */
std::vector<double> generate_simple_adaptive_heights(
    const std::vector<geometry::Polygons>& model_contours,
    double base_height = 0.20,
    double quality_focus = 0.7
);

/**
 * @brief Create scarf joints between specific layers
 * @param layer_heights Input uniform layer heights
 * @param scarf_start_layer Layer index to start scarf
 * @param scarf_end_layer Layer index to end scarf
 * @param scarf_angle Scarf joint angle in radians
 * @return Modified heights with scarf transitions
 */
std::vector<double> create_scarf_joints(
    const std::vector<double>& layer_heights,
    int scarf_start_layer,
    int scarf_end_layer,
    double scarf_angle = M_PI / 6.0
);

/**
 * @brief Optimize heights for curved surfaces
 * @param contours Layer boundaries
 * @param base_heights Starting layer heights
 * @param curvature_sensitivity How responsive to curves (0.5-2.0)
 * @return Curvature-optimized layer heights
 */
std::vector<double> optimize_for_curved_surfaces(
    const std::vector<geometry::Polygons>& contours,
    const std::vector<double>& base_heights,
    double curvature_sensitivity = 1.0
);

/**
 * @brief Calculate print time impact of adaptive heights
 * @param uniform_heights Original uniform heights
 * @param adaptive_heights Adaptive heights
 * @param print_speed Print speed in mm/s
 * @return Time difference in minutes (negative = faster, positive = slower)
 */
double calculate_time_impact(
    const std::vector<double>& uniform_heights,
    const std::vector<double>& adaptive_heights,
    double print_speed = 50.0
);

/**
 * @brief Validate layer height sequence for printability
 * @param heights Layer height sequence
 * @param constraints Height constraints
 * @return Vector of validation errors (empty if valid)
 */
std::vector<std::string> validate_height_sequence(
    const std::vector<double>& heights,
    const LayerHeightConstraints& constraints
);

/**
 * @brief Estimate surface quality improvement from adaptive heights
 * @param uniform_analysis Analysis with uniform heights
 * @param adaptive_analysis Analysis with adaptive heights  
 * @return Quality improvement factor (1.0 = no change, >1.0 = improvement)
 */
double estimate_surface_quality_improvement(
    const LayerHeightAnalysis& uniform_analysis,
    const LayerHeightAnalysis& adaptive_analysis
);

} // namespace slicing
} // namespace turbo_snail