/**
 * @file surface_optimizer.hpp
 * @brief Advanced surface optimization system for professional 3D printing
 *
 * This module implements sophisticated surface optimization algorithms including:
 * - Intelligent seam placement and hiding
 * - Arc welding for smooth curved surfaces
 * - Surface quality prediction and enhancement
 * - Vibration compensation and resonance avoidance
 * - Adaptive surface finish optimization
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include "algorithms/arc_welder.hpp"
#include "multimat/seam_painting.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <queue>

namespace turbo_snail {
namespace surface {

/**
 * @brief Surface optimization strategies
 */
enum class SurfaceStrategy {
    QUALITY_PRIORITY,      // Prioritize surface quality over speed
    SPEED_PRIORITY,        // Prioritize print speed
    BALANCED,              // Balance between quality and speed
    CUSTOM                 // Custom optimization profile
};

/**
 * @brief Surface quality metrics
 */
enum class QualityMetric {
    VISUAL_SMOOTHNESS,     // Visual smoothness of surfaces
    SEAM_VISIBILITY,       // Visibility of seams
    SURFACE_ACCURACY,      // Geometric accuracy
    LAYER_ALIGNMENT,       // Layer-to-layer alignment
    OVERHANG_QUALITY,      // Quality of overhanging surfaces
    DETAIL_REPRODUCTION    // Fine detail reproduction
};

/**
 * @brief Vibration compensation modes
 */
enum class VibrationMode {
    DISABLED,              // No vibration compensation
    ADAPTIVE_DAMPING,      // Adaptive damping based on frequency
    RESONANCE_AVOIDANCE,   // Avoid resonance frequencies
    ACTIVE_COMPENSATION    // Active vibration compensation
};

/**
 * @brief Surface optimization configuration
 */
struct SurfaceOptimizationConfig {
    // Basic optimization settings
    SurfaceStrategy strategy = SurfaceStrategy::BALANCED;
    double quality_threshold = 0.8;          // Minimum quality score (0.0-1.0)
    bool enable_adaptive_optimization = true; // Enable adaptive optimization

    // Seam optimization
    bool enable_seam_hiding = true;          // Enable intelligent seam placement
    multimat::SeamStrategy seam_strategy = multimat::SeamStrategy::HIDE_IN_DETAILS;
    double seam_visibility_weight = 0.3;    // Weight for seam visibility in optimization

    // Arc welding settings
    bool enable_arc_welding = true;          // Enable G2/G3 arc generation
    algorithms::ArcWeldConfig arc_weld_config;
    double arc_smoothness_weight = 0.4;     // Weight for arc smoothness

    // Vibration compensation
    VibrationMode vibration_mode = VibrationMode::ADAPTIVE_DAMPING;
    double max_allowable_vibration = 0.1;   // Maximum allowable vibration (mm)
    std::vector<double> resonance_frequencies; // Known resonance frequencies

    // Surface quality prediction
    bool enable_quality_prediction = true;    // Predict surface quality before printing
    bool enable_real_time_adjustment = false; // Real-time quality adjustment
    double quality_prediction_accuracy = 0.9; // Target prediction accuracy

    // Advanced parameters
    bool enable_layer_alignment = true;      // Optimize layer-to-layer alignment
    bool enable_overhang_optimization = true; // Optimize overhanging surfaces
    bool enable_detail_enhancement = true;    // Enhance fine details

    // Performance settings
    bool use_gpu_acceleration = false;       // GPU acceleration for complex calculations
    bool use_parallel_processing = true;     // Multi-threaded optimization
    int max_optimization_threads = 4;        // Maximum optimization threads
    bool enable_caching = true;              // Cache optimization results

    // Validation settings
    bool validate_optimization = true;        // Validate optimization results
    bool check_surface_integrity = true;      // Check surface integrity
    double surface_tolerance = 0.05;         // Surface tolerance (mm)

    SurfaceOptimizationConfig() = default;
};

/**
 * @brief Surface quality assessment result
 */
struct SurfaceQualityAssessment {
    double overall_score;                     // Overall quality score (0.0-1.0)
    std::map<QualityMetric, double> metric_scores; // Individual metric scores
    std::vector<std::string> issues;         // Quality issues identified
    std::vector<std::string> recommendations; // Improvement recommendations

    // Detailed analysis
    double seam_visibility_score;            // Seam visibility score
    double surface_smoothness_score;          // Surface smoothness score
    double geometric_accuracy_score;         // Geometric accuracy score
    double detail_reproduction_score;        // Detail reproduction score

    // Prediction confidence
    double prediction_confidence;            // Confidence in quality prediction
    std::vector<double> prediction_uncertainty; // Uncertainty estimates

    SurfaceQualityAssessment() : overall_score(0.0), seam_visibility_score(0.0),
                                surface_smoothness_score(0.0), geometric_accuracy_score(0.0),
                                detail_reproduction_score(0.0), prediction_confidence(0.0) {}
};

/**
 * @brief Surface optimization result
 */
struct SurfaceOptimizationResult {
    std::vector<geometry::PathSegment> optimized_toolpath;
    std::vector<algorithms::ArcSegment> arc_segments;
    std::vector<multimat::SeamPlacement> seam_placements;

    // Quality improvements
    SurfaceQualityAssessment original_quality;
    SurfaceQualityAssessment optimized_quality;
    double quality_improvement;               // Quality improvement percentage

    // Performance metrics
    double optimization_time_ms;              // Optimization time in milliseconds
    size_t arcs_generated;                   // Number of arc segments generated
    size_t seams_optimized;                  // Number of seams optimized
    double path_length_reduction;            // Path length reduction percentage

    // Vibration analysis
    double max_vibration_amplitude;          // Maximum vibration amplitude
    double vibration_reduction;               // Vibration reduction percentage
    std::vector<double> vibration_profile;   // Vibration profile over time

    // Validation results
    bool optimization_successful;              // Was optimization successful
    std::vector<std::string> validation_errors;    // Validation errors
    std::vector<std::string> optimization_notes;    // Optimization notes

    SurfaceOptimizationResult() : quality_improvement(0.0), optimization_time_ms(0.0),
                                  arcs_generated(0), seams_optimized(0), path_length_reduction(0.0),
                                  max_vibration_amplitude(0.0), vibration_reduction(0.0),
                                  optimization_successful(false) {}
};

/**
 * @brief Advanced surface optimization system
 *
 * This class integrates seam painting, arc welding, and vibration compensation
 * to provide comprehensive surface optimization for professional 3D printing.
 */
class SurfaceOptimizer {
public:
    explicit SurfaceOptimizer(const SurfaceOptimizationConfig& config = SurfaceOptimizationConfig());
    ~SurfaceOptimizer();

    // Main optimization interface
    SurfaceOptimizationResult optimize_surface(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh,
        const geometry::Layers& layers
    );

    SurfaceOptimizationResult optimize_layer_surface(
        const std::vector<geometry::PathSegment>& layer_toolpath,
        const geometry::Mesh& mesh,
        double layer_height,
        size_t layer_index
    );

    // Quality assessment
    SurfaceQualityAssessment assess_surface_quality(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh
    );

    SurfaceQualityAssessment predict_optimized_quality(
        const SurfaceOptimizationResult& optimization_result
    );

    // Vibration analysis and compensation
    std::vector<double> analyze_vibration_profile(
        const std::vector<geometry::PathSegment>& toolpath,
        double print_speed
    );

    std::vector<geometry::PathSegment> compensate_vibration(
        const std::vector<geometry::PathSegment>& toolpath,
        const std::vector<double>& vibration_profile
    );

    // Arc welding integration
    std::vector<algorithms::ArcSegment> generate_surface_arcs(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh
    );

    algorithms::ArcWeldResult optimize_surface_curves(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Layers& layers
    );

    // Seam optimization
    std::vector<multimat::SeamPlacement> optimize_surface_seams(
        const geometry::Mesh& mesh,
        const geometry::Layers& layers
    );

    multimat::SeamPaintingEngine& get_seam_painting_engine();
    const multimat::SeamPaintingEngine& get_seam_painting_engine() const;

    // Layer-by-layer optimization
    std::vector<SurfaceOptimizationResult> optimize_multi_layer_surface(
        const std::vector<std::vector<geometry::PathSegment>>& layer_toolpaths,
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    // Adaptive optimization
    SurfaceOptimizationResult adaptively_optimize(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh,
        const SurfaceQualityAssessment& quality_target
    );

    // Real-time optimization (for integration with printing system)
    bool enable_real_time_optimization();
    void disable_real_time_optimization();
    bool is_real_time_optimization_enabled() const;

    SurfaceOptimizationResult optimize_in_real_time(
        const std::vector<geometry::PathSegment>& current_toolpath,
        const geometry::Mesh& mesh,
        double current_print_quality
    );

    // Configuration management
    void set_config(const SurfaceOptimizationConfig& config);
    const SurfaceOptimizationConfig& get_config() const;
    void set_quality_target(double target_score);

    // Progress and callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_quality_callback(std::function<void(const SurfaceQualityAssessment&)> callback);

    // Analysis and reporting
    void print_optimization_report(const SurfaceOptimizationResult& result) const;
    std::string get_optimization_statistics() const;
    std::vector<std::string> get_optimization_recommendations() const;

    // Validation and testing
    bool validate_optimization_result(const SurfaceOptimizationResult& result) const;
    std::vector<std::string> get_validation_warnings() const;
    double calculate_optimization_confidence(const SurfaceOptimizationResult& result) const;

    // Export and persistence
    bool save_optimization_profile(const std::string& filepath) const;
    bool load_optimization_profile(const std::string& filepath);
    bool export_optimization_report(const std::string& filepath, const SurfaceOptimizationResult& result) const;

private:
    // Core optimization algorithms
    SurfaceOptimizationResult run_optimization_pipeline(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh,
        const geometry::Layers& layers
    );

    SurfaceQualityAssessment perform_quality_assessment(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh
    );

    // Component integrations
    void initialize_arc_welder();
    void initialize_seam_painter();
    void initialize_vibration_analyzer();

    // Optimization strategies
    SurfaceOptimizationResult apply_quality_priority_strategy(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh
    );

    SurfaceOptimizationResult apply_speed_priority_strategy(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh
    );

    SurfaceOptimizationResult apply_balanced_strategy(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh
    );

    // Vibration analysis algorithms
    std::vector<double> calculate_resonance_frequencies(const geometry::Mesh& mesh);
    std::vector<double> simulate_vibration_response(
        const std::vector<geometry::PathSegment>& toolpath,
        double print_speed
    );

    // Quality prediction algorithms
    double predict_seam_visibility(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Mesh& mesh
    );

    double predict_surface_smoothness(
        const std::vector<algorithms::ArcSegment>& arcs,
        const geometry::Mesh& mesh
    );

    // Adaptive optimization algorithms
    SurfaceOptimizationResult refine_optimization(
        const SurfaceOptimizationResult& initial_result,
        const SurfaceQualityAssessment& quality_target
    );

    double calculate_optimization_potential(
        const SurfaceQualityAssessment& current_quality,
        const SurfaceQualityAssessment& target_quality
    );

    // Multi-layer optimization
    SurfaceOptimizationResult optimize_with_layer_context(
        const std::vector<geometry::PathSegment>& current_toolpath,
        const std::vector<geometry::PathSegment>& previous_layer,
        const std::vector<geometry::PathSegment>& next_layer,
        const geometry::Mesh& mesh
    );

    // Performance optimization
    void initialize_acceleration_structures();
    void cleanup_acceleration_structures();

    void process_optimization_parallel(
        const std::vector<std::vector<geometry::PathSegment>>& toolpath_segments,
        std::vector<SurfaceOptimizationResult>& results
    );

    // Progress and threading
    void update_progress(double progress);
    void notify_quality_assessment(const SurfaceQualityAssessment& assessment);

    // Member variables
    SurfaceOptimizationConfig config_;
    std::unique_ptr<algorithms::ArcWelder> arc_welder_;
    std::unique_ptr<multimat::SeamPaintingEngine> seam_painter_;
    std::function<void(double)> progress_callback_;
    std::function<void(const SurfaceQualityAssessment&)> quality_callback_;

    // Optimization state
    bool real_time_optimization_enabled_;
    double quality_target_;
    std::vector<SurfaceOptimizationResult> optimization_history_;

    // Performance tracking
    mutable struct {
        size_t optimization_runs = 0;
        size_t quality_assessments = 0;
        size_t arc_generation_operations = 0;
        size_t seam_optimization_operations = 0;
        double total_optimization_time = 0.0;
        double quality_assessment_time = 0.0;
        double arc_generation_time = 0.0;
        double seam_optimization_time = 0.0;
        double average_quality_improvement = 0.0;
    } stats_;

    // Cache for optimization results
    std::unordered_map<std::string, SurfaceOptimizationResult> optimization_cache_;
    std::unordered_map<std::string, SurfaceQualityAssessment> quality_cache_;

    // Spatial acceleration structures
    void* spatial_accelerator_ = nullptr;
    bool accelerator_initialized_ = false;

    // Vibration analysis context
    struct VibrationAnalysisContext {
        std::vector<double> resonance_frequencies;
        double damping_coefficient;
        std::vector<double> frequency_response;
    } vibration_context_;
};

// Factory functions for common configurations
SurfaceOptimizationConfig create_high_quality_config();
SurfaceOptimizationConfig create_speed_optimized_config();
SurfaceOptimizationConfig create_balanced_config();
SurfaceOptimizationConfig create_prototype_config();
SurfaceOptimizationConfig create_production_config();

// Utility functions
double calculate_surface_quality_score(const SurfaceQualityAssessment& assessment);
bool meets_quality_requirements(const SurfaceQualityAssessment& assessment, double threshold);
std::vector<std::string> generate_quality_improvement_suggestions(const SurfaceQualityAssessment& assessment);
double estimate_optimization_time(const geometry::Mesh& mesh, const SurfaceOptimizationConfig& config);

} // namespace surface
} // namespace turbo_snail