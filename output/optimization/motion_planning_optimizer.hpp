/**
 * @file motion_planning_optimizer.hpp
 * @brief Advanced motion planning with jerk/acceleration control and pressure advance
 */

#pragma once

#include "industrial_gcode_optimizer.hpp"
#include <vector>
#include <algorithm>
#include <cmath>

namespace turbo_snail {
namespace optimization {

/**
 * @brief Advanced motion planning optimizer with industrial-grade algorithms
 */
class MotionPlanningOptimizer {
public:
    MotionPlanningOptimizer(const MotionControlParams& params);
    ~MotionPlanningOptimizer() = default;

    /**
     * @brief Optimize motion planning for G-code
     * @param gcode Input G-code
     * @return Optimized G-code
     */
    std::string optimize_motion(const std::string& gcode);

    /**
     * @brief Get optimization statistics
     */
    const OptimizationStats& get_stats() const { return stats_; }

private:
    MotionControlParams params_;
    OptimizationStats stats_;

    // Core motion optimization methods
    std::string optimize_jerk_control(const std::string& gcode);
    std::string optimize_acceleration_profile(const std::string& gcode);
    std::string optimize_corner_speeds(const std::string& gcode);
    std::string apply_pressure_advance(const std::string& gcode);
    std::string optimize_z_hops(const std::string& gcode);
    std::string apply_coasting_and_wiping(const std::string& gcode);
    std::string apply_linear_advance(const std::string& gcode);

    // Helper structures
    struct GCommand {
        std::string original;
        geometry::Point3D position;
        double feed_rate;
        double extrusion;
        bool is_g1;
        bool is_extruding;
        size_t line_number;

        GCommand() : feed_rate(0), extrusion(0), is_g1(false), is_extruding(false), line_number(0) {}
    };

    struct MotionProfile {
        double start_speed;
        double end_speed;
        double max_speed;
        double acceleration;
        double deceleration;
        double jerk;

        MotionProfile() : start_speed(0), end_speed(0), max_speed(0), acceleration(0), deceleration(0), jerk(0) {}
    };

    // Motion planning algorithms
    MotionProfile calculate_motion_profile(const GCommand& cmd, const GCommand& next_cmd);
    double calculate_jerk_limited_speed(double current_speed, double target_speed, double distance);
    std::vector<GCommand> optimize_command_sequence(const std::vector<GCommand>& commands);
    std::string generate_smoothed_gcode(const std::vector<GCommand>& commands);

    // Corner detection and optimization
    bool is_corner(const GCommand& prev, const GCommand& current, const GCommand& next, double& angle);
    double calculate_corner_speed(double base_speed, double angle);
    std::vector<GCommand> apply_corner_slowdown(const std::vector<GCommand>& commands);

    // Pressure advance calculations
    double calculate_pressure_advance_extrusion(double base_extrusion, double distance, double speed);
    std::vector<GCommand> apply_pressure_advance_to_commands(const std::vector<GCommand>& commands);

    // Z-hop optimization
    bool should_z_hop(const GCommand& travel, const std::vector<GCommand>& context);
    std::vector<GCommand> optimize_z_hops_for_commands(const std::vector<GCommand>& commands);

    // Coasting and wiping
    std::vector<GCommand> apply_coasting(const std::vector<GCommand>& commands);
    std::vector<GCommand> apply_wiping(const std::vector<GCommand>& commands);

    // Linear advance (Marlin-style)
    double calculate_linear_advance_factor(double distance, double speed);
    std::vector<GCommand> apply_linear_advance_to_commands(const std::vector<GCommand>& commands);

    // Utility methods
    std::vector<GCommand> parse_gcode_to_commands(const std::string& gcode);
    double calculate_distance(const geometry::Point3D& p1, const geometry::Point3D& p2);
    double calculate_vector_angle(const geometry::Point2D& v1, const geometry::Point2D& v2);
    double smooth_transition(double current, double target, double factor);
};

/**
 * @brief Advanced jerk controller for smooth motion
 */
class JerkController {
public:
    JerkController(const MotionControlParams& params);

    /**
     * @brief Calculate jerk-limited speed profile
     * @param current_speed Current speed
     * @param target_speed Target speed
     * @param distance Distance available for acceleration
     * @return Optimal speed profile
     */
    double calculate_optimal_speed(double current_speed, double target_speed, double distance);

    /**
     * @brief Calculate acceleration with jerk limitation
     * @param current_acceleration Current acceleration
     * @param target_acceleration Target acceleration
     * @param time_step Time step for integration
     * @return New acceleration value
     */
    double calculate_jerk_limited_acceleration(double current_acceleration,
                                              double target_acceleration,
                                              double time_step);

private:
    MotionControlParams params_;

    double calculate_jerk_distance(double v1, double v2, double jerk);
    double calculate_acceleration_distance(double v1, double v2, double acceleration);
};

/**
 * @brief Pressure advance compensator for extrusion control
 */
class PressureAdvanceCompensator {
public:
    PressureAdvanceCompensator(const MotionControlParams& params);

    /**
     * @brief Apply pressure advance compensation to extrusion
     * @param base_extrusion Base extrusion amount
     * @param distance Move distance
     * @param speed Move speed
     * @return Compensated extrusion amount
     */
    double apply_pressure_advance(double base_extrusion, double distance, double speed);

    /**
     * @brief Calculate pressure advance parameters
     * @param nozzle_diameter Nozzle diameter
     * @param filament_diameter Filament diameter
     * @return Pressure advance factor
     */
    double calculate_pressure_advance_factor(double nozzle_diameter, double filament_diameter);

private:
    MotionControlParams params_;
    double pressure_advance_factor_;
    double smooth_time_;
};

/**
 * @brief Corner optimizer for smooth transitions
 */
class CornerOptimizer {
public:
    CornerOptimizer(const MotionControlParams& params);

    /**
     * @brief Optimize corner speeds for smooth printing
     * @param commands G-code commands
     * @return Optimized commands
     */
    std::vector<GCommand> optimize_corners(const std::vector<GCommand>& commands);

private:
    MotionControlParams params_;

    struct Corner {
        size_t index;
        geometry::Point2D position;
        double angle;
        double optimal_speed;
        double slowdown_distance;
    };

    std::vector<Corner> detect_corners(const std::vector<GCommand>& commands);
    std::vector<GCommand> apply_corner_optimization(const std::vector<GCommand>& commands,
                                                   const std::vector<Corner>& corners);
    double calculate_corner_speed_reduction(double angle);
    double calculate_slowdown_distance(double speed_before, double speed_after, double deceleration);
};

/**
 * @brief Z-hop optimizer for travel moves
 */
class ZHopOptimizer {
public:
    ZHopOptimizer(const MotionControlParams& params);

    /**
     * @brief Optimize Z-hop movements for efficient travel
     * @param commands G-code commands
     * @return Optimized commands
     */
    std::vector<GCommand> optimize_z_hops(const std::vector<GCommand>& commands);

private:
    MotionControlParams params_;

    struct TravelSegment {
        size_t start_index;
        size_t end_index;
        geometry::Point3D start_pos;
        geometry::Point3D end_pos;
        double distance;
        bool should_hop;
    };

    std::vector<TravelSegment> analyze_travel_segments(const std::vector<GCommand>& commands);
    bool should_z_hop_for_segment(const TravelSegment& segment, const std::vector<GCommand>& context);
    std::vector<GCommand> apply_z_hops(const std::vector<GCommand>& commands,
                                       const std::vector<TravelSegment>& segments);
};

/**
 * @brief Coasting and wiping optimizer for clean seams
 */
class CoastingWipingOptimizer {
public:
    CoastingWipingOptimizer(const MotionControlParams& params);

    /**
     * @brief Apply coasting and wiping for clean print finishes
     * @param commands G-code commands
     * @return Optimized commands
     */
    std::vector<GCommand> apply_coasting_wiping(const std::vector<GCommand>& commands);

private:
    MotionControlParams params_;

    struct ExtrusionEnd {
        size_t command_index;
        geometry::Point3D position;
        double coast_distance;
        double wipe_distance;
        double wipe_angle;
    };

    std::vector<ExtrusionEnd> detect_extrusion_ends(const std::vector<GCommand>& commands);
    std::vector<GCommand> apply_coasting(const std::vector<GCommand>& commands,
                                       const std::vector<ExtrusionEnd>& ends);
    std::vector<GCommand> apply_wiping(const std::vector<GCommand>& commands,
                                       const std::vector<ExtrusionEnd>& ends);
    double calculate_coast_distance(double speed, double extrusion_rate);
    geometry::Point2D calculate_wipe_direction(const geometry::Point3D& position,
                                             const std::vector<GCommand>& context);
};

/**
 * @brief Linear advance optimizer (Marlin-style)
 */
class LinearAdvanceOptimizer {
public:
    LinearAdvanceOptimizer(const MotionControlParams& params);

    /**
     * @brief Apply linear advance compensation
     * @param commands G-code commands
     * @return Optimized commands
     */
    std::vector<GCommand> apply_linear_advance(const std::vector<GCommand>& commands);

private:
    MotionControlParams params_;
    double linear_advance_factor_;

    double calculate_linear_advance_extrusion(double base_extrusion,
                                            double distance,
                                            double speed,
                                            double acceleration);
    double calculate_pressure_velocity(double speed, double acceleration);
};

} // namespace optimization
} // namespace turbo_snail