/**
 * @file adaptive_layer_height.hpp
 * @brief Adaptive layer height adjustment system for surface quality optimization
 *
 * This module implements intelligent layer height adjustment algorithms that
 * dynamically modify layer heights based on surface geometry, quality requirements,
 * and print performance considerations.
 */

#pragma once

#include <vector>
#include <memory>
#include <string>
#include <map>
#include <unordered_map>
#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <Eigen/Dense>
#include <functional>

namespace turbo_snail {
namespace engine {
namespace algorithms {

/**
 * @brief Layer height adaptation strategies
 */
enum class AdaptationStrategy {
    QUALITY_PRIORITY,      // Prioritize surface quality over speed
    SPEED_PRIORITY,        // Prioritize print speed
    BALANCED,              // Balance between quality and speed
    SURFACE_AWARE,         // Adapt based on surface geometry
    FEATURE_PRESERVING,    // Preserve fine features
    STRUCTURAL_OPTIMIZED,  // Optimize for structural integrity
    CUSTOM                 // Custom adaptation profile
};

/**
 * @brief Surface quality requirements
 */
enum class QualityRequirement {
    VISUAL_EXCELLENCE,     // Maximum visual quality
    FUNCTIONAL_PRECISION,  // High dimensional accuracy
    PROTOTYPE_STANDARD,    // Good quality for prototyping
    RAPID_PRODUCTION,      // Fast production with acceptable quality
    CONCEPTUAL_MODEL       // Basic quality for visualization
};

/**
 * @brief Layer height adaptation triggers
 */
enum class AdaptationTrigger {
    SURFACE_ANGLE,         // Surface angle changes
    FEATURE_SIZE,          // Small features detected
    CURVATURE_CHANGE,      // Curvature variations
    DETAIL_COMPLEXITY,     // Complex details present
    OVERHANG_DETECTION,    // Overhangs detected
    QUALITY_THRESHOLD,     // Quality requirements change
    PERFORMANCE_TARGET     // Speed/strength targets
};

/**
 * @brief Adaptive layer height configuration
 */
struct AdaptiveLayerConfig {
    // Basic adaptation settings
    AdaptationStrategy strategy = AdaptationStrategy::BALANCED;
    QualityRequirement quality_requirement = QualityRequirement::PROTOTYPE_STANDARD;
    bool enable_adaptive_heights = true;      // Enable adaptive layer heights
    double min_layer_height = 0.04;         // Minimum layer height (mm)
    double max_layer_height = 0.32;         // Maximum layer height (mm)
    double base_layer_height = 0.2;          // Base layer height (mm)

    // Quality parameters
    double quality_threshold = 0.7;          // Quality threshold for adaptation
    double surface_angle_threshold = 45.0;   // Surface angle threshold for height adjustment (degrees)
    double feature_size_threshold = 1.0;     // Feature size threshold (mm)
    double curvature_threshold = 0.1;       // Curvature threshold for adaptation

    // Performance parameters
    double speed_improvement_target = 0.3;   // Target speed improvement (30%)
    double quality_improvement_target = 0.2; // Target quality improvement (20%)
    double material_savings_target = 0.15;   // Target material savings (15%)

    // Constraint parameters
    bool respect_min_wall_thickness = true;   // Respect minimum wall thickness
    double min_wall_thickness = 0.4;         // Minimum wall thickness (mm)
    bool ensure_layer_adhesion = true;        // Ensure proper layer adhesion
    double max_height_ratio = 2.0;            // Maximum ratio between adjacent layer heights

    // Advanced parameters
    bool enable_surface_analysis = true;     // Enable detailed surface analysis
    bool enable_feature_detection = true;    // Enable automatic feature detection
    bool enable_curvature_adaptation = true;  // Enable curvature-based adaptation
    bool enable_overhang_optimization = true;  // Enable overhang-specific optimization

    // Smoothness parameters
    bool enable_smooth_transitions = true;    // Enable smooth height transitions
    double transition_smoothness = 0.5;      // Transition smoothness factor (0.0-1.0)
    int transition_layers = 3;               // Number of layers for height transitions

    // Validation parameters
    bool validate_adaptation = true;          // Validate adaptation results
    bool check_printability = true;           // Check if adapted heights are printable
    double safety_margin = 0.02;             // Safety margin for height calculations (mm)

    AdaptiveLayerConfig() = default;
};

/**
 * @brief Layer height adjustment result
 */
struct LayerHeightAdjustment {
    size_t layer_index;                      // Index of the adjusted layer
    double original_height;                   // Original layer height (mm)
    double adjusted_height;                   // Adjusted layer height (mm)
    double height_ratio;                      // Ratio of adjusted/original height
    AdaptationTrigger trigger;               // Trigger for this adjustment
    double quality_score;                     // Predicted quality score (0.0-1.0)
    double speed_improvement;                 // Speed improvement factor
    std::vector<std::string> reasons;        // Reasons for adjustment
    std::vector<std::string> warnings;       // Warnings about this adjustment

    LayerHeightAdjustment() : layer_index(0), original_height(0.2), adjusted_height(0.2),
                              height_ratio(1.0), trigger(AdaptationTrigger::QUALITY_THRESHOLD),
                              quality_score(0.7), speed_improvement(0.0) {}
};

/**
 * @brief Complete adaptive layer height analysis
 */
struct AdaptiveLayerAnalysis {
    // Overall adaptation results
    std::vector<LayerHeightAdjustment> adjustments; // All layer height adjustments
    double overall_quality_improvement = 0.0;     // Overall quality improvement
    double overall_speed_improvement = 0.0;       // Overall speed improvement
    double material_savings_percent = 0.0;        // Material savings percentage
    double total_height_adjustment = 0.0;         // Total height adjustment

    // Quality metrics
    double average_quality_score = 0.0;           // Average quality score
    double min_quality_score = 0.0;               // Minimum quality score
    double quality_uniformity = 0.0;              // Quality uniformity score
    std::map<size_t, double> layer_quality_scores; // Quality scores by layer

    // Performance metrics
    double estimated_print_time_reduction = 0.0;   // Estimated print time reduction
    double estimated_material_reduction = 0.0;     // Estimated material reduction
    std::map<size_t, double> layer_speed_factors; // Speed factors by layer

    // Adaptation statistics
    int layers_adjusted = 0;                      // Number of layers adjusted
    int layers_quality_optimized = 0;             // Layers optimized for quality
    int layers_speed_optimized = 0;                // Layers optimized for speed
    double average_adjustment_factor = 0.0;       // Average height adjustment factor

    // Surface analysis results
    std::vector<AdaptationTrigger> active_triggers; // Active adaptation triggers
    std::map<size_t, double> surface_angles;     // Surface angles by layer
    std::map<size_t, double> curvature_values;    // Curvature values by layer
    std::map<size_t, double> feature_sizes;       // Feature sizes by layer

    // Validation results
    bool adaptation_successful = false;             // Was adaptation successful
    std::vector<std::string> validation_errors;    // Validation errors
    std::vector<std::string> recommendations;      // Improvement recommendations
    bool meets_printability_constraints = true;    // Meets printability constraints

    // Performance metrics
    double adaptation_time_ms = 0.0;              // Adaptation computation time
    size_t layers_analyzed = 0;                    // Number of layers analyzed
    size_t surface_points_processed = 0;          // Number of surface points processed

    AdaptiveLayerAnalysis() : overall_quality_improvement(0.0), overall_speed_improvement(0.0),
                             material_savings_percent(0.0), total_height_adjustment(0.0),
                             average_quality_score(0.0), min_quality_score(0.0),
                             quality_uniformity(0.0), estimated_print_time_reduction(0.0),
                             estimated_material_reduction(0.0), layers_adjusted(0),
                             layers_quality_optimized(0), layers_speed_optimized(0),
                             average_adjustment_factor(0.0), adaptation_successful(false),
                             adaptation_time_ms(0.0), layers_analyzed(0),
                             surface_points_processed(0), meets_printability_constraints(true) {}
};

/**
 * @brief Adaptive layer height optimizer
 *
 * This class provides intelligent layer height adjustment capabilities that
 * optimize surface quality while maintaining print efficiency.
 */
class AdaptiveLayerOptimizer {
public:
    explicit AdaptiveLayerOptimizer(const AdaptiveLayerConfig& config = AdaptiveLayerConfig());
    ~AdaptiveLayerOptimizer();

    // Main optimization interface
    AdaptiveLayerAnalysis optimize_layer_heights(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_layer_heights,
        const config::PrintConfig& print_config);

    AdaptiveLayerAnalysis optimize_for_surface_quality(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_layer_heights,
        const config::PrintConfig& print_config);

    AdaptiveLayerAnalysis optimize_for_print_speed(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_layer_heights,
        const config::PrintConfig& print_config);

    // Region-specific optimization
    AdaptiveLayerAnalysis optimize_region(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const geometry::Polygon& region_boundary,
        const std::vector<double>& base_layer_heights,
        const config::PrintConfig& print_config);

    // Feature-aware optimization
    AdaptiveLayerAnalysis optimize_with_feature_detection(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_layer_heights,
        const config::PrintConfig& print_config);

    // Real-time adaptation
    LayerHeightAdjustment adapt_single_layer(
        size_t layer_index,
        const std::shared_ptr<geometry::Mesh>& mesh,
        double current_height,
        const config::PrintConfig& print_config);

    // Surface analysis methods
    std::map<size_t, double> analyze_surface_angles(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& layer_heights);

    std::map<size_t, double> analyze_curvature_profiles(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& layer_heights);

    std::map<size_t, double> detect_feature_sizes(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& layer_heights);

    // Quality prediction
    double predict_layer_quality(
        size_t layer_index,
        double layer_height,
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    std::vector<double> predict_quality_profile(
        const std::vector<double>& layer_heights,
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    // Validation and constraint checking
    bool validate_layer_heights(
        const std::vector<double>& layer_heights,
        const AdaptiveLayerConfig& config);

    bool check_printability_constraints(
        const std::vector<double>& layer_heights,
        const config::PrintConfig& print_config);

    std::vector<std::string> identify_constraint_violations(
        const std::vector<double>& layer_heights,
        const AdaptiveLayerConfig& config);

    // Optimization strategies
    AdaptiveLayerAnalysis apply_quality_priority_strategy(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_heights,
        const config::PrintConfig& print_config);

    AdaptiveLayerAnalysis apply_speed_priority_strategy(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_heights,
        const config::PrintConfig& print_config);

    AdaptiveLayerAnalysis apply_balanced_strategy(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_heights,
        const config::PrintConfig& print_config);

    // Advanced adaptation methods
    AdaptiveLayerAnalysis apply_surface_aware_adaptation(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_heights,
        const config::PrintConfig& print_config);

    AdaptiveLayerAnalysis apply_curvature_adaptive_adaptation(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_heights,
        const config::PrintConfig& print_config);

    // Configuration management
    void set_config(const AdaptiveLayerConfig& config);
    const AdaptiveLayerConfig& get_config() const;
    void set_adaptation_strategy(AdaptationStrategy strategy);
    void set_quality_requirement(QualityRequirement requirement);

    // Progress and callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_adaptation_callback(std::function<void(const LayerHeightAdjustment&)> callback);

    // Export and reporting
    bool save_adaptation_profile(const std::string& filepath) const;
    bool load_adaptation_profile(const std::string& filepath);
    std::string generate_adaptation_report(const AdaptiveLayerAnalysis& analysis) const;

private:
    // Core optimization algorithms
    std::vector<double> optimize_height_sequence(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_heights,
        const config::PrintConfig& print_config,
        AdaptiveLayerAnalysis& analysis);

    std::vector<double> apply_smooth_transitions(
        const std::vector<double>& raw_heights,
        const AdaptiveLayerConfig& config);

    // Surface analysis algorithms
    double calculate_surface_angle(
        const std::shared_ptr<geometry::Mesh>& mesh,
        double layer_height);

    double calculate_local_curvature(
        const std::shared_ptr<geometry::Mesh>& mesh,
        double layer_height,
        double search_radius = 5.0);

    double detect_min_feature_size(
        const std::shared_ptr<geometry::Mesh>& mesh,
        double layer_height);

    // Quality prediction algorithms
    double calculate_quality_score(
        double layer_height,
        double surface_angle,
        double curvature,
        double feature_size,
        const config::PrintConfig& print_config);

    double calculate_speed_factor(
        double layer_height,
        double base_height,
        const config::PrintConfig& print_config);

    // Constraint validation
    bool validate_height_constraints(
        double height,
        const AdaptiveLayerConfig& config);

    bool validate_height_transition(
        double current_height,
        double next_height,
        const AdaptiveLayerConfig& config);

    bool validate_wall_thickness(
        double layer_height,
        const config::PrintConfig& print_config);

    // Adaptation decision logic
    double calculate_optimal_height(
        double surface_angle,
        double curvature,
        double feature_size,
        AdaptationStrategy strategy,
        const AdaptiveLayerConfig& config);

    AdaptationTrigger determine_adaptation_trigger(
        double surface_angle,
        double curvature,
        double feature_size,
        const AdaptiveLayerConfig& config);

    std::vector<std::string> generate_adjustment_reasons(
        double original_height,
        double adjusted_height,
        AdaptationTrigger trigger,
        double surface_angle,
        double curvature);

    // Performance optimization
    void initialize_acceleration_structures();
    void cleanup_acceleration_structures();

    void process_layers_parallel(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<double>& base_heights,
        std::vector<LayerHeightAdjustment>& adjustments);

    // Analysis utilities
    double calculate_overall_quality_improvement(
        const std::vector<LayerHeightAdjustment>& adjustments);

    double calculate_overall_speed_improvement(
        const std::vector<LayerHeightAdjustment>& adjustments);

    double calculate_material_savings(
        const std::vector<double>& original_heights,
        const std::vector<double>& adapted_heights);

    // Progress and threading
    void update_progress(double progress);
    void notify_adaptation(const LayerHeightAdjustment& adjustment);

    // Member variables
    AdaptiveLayerConfig config_;
    std::function<void(double)> progress_callback_;
    std::function<void(const LayerHeightAdjustment&)> adaptation_callback_;

    // Analysis cache
    std::unordered_map<std::string, std::vector<double>> surface_angle_cache_;
    std::unordered_map<std::string, std::vector<double>> curvature_cache_;

    // Performance tracking
    mutable struct {
        size_t optimization_runs = 0;
        size_t meshes_optimized = 0;
        size_t layers_adjusted = 0;
        double total_optimization_time = 0.0;
        double average_quality_improvement = 0.0;
        double average_speed_improvement = 0.0;
    } stats_;

    // Acceleration structures
    void* spatial_accelerator_ = nullptr;
    bool accelerator_initialized_ = false;
};

// Factory functions for common configurations
AdaptiveLayerConfig create_high_quality_config();
AdaptiveLayerConfig create_speed_optimized_config();
AdaptiveLayerConfig create_balanced_config();
AdaptiveLayerConfig create_feature_preserving_config();
AdaptiveLayerConfig create_prototype_config();

// Utility functions
double calculate_optimal_base_height(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const config::PrintConfig& print_config);

std::vector<double> generate_height_progression(
    double min_height,
    double max_height,
    int num_steps,
    bool smooth_transition = true);

bool validate_height_sequence(
    const std::vector<double>& heights,
    const AdaptiveLayerConfig& config);

std::string adaptation_trigger_to_string(AdaptationTrigger trigger);
AdaptationTrigger string_to_adaptation_trigger(const std::string& str);

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail