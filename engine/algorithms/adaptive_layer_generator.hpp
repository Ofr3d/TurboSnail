/**
 * @file adaptive_layer_generator.hpp
 * @brief Industrial-grade adaptive layer height optimization
 *
 * This module implements sophisticated adaptive layer height algorithms featuring:
 * - Variable layer thickness based on geometry complexity
 * - Quality vs speed optimization modes
 * - Smooth transitions between different layer heights
 * - Integration with existing layer generation systems
 * - Surface quality optimization
 * - Print time optimization
 */

#ifndef ADAPTIVE_LAYER_GENERATOR_HPP
#define ADAPTIVE_LAYER_GENERATOR_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <queue>
#include <map>

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Adaptation strategies for layer height optimization
 */
enum class AdaptationStrategy {
    GEOMETRY_BASED = 0,      // Adapt based on geometric complexity
    CURVATURE_BASED = 1,     // Adapt based on surface curvature
    FEATURE_BASED = 2,       // Adapt based on feature detection
    QUALITY_BASED = 3,       // Adapt based on quality requirements
    SPEED_BASED = 4,         // Adapt based on speed optimization
    HYBRID = 5,              // Hybrid approach combining multiple strategies
    CUSTOM = 6               // Custom adaptation function
};

/**
 * @brief Quality vs speed optimization modes
 */
enum class OptimizationMode {
    MAXIMUM_QUALITY = 0,     // Prioritize surface quality over speed
    HIGH_QUALITY = 1,        // High quality with moderate speed
    BALANCED = 2,            // Balance between quality and speed
    HIGH_SPEED = 3,          // Prioritize speed over quality
    MAXIMUM_SPEED = 4,       // Maximum speed, minimum quality
    CUSTOM = 5               // Custom quality/speed balance
};

/**
 * @brief Layer height adaptation types
 */
enum class LayerAdaptationType {
    NONE = 0,                // No adaptation - uniform layers
    STEPWISE = 1,            // Stepwise adaptation in discrete steps
    CONTINUOUS = 2,          // Continuous smooth adaptation
    ZONE_BASED = 3,          // Zone-based adaptation
    FEATURE_DRIVEN = 4       // Feature-driven adaptation
};

/**
 * @brief Feature types for adaptive layering
 */
enum class FeatureType {
    FLAT_SURFACE = 0,        // Flat horizontal surfaces
    VERTICAL_WALL = 1,       // Vertical walls
    CURVED_SURFACE = 2,      // Curved surfaces
    OVERHANG = 3,            // Overhangs
    DETAIL_AREA = 4,         // High-detail areas
    TRANSITION_ZONE = 5,     // Transition areas
    SUPPORT_INTERFACE = 6,   // Support interfaces
    INVISIBLE_AREA = 7       // Areas not visible in final print
};

/**
 * @brief Layer segment information for adaptive layering
 */
struct LayerSegment {
    double start_height;
    double end_height;
    double layer_height;
    FeatureType feature_type;
    double complexity_score;
    double quality_requirement;
    double curvature;
    std::vector<geometry::Triangle> triangles;

    LayerSegment() : start_height(0.0), end_height(0.0), layer_height(0.0),
                    feature_type(FeatureType::FLAT_SURFACE), complexity_score(0.0),
                    quality_requirement(0.0), curvature(0.0) {}
};

/**
 * @brief Adaptive layer height configuration
 */
struct AdaptiveLayerConfig {
    // Basic configuration
    double base_layer_height = 0.2;          // Base layer height (mm)
    double min_layer_height = 0.05;          // Minimum layer height (mm)
    double max_layer_height = 0.4;           // Maximum layer height (mm)
    double nozzle_diameter = 0.4;            // Nozzle diameter (mm)

    // Adaptation parameters
    AdaptationStrategy strategy = AdaptationStrategy::HYBRID;
    OptimizationMode optimization_mode = OptimizationMode::BALANCED;
    LayerAdaptationType adaptation_type = LayerAdaptationType::CONTINUOUS;

    // Quality vs speed balance
    double quality_weight = 0.6;              // Quality importance (0.0-1.0)
    double speed_weight = 0.4;                // Speed importance (0.0-1.0)
    bool enable_quality_optimization = true;  // Enable quality-based optimization
    bool enable_speed_optimization = true;    // Enable speed-based optimization

    // Complexity thresholds
    double high_complexity_threshold = 0.8;   // Threshold for high complexity (0.0-1.0)
    double medium_complexity_threshold = 0.5; // Threshold for medium complexity (0.0-1.0)
    double low_complexity_threshold = 0.2;    // Threshold for low complexity (0.0-1.0)

    // Layer height mapping
    double high_quality_layer_height = 0.1;    // Layer height for high quality areas (mm)
    double medium_quality_layer_height = 0.2;  // Layer height for medium quality areas (mm)
    double low_quality_layer_height = 0.3;    // Layer height for low quality areas (mm)

    // Transition parameters
    bool enable_smooth_transitions = true;    // Enable smooth transitions between layer heights
    double transition_length = 2.0;           // Transition zone length (mm)
    double max_transition_rate = 0.1;        // Maximum rate of layer height change (mm/layer)

    // Feature-based parameters
    bool enable_feature_detection = true;     // Enable feature-based adaptation
    double detail_detection_threshold = 0.5;  // Threshold for detail detection (mm)
    double curvature_threshold = 0.1;         // Curvature threshold for adaptation
    double overhang_threshold = 45.0;         // Overhang angle threshold (degrees)

    // Advanced parameters
    bool enable_adaptive_infill = true;        // Adapt infill density with layer height
    bool enable_adaptive_speed = true;         // Adapt print speed with layer height
    bool enable_adaptive_temperature = true;   // Adapt temperature with layer height
    bool enable_predictive_adaptation = true;  // Predictive adaptation based on future layers

    // Performance settings
    bool use_gpu_acceleration = false;         // GPU acceleration for complex calculations
    bool use_parallel_processing = true;       // Multi-threaded processing
    int max_threads = 4;                       // Maximum threads
    bool enable_caching = true;                // Cache layer calculations

    // Quality settings
    double resolution_multiplier = 1.0;       // Analysis resolution (0.5-2.0)
    bool enable_layer_validation = true;       // Validate layer heights
    bool enforce_minimum_quality = true;      // Enforce minimum quality standards

    AdaptiveLayerConfig() = default;
};

/**
 * @brief Adaptive layer generation result
 */
struct AdaptiveLayerResult {
    std::vector<LayerSegment> layer_segments;
    std::vector<double> layer_heights;
    geometry::Layers adaptive_layers;

    // Statistics
    double total_layer_count = 0.0;
    double average_layer_height = 0.0;
    double min_used_layer_height = 0.0;
    double max_used_layer_height = 0.0;
    double generation_time_ms = 0.0;

    // Quality metrics
    double quality_score = 0.0;               // Overall quality score (0.0-1.0)
    double speed_efficiency = 0.0;            // Speed efficiency (0.0-1.0)
    double material_efficiency = 0.0;         // Material efficiency (0.0-1.0)
    double surface_quality_score = 0.0;       // Surface quality score (0.0-1.0)

    // Optimization metrics
    double time_saving_percentage = 0.0;      // Time saved compared to uniform layers
    double quality_improvement = 0.0;         // Quality improvement over uniform layers
    double complexity_adaptation_score = 0.0; // How well layers adapt to complexity

    AdaptiveLayerResult() : total_layer_count(0.0), average_layer_height(0.0),
                           min_used_layer_height(0.0), max_used_layer_height(0.0),
                           generation_time_ms(0.0), quality_score(0.0),
                           speed_efficiency(0.0), material_efficiency(0.0),
                           surface_quality_score(0.0), time_saving_percentage(0.0),
                           quality_improvement(0.0), complexity_adaptation_score(0.0) {}
};

/**
 * @brief Industrial-grade adaptive layer height generator
 *
 * This class implements sophisticated adaptive layer generation algorithms that
 * optimize layer heights based on geometric complexity, quality requirements,
 * and print speed considerations.
 */
class AdaptiveLayerGenerator {
public:
    explicit AdaptiveLayerGenerator(const AdaptiveLayerConfig& config = AdaptiveLayerConfig());
    ~AdaptiveLayerGenerator();

    // Main generation methods
    AdaptiveLayerResult generate_adaptive_layers(
        const geometry::TriangleMesh& model,
        const geometry::Layers& base_layers
    );

    AdaptiveLayerResult generate_optimized_layers(
        const geometry::TriangleMesh& model,
        double model_height,
        OptimizationMode mode = OptimizationMode::BALANCED
    );

    // Strategy-specific generation methods
    AdaptiveLayerResult generate_geometry_based_layers(
        const geometry::TriangleMesh& model,
        double model_height
    );

    AdaptiveLayerResult generate_curvature_based_layers(
        const geometry::TriangleMesh& model,
        double model_height
    );

    AdaptiveLayerResult generate_feature_based_layers(
        const geometry::TriangleMesh& model,
        double model_height
    );

    // Analysis methods
    std::vector<LayerSegment> analyze_model_complexity(
        const geometry::TriangleMesh& model,
        double analysis_resolution = 1.0
    );

    double calculate_surface_complexity(
        const geometry::TriangleMesh& model,
        double z_height,
        double analysis_radius = 5.0
    );

    std::vector<FeatureType> detect_features(
        const geometry::TriangleMesh& model,
        double z_height,
        double feature_threshold = 0.5
    );

    // Layer height optimization methods
    std::vector<double> optimize_layer_heights(
        const std::vector<LayerSegment>& segments,
        OptimizationMode mode
    );

    std::vector<double> apply_smooth_transitions(
        const std::vector<double>& raw_heights,
        double transition_rate,
        double min_height,
        double max_height
    );

    std::vector<double> optimize_for_quality(
        const std::vector<LayerSegment>& segments,
        double quality_target
    );

    std::vector<double> optimize_for_speed(
        const std::vector<LayerSegment>& segments,
        double speed_target
    );

    // Quality assessment methods
    double calculate_quality_score(
        const std::vector<double>& layer_heights,
        const std::vector<LayerSegment>& segments
    );

    double calculate_speed_efficiency(
        const std::vector<double>& layer_heights,
        double uniform_height
    );

    double estimate_print_time(
        const std::vector<double>& layer_heights,
        double layer_area
    );

    // Validation methods
    bool validate_layer_heights(const std::vector<double>& layer_heights);
    bool check_printability(const AdaptiveLayerResult& result);
    bool verify_quality_standards(const AdaptiveLayerResult& result);

    // Configuration and utility methods
    void set_config(const AdaptiveLayerConfig& config);
    const AdaptiveLayerConfig& get_config() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Statistics and debugging
    void print_generation_report(const AdaptiveLayerResult& result) const;
    std::string get_algorithm_stats() const;
    void enable_debug_mode(bool enable);

    // Export and analysis
    std::vector<double> get_optimal_layer_heights() const;
    std::map<FeatureType, double> get_feature_statistics() const;
    std::vector<double> get_complexity_profile() const;

private:
    // Core analysis algorithms
    std::vector<LayerSegment> perform_complexity_analysis(
        const geometry::TriangleMesh& model,
        double model_height
    );

    std::vector<double> calculate_optimal_heights_for_segments(
        const std::vector<LayerSegment>& segments
    );

    // Feature detection algorithms
    FeatureType classify_feature(
        const geometry::TriangleMesh& model,
        double z_height,
        double analysis_radius
    );

    std::vector<double> calculate_curvature_profile(
        const geometry::TriangleMesh& model,
        double start_height,
        double end_height,
        double step_size
    );

    // Layer height calculation algorithms
    double calculate_optimal_layer_height(
        const LayerSegment& segment,
        OptimizationMode mode
    );

    double calculate_quality_based_height(
        double complexity,
        double quality_requirement
    );

    double calculate_speed_based_height(
        double complexity,
        double speed_requirement
    );

    // Transition and smoothing algorithms
    std::vector<double> apply_transition_smoothing(
        const std::vector<double>& heights,
        double max_change_rate
    );

    std::vector<double> create_smooth_transition_zones(
        const std::vector<double>& raw_heights,
        double transition_length
    );

    // Quality assessment algorithms
    double assess_surface_quality(
        const std::vector<double>& layer_heights,
        const geometry::TriangleMesh& model
    );

    double calculate_detail_preservation(
        const std::vector<double>& layer_heights,
        const std::vector<LayerSegment>& segments
    );

    // Performance optimization
    void initialize_acceleration_structures();
    void cleanup_acceleration_structures();

    void process_analysis_parallel(
        const std::vector<double>& analysis_heights,
        std::vector<LayerSegment>& results
    );

    // Progress and threading
    void update_progress(double progress);
    void process_generation_parallel(
        const std::vector<geometry::TriangleMesh>& model_partitions,
        std::vector<AdaptiveLayerResult>& results
    );

    // Member variables
    AdaptiveLayerConfig config_;
    std::function<void(double)> progress_callback_;
    bool debug_mode_;

    // Performance tracking
    mutable struct {
        size_t layers_analyzed = 0;
        size_t features_detected = 0;
        size_t complexity_calculations = 0;
        size_t optimization_passes = 0;
        double total_generation_time = 0.0;
        double analysis_time = 0.0;
        double optimization_time = 0.0;
        double transition_time = 0.0;
    } stats_;

    // Feature statistics
    std::map<FeatureType, size_t> feature_counts_;
    std::vector<double> complexity_profile_;
    std::vector<double> optimal_heights_cache_;

    // Spatial acceleration structures
    void* spatial_accelerator_ = nullptr;
    bool accelerator_initialized_ = false;

    // Quality prediction model (simplified)
    struct QualityPredictionModel {
        double quality_factor;
        double speed_factor;
        double material_factor;
    } quality_model_;

    // Caching for performance
    std::unordered_map<std::string, std::vector<LayerSegment>> analysis_cache_;
    std::unordered_map<std::string, std::vector<double>> optimization_cache_;
};

// Factory functions for common configurations
AdaptiveLayerConfig create_quality_config();
AdaptiveLayerConfig create_speed_config();
AdaptiveLayerConfig create_balanced_config();
AdaptiveLayerConfig create_detailed_config();
AdaptiveLayerConfig create_rough_config();

// Utility functions
double estimate_print_time_saving(const AdaptiveLayerResult& result, double uniform_height);
double calculate_optimal_base_height(const geometry::TriangleMesh& model, OptimizationMode mode);
std::vector<double> generate_uniform_heights(double total_height, double layer_height);
bool validate_adaptive_config(const AdaptiveLayerConfig& config);

} // namespace algorithms
} // namespace turbo_snail

#endif // ADAPTIVE_LAYER_GENERATOR_HPP