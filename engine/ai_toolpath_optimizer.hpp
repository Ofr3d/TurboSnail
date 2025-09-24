/**
 * @file ai_toolpath_optimizer.hpp
 * @brief AI-Powered Toolpath Optimization System for TurboSnail
 *
 * Implements advanced AI algorithms for toolpath optimization including:
 * - Feature-aware speed adaptation
 * - Smart corner handling
 * - Resonance avoidance
 * - Dynamic quality optimization
 */

#pragma once

#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <chrono>
#include <cmath>

#include "../engine/toolpath_planner.hpp"
#include "../core/geometry/geometry_types.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace ai {

/**
 * @brief AI optimization levels
 */
enum class OptimizationLevel {
    NONE,           // No AI optimization (legacy mode)
    BASIC,          // Basic speed optimization
    ADVANCED,       // Advanced feature-aware optimization
    EXPERT,         // Expert-level with ML predictions
    ULTIMATE        // Ultimate optimization with real-time adaptation
};

/**
 * @brief Feature types for AI analysis
 */
enum class FeatureType {
    STRAIGHT_LINE,      // Straight line segments
    CORNER,             // Corner/turn features
    CURVE,              // Curved segments
    OVERHANG,           // Overhang features
    BRIDGE,             // Bridge features
    INfill_AREA,        // Infill areas
    PERIMETER,          // Perimeter features
    TRAVEL_MOVE,        // Travel moves
    UNKNOWN
};

/**
 * @brief Geometric complexity metrics
 */
struct GeometricComplexity {
    double curvature;           // Local curvature (0-1)
    double sharpness;           // Corner sharpness (0-1)
    double length_ratio;        // Segment length relative to model
    double proximity_factor;    // Proximity to other features
    double overhang_angle;      // Overhang angle (degrees)
    double thermal_mass;       // Estimated thermal mass

    FeatureType feature_type;
    std::vector<double> feature_vector; // ML feature vector
};

/**
 * @brief AI speed optimization parameters
 */
struct SpeedOptimizationParams {
    // Base speeds
    double base_perimeter_speed = 60.0;     // mm/s
    double base_infill_speed = 80.0;        // mm/s
    double base_travel_speed = 120.0;       // mm/s

    // AI optimization parameters
    double max_speed_multiplier = 2.0;     // Maximum speed increase
    double min_speed_multiplier = 0.3;     // Maximum speed reduction
    double quality_weight = 0.7;           // Quality vs speed trade-off (0-1)
    double resonance_threshold = 0.8;       // Resonance avoidance threshold

    // Corner handling
    double corner_slowdown_factor = 0.4;   // Speed reduction at corners
    double corner_angle_threshold = 30.0;   // Degrees
    double corner_smoothing_distance = 2.0; // mm

    // Acceleration control
    double max_acceleration = 1000.0;      // mm/s²
    double max_jerk = 10.0;                 // mm/s³
    double acceleration_factor = 1.0;       // AI-adjusted acceleration

    // Dynamic adjustment
    bool enable_real_time_adaptation = true;
    double adaptation_rate = 0.1;           // Learning rate for adaptation
    int adaptation_window = 10;             // Layers for adaptation
};

/**
 * @brief AI-optimized toolpath segment
 */
struct OptimizedToolpathSegment : public geometry::ToolpathSegment {
    // AI-added optimization data
    GeometricComplexity complexity;
    double original_speed;                  // Speed before AI optimization
    double ai_confidence;                   // AI confidence in optimization (0-1)
    double quality_score;                   // Predicted quality score (0-1)
    double time_saving;                     // Estimated time saving (seconds)

    // Optimization flags
    bool is_corner_optimized = false;
    bool is_acceleration_optimized = false;
    bool is_resonance_avoided = false;
    bool is_quality_enhanced = false;

    // Adaptive parameters
    double adaptive_acceleration;
    double adaptive_jerk;
    std::vector<double> ml_predictions;     // ML model predictions

    OptimizedToolpathSegment()
        : geometry::ToolpathSegment(), original_speed(0.0), ai_confidence(0.0),
          quality_score(0.0), time_saving(0.0), adaptive_acceleration(0.0),
          adaptive_jerk(0.0) {}
};

/**
 * @brief Toolpath optimization result
 */
struct OptimizationResult {
    bool success = false;
    std::vector<OptimizedToolpathSegment> optimized_segments;
    double total_time_saving = 0.0;           // seconds
    double quality_improvement = 0.0;        // percentage improvement
    double speed_increase = 0.0;              // percentage increase
    int optimization_decisions = 0;           // number of AI decisions

    // Performance metrics
    double optimization_time = 0.0;           // milliseconds
    size_t segments_analyzed = 0;
    size_t segments_optimized = 0;

    // ML model metrics
    double average_confidence = 0.0;
    double prediction_accuracy = 0.0;

    std::string error_message;
};

/**
 * @brief Real-time adaptation parameters
 */
struct RealTimeAdaptationParams {
    bool enable_live_monitoring = true;
    double quality_threshold = 0.8;            // Minimum acceptable quality
    double max_speed_adjustment = 0.2;        // Maximum speed adjustment per layer

    // Adaptation triggers
    bool enable_defect_detection = true;
    bool enable_thermal_adaptation = true;
    bool enable_vibration_compensation = true;

    // Learning parameters
    double learning_rate = 0.05;
    int history_window = 50;                   // Layers of history to consider
    bool enable_online_learning = true;
};

/**
 * @brief Machine Learning Model Interface
 */
class MLModel {
public:
    virtual ~MLModel() = default;

    virtual bool load_model(const std::string& model_path) = 0;
    virtual bool train(const std::vector<std::vector<double>>& features,
                      const std::vector<double>& targets) = 0;
    virtual std::vector<double> predict(const std::vector<double>& features) = 0;
    virtual double get_confidence() const = 0;
    virtual bool is_trained() const = 0;

    // Model metadata
    virtual std::string get_model_name() const = 0;
    virtual std::string get_model_version() const = 0;
    virtual size_t get_input_size() const = 0;
    virtual size_t get_output_size() const = 0;
};

/**
 * @brief AI Toolpath Optimizer - Main optimization engine
 */
class AIToolpathOptimizer {
public:
    /**
     * @brief Constructor
     * @param optimization_level Optimization level to apply
     */
    explicit AIToolpathOptimizer(OptimizationLevel level = OptimizationLevel::ADVANCED);

    /**
     * @brief Destructor
     */
    ~AIToolpathOptimizer();

    /**
     * @brief Initialize the AI optimizer
     * @param speed_params Speed optimization parameters
     * @param adaptation_params Real-time adaptation parameters
     * @return True if initialization successful
     */
    bool initialize(const SpeedOptimizationParams& speed_params = SpeedOptimizationParams(),
                   const RealTimeAdaptationParams& adaptation_params = RealTimeAdaptationParams());

    /**
     * @brief Optimize toolpaths with AI algorithms
     * @param segments Input toolpath segments
     * @param layer_info Layer information for context
     * @return Optimization result
     */
    OptimizationResult optimize_toolpaths(
        const std::vector<geometry::ToolpathSegment>& segments,
        const geometry::Layer& layer_info);

    /**
     * @brief Perform real-time adaptation based on print monitoring
     * @param current_quality Current print quality metrics
     * @param defect_info Detected defect information
     * @return Adaptation parameters for next layers
     */
    SpeedOptimizationParams adapt_in_real_time(
        double current_quality,
        const std::vector<std::string>& defect_info);

    /**
     * @brief Train ML models with historical data
     * @param training_data Historical print data
     * @return True if training successful
     */
    bool train_models(const std::vector<std::pair<std::vector<double>, double>>& training_data);

    /**
     * @brief Get optimization statistics
     * @return Optimization statistics
     */
    struct OptimizationStats {
        size_t total_segments_processed = 0;
        size_t total_segments_optimized = 0;
        double average_time_saving = 0.0;
        double average_quality_improvement = 0.0;
        double total_optimization_time = 0.0;
        std::chrono::system_clock::time_point last_optimization;

        // ML model performance
        double model_accuracy = 0.0;
        double model_confidence = 0.0;
        size_t predictions_made = 0;
    };

    OptimizationStats get_statistics() const;

    /**
     * @brief Set progress callback for long operations
     * @param callback Progress callback function
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Enable/disable specific optimization features
     * @param enable_corner_optimization Enable corner optimization
     * @param enable_acceleration_optimization Enable acceleration optimization
     * @param enable_resonance_avoidance Enable resonance avoidance
     * @param enable_quality_prediction Enable quality prediction
     */
    void configure_optimization_features(
        bool enable_corner_optimization = true,
        bool enable_acceleration_optimization = true,
        bool enable_resonance_avoidance = true,
        bool enable_quality_prediction = true);

    /**
     * @brief Export optimization data for analysis
     * @param filepath Output file path
     * @return True if export successful
     */
    bool export_optimization_data(const std::string& filepath) const;

    /**
     * @brief Import pre-trained models
     * @param model_directory Directory containing model files
     * @return True if import successful
     */
    bool import_models(const std::string& model_directory);

private:
    // Core optimization methods
    GeometricComplexity analyze_geometric_complexity(
        const geometry::ToolpathSegment& segment,
        const geometry::Layer& layer_context);

    double calculate_optimal_speed(
        const geometry::ToolpathSegment& segment,
        const GeometricComplexity& complexity);

    std::vector<double> extract_feature_vector(
        const geometry::ToolpathSegment& segment,
        const GeometricComplexity& complexity);

    // Optimization algorithms
    double optimize_corner_speed(
        const geometry::ToolpathSegment& segment,
        const GeometricComplexity& complexity);

    double optimize_acceleration_profile(
        const geometry::ToolpathSegment& segment,
        const GeometricComplexity& complexity);

    bool detect_resonance_risk(
        const geometry::ToolpathSegment& segment,
        const GeometricComplexity& complexity);

    double predict_quality_score(
        const geometry::ToolpathSegment& segment,
        const GeometricComplexity& complexity);

    // ML model management
    bool load_ml_models();
    bool initialize_quality_prediction_model();
    bool initialize_speed_optimization_model();
    bool initialize_defect_detection_model();

    // Real-time adaptation
    void update_adaptation_parameters(
        double current_quality,
        const std::vector<std::string>& defect_info);

    void calculate_adaptive_parameters(
        OptimizedToolpathSegment& segment);

    // Utility methods
    double calculate_curvature(const geometry::Point2D& p1,
                              const geometry::Point2D& p2,
                              const geometry::Point2D& p3);

    double calculate_corner_angle(const geometry::Point2D& p1,
                                 const geometry::Point2D& p2,
                                 const geometry::Point2D& p3);

    FeatureType classify_feature(const geometry::ToolpathSegment& segment);

    void update_progress(double progress);

    // Member variables
    OptimizationLevel optimization_level_;
    SpeedOptimizationParams speed_params_;
    RealTimeAdaptationParams adaptation_params_;

    // ML models
    std::unique_ptr<MLModel> quality_prediction_model_;
    std::unique_ptr<MLModel> speed_optimization_model_;
    std::unique_ptr<MLModel> defect_detection_model_;

    // Optimization features
    bool enable_corner_optimization_ = true;
    bool enable_acceleration_optimization_ = true;
    bool enable_resonance_avoidance_ = true;
    bool enable_quality_prediction_ = true;

    // Statistics and tracking
    OptimizationStats stats_;
    std::function<void(double)> progress_callback_;

    // Real-time adaptation state
    std::vector<double> quality_history_;
    std::vector<std::string> defect_history_;
    bool is_initialized_ = false;
};

/**
 * @brief Factory functions for creating optimized toolpaths
 */

/**
 * @brief Create AI-optimized toolpaths with default settings
 * @param segments Input toolpath segments
 * @param layer_info Layer information
 * @return Optimized toolpaths
 */
std::vector<OptimizedToolpathSegment> create_ai_optimized_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info);

/**
 * @brief Create quality-optimized toolpaths
 * @param segments Input toolpath segments
 * @param layer_info Layer information
 * @return Quality-optimized toolpaths
 */
std::vector<OptimizedToolpathSegment> create_quality_optimized_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info);

/**
 * @brief Create speed-optimized toolpaths
 * @param segments Input toolpath segments
 * @param layer_info Layer information
 * @return Speed-optimized toolpaths
 */
std::vector<OptimizedToolpathSegment> create_speed_optimized_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info);

/**
 * @brief Create expert-optimized toolpaths with maximum AI optimization
 * @param segments Input toolpath segments
 * @param layer_info Layer information
 * @return Expert-optimized toolpaths
 */
std::vector<OptimizedToolpathSegment> create_expert_optimized_toolpaths(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_info);

} // namespace ai
} // namespace turbo_snail