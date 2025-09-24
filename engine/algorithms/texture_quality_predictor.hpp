/**
 * @file texture_quality_predictor.hpp
 * @brief Texture and surface finish quality prediction system for TurboSnail
 *
 * This module implements advanced algorithms for predicting and analyzing
 * surface texture quality, finish characteristics, and visual appearance
 * of 3D printed parts before manufacturing.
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
 * @brief Surface texture types and characteristics
 */
enum class SurfaceTextureType {
    SMOOTH,              // Smooth, glossy surface
    MATTE,               // Matte, non-reflective surface
    SATIN,               // Semi-gloss surface
    TEXTURED,            // Intentionally textured surface
    GRAINED,             // Grainy surface finish
    WOVEN,               // Woven/cross-hatch pattern
    ORGANIC,             // Organic/natural texture
    INDUSTRIAL,          // Industrial/machined texture
    CUSTOM              // User-defined texture
};

/**
 * @brief Visual quality characteristics
 */
enum class VisualQualityCharacteristic {
    GLOSS_LEVEL,         // Surface gloss/shine
    REFLECTIVITY,        // Light reflectivity
    SURFACE_LUSTER,      // Surface luster/metallic appearance
    COLOR_UNIFORMITY,    // Color consistency
    SURFACE_CLARITY,     // Surface clarity/transparency
    TEXTURE_DEPTH,       // Depth of texture features
    PATTERN_REGULARITY,  // Regularity of surface patterns
    VISUAL_CONTINUITY    // Visual continuity across surfaces
};

/**
 * @brief Quality prediction confidence levels
 */
enum class PredictionConfidence {
    VERY_LOW,            // < 50% confidence
    LOW,                 // 50-65% confidence
    MEDIUM,              // 65-80% confidence
    HIGH,                // 80-90% confidence
    VERY_HIGH            // > 90% confidence
};

/**
 * @brief Texture quality prediction configuration
 */
struct TextureQualityConfig {
    // Prediction parameters
    bool enable_ml_prediction = true;        // Enable machine learning prediction
    bool use_historical_data = true;         // Use historical print data
    bool enable_real_time_analysis = false;   // Real-time quality analysis
    double confidence_threshold = 0.7;      // Minimum confidence threshold
    int prediction_samples = 100;           // Number of samples for prediction

    // Analysis parameters
    bool analyze_surface_chemistry = false;   // Analyze material-surface interaction
    bool analyze_light_interaction = true;   // Analyze light-surface interaction
    bool analyze_texture_formation = true;    // Analyze texture formation mechanics
    bool analyze_print_dynamics = true;       // Analyze printing dynamics

    // Quality standards
    std::map<VisualQualityCharacteristic, double> quality_targets;
    std::map<SurfaceTextureType, double> texture_preferences;
    double minimum_acceptable_quality = 0.6; // Minimum acceptable quality score

    // Advanced parameters
    bool enable_defect_prediction = true;     // Predict surface defects
    bool enable_quality_optimization = true;  // Optimize for quality
    bool enable_material_analysis = true;     // Analyze material properties
    double defect_sensitivity = 0.8;         // Sensitivity to defect detection

    // Performance settings
    bool use_gpu_acceleration = false;      // GPU acceleration for predictions
    int max_analysis_threads = 4;           // Maximum threads for analysis
    bool enable_prediction_caching = true;   // Cache prediction results

    TextureQualityConfig() = default;
};

/**
 * @brief Surface texture analysis result
 */
struct SurfaceTextureAnalysis {
    // Basic texture information
    SurfaceTextureType dominant_texture = SurfaceTextureType::SMOOTH;
    std::map<SurfaceTextureType, double> texture_distribution; // Distribution of texture types

    // Visual quality metrics
    std::map<VisualQualityCharacteristic, double> quality_metrics;
    double overall_visual_quality = 0.0;     // Overall visual quality score (0.0-1.0)
    double aesthetic_score = 0.0;            // Aesthetic quality score
    double functional_score = 0.0;           // Functional quality score

    // Surface characteristics
    double surface_roughness_predicted = 0.0; // Predicted surface roughness (μm)
    double gloss_level_predicted = 0.0;      // Predicted gloss level (0-100)
    double reflectivity_predicted = 0.0;     // Predicted reflectivity (0.0-1.0)
    double texture_depth_predicted = 0.0;   // Predicted texture depth (mm)

    // Quality prediction
    PredictionConfidence prediction_confidence = PredictionConfidence::MEDIUM;
    double confidence_score = 0.0;          // Numerical confidence score (0.0-1.0)
    std::vector<std::string> prediction_basis; // Basis for predictions

    // Defect analysis
    std::map<std::string, double> defect_probabilities; // Probability of various defects
    std::vector<std::string> potential_issues;         // Potential quality issues
    std::vector<std::string> quality_recommendations;  // Quality improvement recommendations

    // Material interaction
    std::map<std::string, double> material_interaction_scores; // Material-surface interaction scores
    double material_compatibility_score = 0.0;       // Material compatibility score

    // Performance metrics
    double analysis_time_ms = 0.0;           // Analysis computation time
    size_t surface_points_analyzed = 0;      // Number of surface points analyzed
    size_t texture_samples_processed = 0;     // Number of texture samples processed

    // Validation results
    bool analysis_successful = false;         // Was analysis successful
    std::vector<std::string> analysis_warnings;  // Analysis warnings
    std::vector<std::string> limitations;      // Analysis limitations

    SurfaceTextureAnalysis() : overall_visual_quality(0.0), aesthetic_score(0.0),
                              functional_score(0.0), surface_roughness_predicted(0.0),
                              gloss_level_predicted(0.0), reflectivity_predicted(0.0),
                              texture_depth_predicted(0.0), confidence_score(0.0),
                              material_compatibility_score(0.0), analysis_time_ms(0.0),
                              surface_points_analyzed(0), texture_samples_processed(0),
                              analysis_successful(false) {}
};

/**
 * @brief Finish quality optimization parameters
 */
struct FinishOptimizationParams {
    // Target quality characteristics
    double target_gloss_level = 0.0;         // Target gloss level (0-100)
    double target_roughness = 0.0;           // Target roughness (μm)
    double target_reflectivity = 0.0;         // Target reflectivity (0.0-1.0)
    SurfaceTextureType target_texture = SurfaceTextureType::SMOOTH;

    // Optimization constraints
    double max_processing_time = 300.0;       // Maximum processing time (seconds)
    double max_material_usage = 1.0;         // Maximum material usage multiplier
    bool prioritize_aesthetics = false;       // Prioritize aesthetics over function
    bool prioritize_function = false;         // Prioritize function over aesthetics

    // Material constraints
    std::vector<std::string> compatible_materials; // Compatible materials
    double min_layer_height = 0.1;           // Minimum layer height (mm)
    double max_layer_height = 0.4;           // Maximum layer height (mm)

    FinishOptimizationParams() = default;
};

/**
 * @brief Texture and finish quality predictor
 *
 * This class provides comprehensive texture and finish quality prediction
 * capabilities using advanced algorithms and machine learning techniques.
 */
class TextureQualityPredictor {
public:
    explicit TextureQualityPredictor(const TextureQualityConfig& config = TextureQualityConfig());
    ~TextureQualityPredictor();

    // Main prediction interface
    SurfaceTextureAnalysis predict_texture_quality(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    SurfaceTextureAnalysis predict_finish_quality(
        const std::vector<geometry::LayerToolpath>& layer_toolpaths,
        const config::PrintConfig& print_config);

    // Region-specific prediction
    SurfaceTextureAnalysis predict_region_quality(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const geometry::Polygon& region_boundary,
        const config::PrintConfig& print_config);

    // Multi-material prediction
    std::vector<SurfaceTextureAnalysis> predict_multi_material_quality(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<config::MaterialProfile>& materials,
        const config::PrintConfig& print_config);

    // Quality optimization
    SurfaceTextureAnalysis optimize_for_quality(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const FinishOptimizationParams& opt_params,
        config::PrintConfig& optimized_config);

    // Real-time quality assessment
    SurfaceTextureAnalysis assess_real_time_quality(
        const std::vector<geometry::LayerToolpath>& current_layer,
        const std::vector<geometry::LayerToolpath>& previous_layers,
        const config::PrintConfig& print_config);

    // Historical analysis and learning
    bool learn_from_historical_data(
        const std::vector<SurfaceTextureAnalysis>& historical_results,
        const std::vector<config::PrintConfig>& corresponding_configs);

    double get_prediction_accuracy() const;
    void update_prediction_model(const SurfaceTextureAnalysis& ground_truth);

    // Advanced analysis methods
    SurfaceTextureAnalysis analyze_light_interaction(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<geometry::Point3D>& light_sources);

    SurfaceTextureAnalysis analyze_surface_chemistry(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::MaterialProfile& material);

    SurfaceTextureAnalysis analyze_texture_formation(
        const std::vector<geometry::LayerToolpath>& toolpaths,
        const config::PrintConfig& print_config);

    // Defect prediction
    std::map<std::string, double> predict_surface_defects(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    std::vector<std::string> identify_quality_issues(
        const SurfaceTextureAnalysis& analysis);

    // Quality comparison
    double compare_quality_predictions(
        const SurfaceTextureAnalysis& prediction1,
        const SurfaceTextureAnalysis& prediction2);

    std::vector<std::string> generate_quality_improvement_suggestions(
        const SurfaceTextureAnalysis& analysis);

    // Configuration management
    void set_config(const TextureQualityConfig& config);
    const TextureQualityConfig& get_config() const;
    void set_quality_targets(const std::map<VisualQualityCharacteristic, double>& targets);

    // Progress and callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_analysis_callback(std::function<void(const SurfaceTextureAnalysis&)> callback);

    // Export and reporting
    bool save_prediction_model(const std::string& filepath) const;
    bool load_prediction_model(const std::string& filepath);
    std::string generate_quality_report(const SurfaceTextureAnalysis& analysis) const;

private:
    // Core prediction algorithms
    SurfaceTextureAnalysis perform_ml_prediction(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    SurfaceTextureAnalysis perform_physics_based_prediction(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    SurfaceTextureAnalysis perform_statistical_prediction(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    // Surface analysis methods
    std::map<SurfaceTextureType, double> analyze_texture_distribution(
        const std::shared_ptr<geometry::Mesh>& mesh);

    std::map<VisualQualityCharacteristic, double> analyze_visual_characteristics(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    double predict_surface_roughness(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    double predict_gloss_level(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    // Light interaction simulation
    std::vector<double> simulate_light_reflection(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const geometry::Point3D& light_source,
        const geometry::Point3D& viewer_position);

    double calculate_surface_reflectivity(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const std::vector<geometry::Point3D>& light_sources);

    // Material interaction analysis
    double analyze_material_surface_interaction(
        const config::MaterialProfile& material,
        SurfaceTextureType texture_type);

    std::map<std::string, double> predict_material_effects(
        const config::MaterialProfile& material,
        const config::PrintConfig& print_config);

    // Defect prediction algorithms
    double predict_layer_roughness(
        const config::PrintConfig& print_config,
        double surface_angle);

    double predict_stringing_probability(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    double predict_warping_risk(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config);

    // Machine learning model (simplified interface)
    struct MLModel {
        std::vector<double> weights;
        double bias;
        bool trained;
        std::vector<std::string> feature_names;

        MLModel() : bias(0.0), trained(false) {}
    };

    bool train_ml_model(
        const std::vector<SurfaceTextureAnalysis>& training_data,
        const std::vector<config::PrintConfig>& training_configs);

    double ml_predict_quality(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const config::PrintConfig& print_config,
        const MLModel& model);

    // Optimization algorithms
    config::PrintConfig optimize_print_parameters(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const FinishOptimizationParams& opt_params,
        SurfaceTextureAnalysis& predicted_quality);

    // Utility methods
    std::vector<double> extract_surface_features(
        const std::shared_ptr<geometry::Mesh>& mesh);

    std::vector<double> extract_print_features(
        const config::PrintConfig& print_config);

    double calculate_confidence_score(
        const SurfaceTextureAnalysis& analysis);

    PredictionConfidence determine_confidence_level(double confidence_score);

    // Performance optimization
    void initialize_prediction_cache();
    void cleanup_prediction_cache();

    void cache_prediction_result(
        const std::string& cache_key,
        const SurfaceTextureAnalysis& result);

    bool get_cached_prediction(
        const std::string& cache_key,
        SurfaceTextureAnalysis& result) const;

    // Progress and threading
    void update_progress(double progress);
    void notify_analysis_complete(const SurfaceTextureAnalysis& analysis);

    // Member variables
    TextureQualityConfig config_;
    std::function<void(double)> progress_callback_;
    std::function<void(const SurfaceTextureAnalysis&)> analysis_callback_;

    // Machine learning models
    MLModel roughness_model_;
    MLModel gloss_model_;
    MLModel overall_quality_model_;
    double prediction_accuracy_;

    // Historical data for learning
    std::vector<SurfaceTextureAnalysis> historical_results_;
    std::vector<config::PrintConfig> historical_configs_;

    // Prediction cache
    std::unordered_map<std::string, SurfaceTextureAnalysis> prediction_cache_;

    // Performance tracking
    mutable struct {
        size_t predictions_made = 0;
        size_t meshes_analyzed = 0;
        double total_prediction_time = 0.0;
        double average_confidence_score = 0.0;
        size_t cache_hits = 0;
        size_t cache_misses = 0;
    } stats_;

    // Analysis context
    bool analysis_context_initialized_;
    void* material_database_; // Material property database
};

// Factory functions for common configurations
TextureQualityConfig create_high_accuracy_prediction_config();
TextureQualityConfig create_fast_prediction_config();
TextureQualityConfig create_detailed_analysis_config();
TextureQualityConfig create_material_focused_config();
TextureQualityConfig create_aesthetic_focused_config();

// Utility functions
std::string texture_type_to_string(SurfaceTextureType type);
SurfaceTextureType string_to_texture_type(const std::string& str);
std::string confidence_level_to_string(PredictionConfidence level);
PredictionConfidence string_to_confidence_level(const std::string& str);

double calculate_quality_improvement_potential(
    const SurfaceTextureAnalysis& current_analysis,
    const SurfaceTextureAnalysis& target_analysis);

std::vector<std::string> get_material_quality_recommendations(
    const config::MaterialProfile& material,
    const SurfaceTextureAnalysis& analysis);

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail