/**
 * @file speed_optimizer.hpp
 * @brief Advanced print speed optimization for industrial-quality G-code
 */

#pragma once

#include "industrial_gcode_optimizer.hpp"
#include <vector>
#include <algorithm>
#include <cmath>

namespace turbo_snail {
namespace optimization {

/**
 * @brief Advanced speed optimization system for industrial-quality printing
 */
class SpeedOptimizer {
public:
    SpeedOptimizer(const SpeedOptimizationParams& params);
    ~SpeedOptimizer() = default;

    /**
     * @brief Optimize print speeds for quality and efficiency
     * @param gcode Input G-code
     * @return Speed-optimized G-code
     */
    std::string optimize_speeds(const std::string& gcode);

    /**
     * @brief Get optimization statistics
     */
    const OptimizationStats& get_stats() const { return stats_; }

    /**
     * @brief Set speed optimization parameters
     */
    void set_parameters(const SpeedOptimizationParams& params) { params_ = params; }

private:
    SpeedOptimizationParams params_;
    OptimizationStats stats_;

    // Core speed optimization methods
    std::string optimize_adaptive_speeds(const std::string& gcode);
    std::string optimize_layer_times(const std::string& gcode);
    std::string optimize_bridge_speeds(const std::string& gcode);
    std::string optimize_overhang_speeds(const std::string& gcode);
    std::string optimize_infill_speeds(const std::string& gcode);
    std::string optimize_travel_speeds(const std::string& gcode);

    // Helper structures
    struct SpeedCommand {
        std::string original;
        geometry::Point3D position;
        double feed_rate;
        double extrusion;
        size_t line_number;
        size_t layer_index;
        bool is_extruding;
        bool is_travel;
        bool is_perimeter;
        bool is_infill;
        bool is_bridge;
        bool is_overhang;
        bool is_solid_infill;
        bool is_top_solid;

        SpeedCommand() : feed_rate(0), extrusion(0), line_number(0), layer_index(0),
                       is_extruding(false), is_travel(false), is_perimeter(false),
                       is_infill(false), is_bridge(false), is_overhang(false),
                       is_solid_infill(false), is_top_solid(false) {}
    };

    struct LayerInfo {
        size_t index;
        double z_height;
        double estimated_time;
        std::vector<SpeedCommand> commands;
        std::vector<geometry::Polygon> obstacles;

        LayerInfo() : index(0), z_height(0), estimated_time(0) {}
    };

    // Speed optimization algorithms
    std::vector<LayerInfo> analyze_layers(const std::string& gcode);
    std::vector<SpeedCommand> optimize_adaptive_layer_speeds(const LayerInfo& layer);
    std::vector<SpeedCommand> optimize_layer_time_consistency(const LayerInfo& layer);
    std::vector<SpeedCommand> optimize_bridge_detection(const LayerInfo& layer);
    std::vector<SpeedCommand> optimize_overhang_detection(const LayerInfo& layer);
    std::vector<SpeedCommand> optimize_infill_categorization(const LayerInfo& layer);
    std::vector<SpeedCommand> optimize_travel_efficiency(const LayerInfo& layer);

    // Feature detection algorithms
    bool is_small_feature(const geometry::Polygon& polygon, double threshold);
    bool is_bridge_segment(const geometry::Point3D& start, const geometry::Point3D& end,
                           const LayerInfo& current_layer, const LayerInfo& next_layer);
    bool is_overhang_segment(const geometry::Point3D& start, const geometry::Point3D& end,
                            const LayerInfo& current_layer, const LayerInfo& next_layer);
    double calculate_overhang_angle(const geometry::Point3D& current,
                                   const geometry::Point3D& next,
                                   const LayerInfo& next_layer);

    // Speed calculation utilities
    double calculate_optimal_speed(double base_speed, const SpeedCommand& cmd);
    double calculate_adaptive_speed(const geometry::Polygon& feature, double base_speed);
    double calculate_bridge_speed(double base_speed, double span_distance);
    double calculate_overhang_speed(double base_speed, double overhang_angle);
    double calculate_infill_speed(double base_speed, double density);
    double calculate_travel_speed(double distance);

    // G-code generation
    std::string generate_optimized_gcode(const std::vector<LayerInfo>& layers);
    std::string format_speed_command(const SpeedCommand& cmd, const SpeedCommand* prev);

    // Utility methods
    double calculate_distance(const geometry::Point3D& p1, const geometry::Point3D& p2);
    std::vector<std::string> split_lines(const std::string& text);
};

/**
 * @brief Adaptive speed optimizer for geometry-based speed control
 */
class AdaptiveSpeedOptimizer {
public:
    AdaptiveSpeedOptimizer(const SpeedOptimizationParams& params);

    /**
     * @brief Apply adaptive speed optimization based on geometry complexity
     * @param commands Layer commands
     * @return Optimized commands
     */
    std::vector<SpeedCommand> optimize_adaptive_speeds(const std::vector<SpeedCommand>& commands);

private:
    SpeedOptimizationParams params_;

    struct GeometryFeature {
        geometry::Polygon polygon;
        double area;
        double perimeter;
        double complexity_score;
        double optimal_speed_factor;
        std::vector<SpeedCommand> associated_commands;
    };

    std::vector<GeometryFeature> detect_geometry_features(const std::vector<SpeedCommand>& commands);
    double calculate_geometry_complexity(const geometry::Polygon& polygon);
    double calculate_speed_factor_for_complexity(double complexity_score);
};

/**
 * @brief Layer time consistency optimizer
 */
class LayerTimeOptimizer {
public:
    LayerTimeOptimizer(const SpeedOptimizationParams& params);

    /**
     * @brief Optimize speeds to maintain consistent layer times
     * @param layers All layers information
     * @return Optimized layers
     */
    std::vector<LayerInfo> optimize_layer_times(const std::vector<LayerInfo>& layers);

private:
    SpeedOptimizationParams params_;

    double calculate_target_layer_time(const std::vector<LayerInfo>& layers);
    std::vector<SpeedCommand> adjust_layer_speed(const LayerInfo& layer, double target_time);
    double calculate_speed_factor_for_time(double current_time, double target_time);
};

/**
 * @brief Bridge speed optimization system
 */
class BridgeSpeedOptimizer {
public:
    BridgeSpeedOptimizer(const SpeedOptimizationParams& params);

    /**
     * @brief Optimize speeds for bridge segments
     * @param commands Layer commands
     * @return Optimized commands
     */
    std::vector<SpeedCommand> optimize_bridge_speeds(const std::vector<SpeedCommand>& commands,
                                                     const LayerInfo& layer);

private:
    SpeedOptimizationParams params_;

    struct BridgeSegment {
        size_t start_command;
        size_t end_command;
        geometry::Point3D start_pos;
        geometry::Point3D end_pos;
        double span_distance;
        double optimal_speed;
        double required_speed;
    };

    std::vector<BridgeSegment> detect_bridge_segments(const std::vector<SpeedCommand>& commands,
                                                     const LayerInfo& layer);
    double calculate_bridge_speed(double span_distance, double material_factor);
    double calculate_material_factor();
};

/**
 * @brief Overhang speed optimization system
 */
class OverhangSpeedOptimizer {
public:
    OverhangSpeedOptimizer(const SpeedOptimizationParams& params);

    /**
     * @brief Optimize speeds for overhang segments
     * @param commands Layer commands
     * @return Optimized commands
     */
    std::vector<SpeedCommand> optimize_overhang_speeds(const std::vector<SpeedCommand>& commands,
                                                        const LayerInfo& layer);

private:
    SpeedOptimizationParams params_;

    struct OverhangSegment {
        size_t command_index;
        geometry::Point3D position;
        double overhang_angle;
        double optimal_speed;
        double confidence_score;
    };

    std::vector<OverhangSegment> detect_overhang_segments(const std::vector<SpeedCommand>& commands,
                                                         const LayerInfo& layer);
    double calculate_overhang_speed(double angle, double speed_factor);
    double detect_overhang_from_lower_layers(const geometry::Point3D& point,
                                            const std::vector<LayerInfo>& lower_layers);
};

/**
 * @brief Infill speed optimization system
 */
class InfillSpeedOptimizer {
public:
    InfillSpeedOptimizer(const SpeedOptimizationParams& params);

    /**
     * @brief Optimize speeds for different infill types
     * @param commands Layer commands
     * @return Optimized commands
     */
    std::vector<SpeedCommand> optimize_infill_speeds(const std::vector<SpeedCommand>& commands);

private:
    SpeedOptimizationParams params_;

    enum class InfillType {
        NORMAL_INFILL,
        SOLID_INFILL,
        TOP_SOLID_INFILL,
        VOID_INFILL,
        SUPPORT_INFILL
    };

    struct InfillRegion {
        InfillType type;
        double density;
        double area;
        std::vector<SpeedCommand> commands;
        double optimal_speed;
    };

    std::vector<InfillRegion> categorize_infill_regions(const std::vector<SpeedCommand>& commands);
    double calculate_infill_speed(InfillType type, double density, double base_speed);
};

/**
 * @brief Travel speed optimization system
 */
class TravelSpeedOptimizer {
public:
    TravelSpeedOptimizer(const SpeedOptimizationParams& params);

    /**
     * @brief Optimize travel speeds for efficiency
     * @param commands Layer commands
     * @return Optimized commands
     */
    std::vector<SpeedCommand> optimize_travel_speeds(const std::vector<SpeedCommand>& commands);

private:
    SpeedOptimizationParams params_;

    struct TravelSegment {
        size_t start_command;
        size_t end_command;
        geometry::Point3D start_pos;
        geometry::Point3D end_pos;
        double distance;
        double optimal_speed;
        bool is_long_distance;
        bool requires_collision_avoidance;
    };

    std::vector<TravelSegment> analyze_travel_segments(const std::vector<SpeedCommand>& commands);
    double calculate_travel_speed(double distance);
    bool is_long_distance_travel(double distance);
    bool requires_collision_avoidance(const geometry::Point3D& start,
                                    const geometry::Point3D& end,
                                    const std::vector<geometry::Polygon>& obstacles);
};

} // namespace optimization
} // namespace turbo_snail