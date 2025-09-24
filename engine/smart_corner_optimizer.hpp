/**
 * @file smart_corner_optimizer.hpp
 * @brief Smart Corner Handling and Overextrusion Prevention System
 *
 * Advanced corner optimization algorithms including:
 * - Corner detection and classification
 * - Dynamic speed adjustment for corners
 * - Overextrusion prevention
 * - Corner quality enhancement
 * - Resonance and vibration damping
 */

#pragma once

#include <vector>
#include <memory>
#include <functional>
#include <cmath>

#include "ai_toolpath_optimizer.hpp"
#include "../core/geometry/geometry_types.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace ai {

/**
 * @brief Corner types for intelligent handling
 */
enum class CornerType {
    SHARP_CORNER,        // 90° or sharper corners
    GENTLE_CURVE,        // Smooth curves with large radius
    ACUTE_CORNER,        // Less than 90° corners
    OBTUSE_CORNER,       // Greater than 90° corners
    INTERNAL_CORNER,     // Inside corners
    EXTERNAL_CORNER,     // Outside corners
    COMPLEX_GEOMETRY,    // Complex multi-faceted corners
    UNKNOWN
};

/**
 * @brief Corner detection and analysis result
 */
struct CornerAnalysis {
    CornerType corner_type;
    double corner_angle;                    // Angle in degrees
    double curvature_radius;                // Effective radius of curvature
    double sharpness_score;                // 0-1, how sharp the corner is
    double complexity_score;               // 0-1, geometric complexity
    geometry::Point2D corner_position;     // Exact corner location
    geometry::Point2D entry_direction;      // Direction before corner
    geometry::Point2D exit_direction;      // Direction after corner

    // Optimization parameters
    double optimal_speed_factor;            // Speed multiplier for this corner
    double optimal_acceleration_factor;    // Acceleration multiplier
    double optimal_jerk_factor;            // Jerk multiplier
    double corner_smoothing_distance;      // Distance to apply smoothing

    // Quality predictions
    double overextrusion_risk;             // 0-1, risk of overextrusion
    double underextrusion_risk;            // 0-1, risk of underextrusion
    double vibration_risk;                 // 0-1, risk of vibration/resonance
    double quality_score;                  // 0-1, predicted corner quality

    bool needs_special_handling;           // Requires special optimization
    std::string handling_strategy;         // Strategy name for this corner
};

/**
 * @brief Corner optimization parameters
 */
struct CornerOptimizationParams {
    // Speed control
    double sharp_corner_speed_factor = 0.3;     // Speed reduction for sharp corners
    double gentle_curve_speed_factor = 0.8;     // Speed reduction for gentle curves
    double corner_angle_threshold = 45.0;       // Degrees, below this is sharp
    double max_corner_slowdown = 0.2;           // Maximum slowdown factor

    // Acceleration and jerk control
    double corner_acceleration_factor = 0.5;    // Acceleration reduction at corners
    double corner_jerk_factor = 0.3;            // Jerk reduction at corners
    double acceleration_smooth_distance = 2.0;   // mm for acceleration smoothing

    // Overextrusion prevention
    bool enable_overextrusion_prevention = true;
    double overextrusion_threshold = 0.8;       // Risk threshold for intervention
    double extrusion_adjustment_factor = 0.95;  // Extrusion multiplier for corners
    double pressure_advance_compensation = 1.1;  // Pressure advance factor

    // Corner smoothing and quality
    bool enable_corner_smoothing = true;
    double smoothing_distance_factor = 1.5;     // Multiplier for smoothing distance
    double minimum_smoothing_distance = 0.5;    // Minimum smoothing distance (mm)
    double maximum_smoothing_distance = 5.0;    // Maximum smoothing distance (mm)

    // Vibration and resonance control
    bool enable_vibration_damping = true;
    double resonance_frequency_threshold = 50.0; // Hz
    double damping_factor = 0.8;                 // Vibration damping factor
    bool enable_predictive_damping = true;

    // Advanced features
    bool enable_adaptive_learning = true;
    double learning_rate = 0.05;
    int history_window_size = 100;
    bool enable_quality_feedback = true;
};

/**
 * @brief Optimized corner segment with enhanced control
 */
struct OptimizedCornerSegment : public OptimizedToolpathSegment {
    CornerAnalysis corner_analysis;
    std::vector<geometry::Point2D> smoothed_path;   // Smoothed corner path
    std::vector<double> speed_profile;             // Speed along the path
    std::vector<double> acceleration_profile;      // Acceleration profile
    std::vector<double> extrusion_profile;          // Extrusion rate profile

    // Corner-specific optimization data
    double entry_speed;                            // Speed at corner entry
    double exit_speed;                             // Speed at corner exit
    double corner_radius;                           // Effective corner radius
    double smoothing_factor;                       // Applied smoothing factor

    // Flags
    bool is_smoothed = false;
    bool is_overextrusion_protected = false;
    bool is_vibration_damped = false;
    bool is_quality_enhanced = false;

    OptimizedCornerSegment() : OptimizedToolpathSegment(), entry_speed(0.0), exit_speed(0.0),
                              corner_radius(0.0), smoothing_factor(0.0) {}
};

/**
 * @brief Smart Corner Optimizer - Advanced corner handling system
 */
class SmartCornerOptimizer {
public:
    /**
     * @brief Constructor
     * @param optimization_params Corner optimization parameters
     */
    explicit SmartCornerOptimizer(const CornerOptimizationParams& optimization_params = CornerOptimizationParams());

    /**
     * @brief Destructor
     */
    ~SmartCornerOptimizer();

    /**
     * @brief Initialize the corner optimizer
     * @return True if initialization successful
     */
    bool initialize();

    /**
     * @brief Detect and analyze corners in toolpath segments
     * @param segments Input toolpath segments
     * @param layer_context Layer information for context
     * @return Vector of corner analyses
     */
    std::vector<CornerAnalysis> detect_and_analyze_corners(
        const std::vector<geometry::ToolpathSegment>& segments,
        const geometry::Layer& layer_context);

    /**
     * @brief Optimize corners in toolpath segments
     * @param segments Input toolpath segments
     * @param corner_analyses Corner analysis results
     * @return Optimized corner segments
     */
    std::vector<OptimizedCornerSegment> optimize_corners(
        const std::vector<geometry::ToolpathSegment>& segments,
        const std::vector<CornerAnalysis>& corner_analyses);

    /**
     * @brief Apply overextrusion prevention to corner segments
     * @param segments Toolpath segments with corners
     * @param corner_analyses Corner analysis results
     * @return Segments with overextrusion prevention applied
     */
    std::vector<OptimizedCornerSegment> apply_overextrusion_prevention(
        const std::vector<geometry::ToolpathSegment>& segments,
        const std::vector<CornerAnalysis>& corner_analyses);

    /**
     * @brief Generate smoothed corner paths
     * @param original_segment Original segment containing corner
     * @param corner_analysis Corner analysis data
     * @return Smoothed path points
     */
    std::vector<geometry::Point2D> generate_smoothed_corner_path(
        const geometry::ToolpathSegment& original_segment,
        const CornerAnalysis& corner_analysis);

    /**
     * @brief Calculate optimal corner speed profile
     * @param segment Segment containing corner
     * @param corner_analysis Corner analysis data
     * @return Speed profile along the segment
     */
    std::vector<double> calculate_corner_speed_profile(
        const geometry::ToolpathSegment& segment,
        const CornerAnalysis& corner_analysis);

    /**
     * @brief Apply vibration damping to corner segments
     * @param segments Segments to apply damping to
     * @return Damped segments
     */
    std::vector<OptimizedCornerSegment> apply_vibration_damping(
        const std::vector<OptimizedCornerSegment>& segments);

    /**
     * @brief Learn from corner quality feedback
     * @param corner_id Corner identifier
     * @param actual_quality Actual quality achieved (0-1)
     * @param defect_info Information about any defects
     */
    void learn_from_feedback(int corner_id, double actual_quality,
                            const std::vector<std::string>& defect_info);

    /**
     * @brief Get corner optimization statistics
     * @return Optimization statistics
     */
    struct CornerOptimizationStats {
        size_t total_corners_detected = 0;
        size_t corners_optimized = 0;
        size_t corners_smoothed = 0;
        size_t overextrusion_prevented = 0;
        double average_quality_improvement = 0.0;
        double average_speed_adjustment = 0.0;
        double total_time_saved = 0.0;
        std::chrono::system_clock::time_point last_optimization;

        // Learning statistics
        size_t feedback_iterations = 0;
        double average_learning_improvement = 0.0;
    };

    CornerOptimizationStats get_statistics() const;

    /**
     * @brief Set progress callback for long operations
     * @param callback Progress callback function
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Export corner analysis data for debugging
     * @param filepath Output file path
     * @return True if export successful
     */
    bool export_corner_analysis(const std::string& filepath) const;

private:
    // Corner detection algorithms
    CornerAnalysis analyze_corner_at_point(
        const geometry::Point2D& point,
        const std::vector<geometry::ToolpathSegment>& surrounding_segments);

    CornerType classify_corner_type(double angle, double curvature);
    double calculate_corner_angle(const geometry::Point2D& p1,
                                 const geometry::Point2D& p2,
                                 const geometry::Point2D& p3);
    double calculate_curvature_radius(const geometry::Point2D& p1,
                                     const geometry::Point2D& p2,
                                     const geometry::Point2D& p3);

    // Optimization algorithms
    double calculate_optimal_corner_speed(const CornerAnalysis& analysis);
    double calculate_optimal_acceleration(const CornerAnalysis& analysis);
    double calculate_overextrusion_risk(const CornerAnalysis& analysis);
    double calculate_vibration_risk(const CornerAnalysis& analysis);

    // Path smoothing algorithms
    std::vector<geometry::Point2D> apply_bezier_smoothing(
        const geometry::Point2D& start,
        const geometry::Point2D& corner,
        const geometry::Point2D& end,
        double smoothing_distance);

    std::vector<geometry::Point2D> apply_fillet_smoothing(
        const geometry::Point2D& start,
        const geometry::Point2D& corner,
        const geometry::Point2D& end,
        double fillet_radius);

    // Overextrusion prevention
    std::vector<double> calculate_extrusion_profile(
        const geometry::ToolpathSegment& segment,
        const CornerAnalysis& analysis);

    double calculate_pressure_advance_compensation(
        const CornerAnalysis& analysis,
        double base_extrusion_rate);

    // Vibration damping
    std::vector<double> calculate_damping_profile(
        const std::vector<geometry::Point2D>& path,
        const CornerAnalysis& analysis);

    double calculate_resonance_frequency(const CornerAnalysis& analysis);

    // Learning and adaptation
    void update_optimization_parameters(const CornerAnalysis& analysis,
                                       double actual_quality);
    void store_corner_learning_data(const CornerAnalysis& analysis,
                                   double predicted_quality,
                                   double actual_quality);

    // Utility methods
    std::vector<geometry::ToolpathSegment> find_segments_around_point(
        const geometry::Point2D& point,
        const std::vector<geometry::ToolpathSegment>& segments,
        double search_radius = 5.0);

    double calculate_path_length(const std::vector<geometry::Point2D>& path);
    std::vector<double> interpolate_speed_profile(const std::vector<geometry::Point2D>& path,
                                                  double start_speed,
                                                  double end_speed,
                                                  const CornerAnalysis& analysis);

    void update_progress(double progress);

    // Member variables
    CornerOptimizationParams params_;
    CornerOptimizationStats stats_;
    std::function<void(double)> progress_callback_;

    // Learning data storage
    struct LearningData {
        CornerAnalysis analysis;
        double predicted_quality;
        double actual_quality;
        std::vector<std::string> defects;
        std::chrono::system_clock::time_point timestamp;
    };

    std::vector<LearningData> learning_history_;
    bool is_initialized_ = false;
};

/**
 * @brief Factory functions for corner optimization
 */

/**
 * @brief Apply basic corner optimization to toolpath segments
 * @param segments Input segments
 * @param layer_context Layer information
 * @return Corner-optimized segments
 */
std::vector<OptimizedCornerSegment> apply_basic_corner_optimization(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_context);

/**
 * @brief Apply advanced corner optimization with overextrusion prevention
 * @param segments Input segments
 * @param layer_context Layer information
 * @return Advanced corner-optimized segments
 */
std::vector<OptimizedCornerSegment> apply_advanced_corner_optimization(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_context);

/**
 * @brief Apply ultimate corner optimization with all features
 * @param segments Input segments
 * @param layer_context Layer information
 * @return Ultimate corner-optimized segments
 */
std::vector<OptimizedCornerSegment> apply_ultimate_corner_optimization(
    const std::vector<geometry::ToolpathSegment>& segments,
    const geometry::Layer& layer_context);

} // namespace ai
} // namespace turbo_snail