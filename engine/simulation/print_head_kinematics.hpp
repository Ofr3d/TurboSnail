/**
 * @file print_head_kinematics.hpp
 * @brief Advanced print head kinematics and movement simulation
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <chrono>
#include <functional>
#include <queue>

#include "../engine/geometry/geometry_types.hpp"
#include "../engine/config/printer_profile.hpp"
#include "../engine/config/print_config.hpp"
#include "print_simulation_core.hpp"

namespace turbo_snail {
namespace simulation {

/**
 * @brief Kinematics types for different printer architectures
 */
enum class KinematicsType {
    CARTESIAN,      // Standard Cartesian (X, Y, Z)
    COREXY,         // CoreXY kinematics
    DELTA,          // Delta printer kinematics
    SCARA,          // SCARA robot arm
    POLAR,          // Polar coordinates
    CUSTOM          // Custom kinematics
};

/**
 * @brief Motion planning algorithms
 */
enum class MotionPlanning {
    TRAPEZOIDAL,    // Trapezoidal velocity profile
    S_CURVE,        // S-curve acceleration/deceleration
    JERK_LIMITED,   // Jerk-limited motion
    MINIMUM_JERK,   // Minimum jerk trajectory
    MINIMUM_TIME,   // Time-optimal trajectory
    ENERGY_OPTIMAL  // Energy-optimal trajectory
};

/**
 * @brief Print head configuration
 */
struct PrintHeadConfig {
    // Physical properties
    double mass = 0.5;                    // kg
    double nozzle_diameter = 0.4;          // mm
    double nozzle_length = 5.0;            // mm
    double heater_block_mass = 0.02;       // kg

    // Motor specifications
    double max_velocity_x = 200.0;         // mm/s
    double max_velocity_y = 200.0;         // mm/s
    double max_velocity_z = 50.0;           // mm/s
    double max_velocity_e = 50.0;          // mm/s

    // Acceleration limits
    double max_acceleration_x = 3000.0;    // mm/s²
    double max_acceleration_y = 3000.0;    // mm/s²
    double max_acceleration_z = 1000.0;    // mm/s²
    double max_acceleration_e = 1500.0;    // mm/s²

    // Jerk limits (for printers with jerk control)
    double max_jerk_x = 20.0;              // mm/s³
    double max_jerk_y = 20.0;              // mm/s³
    double max_jerk_z = 10.0;              // mm/s³
    double max_jerk_e = 15.0;              // mm/s³

    // Pressure advance (for direct drive extruders)
    bool pressure_advance_enabled = false;
    double pressure_advance_factor = 0.04; // mm/s per mm/s
    double pressure_advance_smooth_time = 0.04; // s

    // Vibration damping
    double damping_factor_x = 0.1;
    double damping_factor_y = 0.1;
    double damping_factor_z = 0.2;

    // Thermal properties
    double thermal_mass = 0.05;            // J/K
    double heat_capacity = 500.0;          // J/(kg·K)
    double thermal_conductivity = 200.0;  // W/(m·K)

    // Kinematics type
    KinematicsType kinematics_type = KinematicsType::CARTESIAN;
    MotionPlanning motion_planning = MotionPlanning::S_CURVE;
};

/**
 * @brief Waypoint for motion planning
 */
struct Waypoint {
    geometry::Point3D position;
    geometry::Point3D velocity{0.0, 0.0, 0.0};
    geometry::Point3D acceleration{0.0, 0.0, 0.0};
    double time = 0.0;
    double extrusion_amount = 0.0;
    double feed_rate = 0.0;
    bool is_extruding = false;
    bool is_travel_move = false;
    size_t gcode_line_index = 0;

    // Quality metrics
    double predicted_accuracy = 1.0;
    double vibration_level = 0.0;
    double cornering_error = 0.0;
};

/**
 * @brief Motion segment between waypoints
 */
struct MotionSegment {
    Waypoint start;
    Waypoint end;
    double duration = 0.0;
    double distance = 0.0;
    double max_velocity = 0.0;
    double max_acceleration = 0.0;
    double max_jerk = 0.0;

    // Motion profile coefficients
    std::vector<double> coefficients;  // Polynomial coefficients for S-curve

    // Physics simulation data
    std::vector<geometry::Point3D> simulated_positions;
    std::vector<double> simulated_velocities;
    std::vector<double> simulated_accelerations;
    std::vector<double> simulated_jerks;
};

/**
 * @brief Advanced print head kinematics simulator
 *
 * This class provides sophisticated print head movement simulation including:
 * - Advanced motion planning with various algorithms
 * - Vibration analysis and compensation
 * - Thermal dynamics modeling
 * - Pressure advance simulation
 * - Real-time kinematics calculations
 * - Quality prediction based on motion dynamics
 */
class PrintHeadKinematics {
public:
    PrintHeadKinematics();
    ~PrintHeadKinematics();

    // Initialization
    bool Initialize(const PrintHeadConfig& config,
                    const config::PrinterProfile& printer_profile,
                    const config::PrintConfig& print_config);

    // Motion planning
    bool PlanMotion(const std::vector<geometry::Point3D>& path_points,
                   const std::vector<double>& feed_rates,
                   const std::vector<bool>& extrusion_flags);

    bool PlanOptimalMotion(const std::vector<geometry::Point3D>& path_points,
                          const std::vector<double>& feed_rates,
                          const std::vector<bool>& extrusion_flags,
                          MotionPlanning algorithm = MotionPlanning::S_CURVE);

    // Simulation interface
    void StartSimulation();
    void StopSimulation();
    void ResetSimulation();
    void SetSimulationTime(double time);

    // Real-time state queries
    geometry::Point3D GetPosition(double time) const;
    geometry::Point3D GetVelocity(double time) const;
    geometry::Point3D GetAcceleration(double time) const;
    geometry::Point3D GetJerk(double time) const;

    double GetExtrusionAmount(double time) const;
    double GetFeedRate(double time) const;
    bool IsExtruding(double time) const;

    // Motion quality analysis
    struct MotionQualityMetrics {
        double total_time = 0.0;
        double max_velocity = 0.0;
        double max_acceleration = 0.0;
        double max_jerk = 0.0;
        double total_distance = 0.0;
        double average_velocity = 0.0;
        double vibration_rms = 0.0;
        double cornering_error = 0.0;
        double accuracy_score = 1.0;
        double quality_score = 1.0;
        std::vector<double> velocity_profile;
        std::vector<double> acceleration_profile;
        std::vector<double> jerk_profile;
    };

    MotionQualityMetrics AnalyzeMotionQuality() const;
    MotionQualityMetrics AnalyzeSegmentQuality(size_t segment_index) const;

    // Vibration analysis
    struct VibrationAnalysis {
        double resonance_frequency = 0.0;      // Hz
        double damping_ratio = 0.0;
        double max_amplitude = 0.0;             // mm
        double rms_vibration = 0.0;            // mm
        double peak_velocity = 0.0;             // mm/s
        std::vector<double> frequency_spectrum;
        std::vector<double> time_domain_signal;
        std::vector<double> vibration_modes;
    };

    VibrationAnalysis AnalyzeVibrations() const;
    VibrationAnalysis AnalyzeSegmentVibrations(size_t segment_index) const;

    // Thermal simulation
    struct ThermalState {
        double nozzle_temperature = 0.0;       // °C
        double heater_block_temperature = 0.0;  // °C
        double ambient_temperature = 25.0;      // °C
        double heat_loss_rate = 0.0;            // W
        double power_input = 0.0;                // W
        double thermal_time_constant = 0.0;      // s
        std::vector<double> temperature_history;
    };

    void SimulateThermalDynamics(double time_step);
    ThermalState GetThermalState() const;

    // Pressure advance simulation
    struct PressureAdvanceState {
        double current_pressure = 0.0;         // Pa
        double target_pressure = 0.0;           // Pa
        double pressure_error = 0.0;            // Pa
        double filament_position = 0.0;         // mm
        double filament_velocity = 0.0;          // mm/s
        double compensated_extrusion = 0.0;     // mm
        std::vector<double> pressure_history;
    };

    void SimulatePressureAdvance(double target_velocity, double time_step);
    PressureAdvanceState GetPressureAdvanceState() const;

    // Corner handling
    struct CornerProfile {
        geometry::Point3D entry_position;
        geometry::Point3D exit_position;
        geometry::Point3D corner_position;
        double entry_velocity = 0.0;
        double exit_velocity = 0.0;
        double corner_angle = 0.0;
        double corner_radius = 0.0;
        double cornering_velocity = 0.0;
        double cornering_time = 0.0;
        double cornering_error = 0.0;
    };

    CornerProfile AnalyzeCorner(size_t waypoint_index) const;
    std::vector<CornerProfile> AnalyzeAllCorners() const;

    // Path optimization
    bool OptimizePathForSpeed();
    bool OptimizePathForAccuracy();
    bool OptimizePathForSmoothness();
    bool OptimizePathForEnergy();

    // Configuration
    void SetPrintHeadConfig(const PrintHeadConfig& config);
    void SetKinematicsType(KinematicsType type);
    void SetMotionPlanning(MotionPlanning algorithm);
    void EnablePressureAdvance(bool enable);

    // Kinematics calculations
    geometry::Point3D InverseKinematics(const geometry::Point3D& cartesian_position) const;
    geometry::Point3D ForwardKinematics(const geometry::Point3D& motor_positions) const;
    std::vector<double> CalculateMotorPositions(const geometry::Point3D& cartesian_position) const;

    // Collision avoidance
    struct CollisionAvoidanceResult {
        bool collision_detected = false;
        geometry::Point3D collision_point;
        geometry::Point3D avoidance_position;
        double avoidance_time = 0.0;
        std::string avoidance_strategy;
    };

    CollisionAvoidanceResult CheckCollisions(const geometry::Point3D& position) const;
    CollisionAvoidanceResult PlanCollisionAvoidance(const geometry::Point3D& target, const geometry::Point3D& obstacle);

    // Calibration and compensation
    bool CalibrateMotionParameters();
    bool CompensateForBacklash();
    bool CompensateForThermalExpansion();
    bool CompensateForElasticDeformation();

    // Performance monitoring
    struct PerformanceMetrics {
        double motion_planning_time = 0.0;     // ms
        double simulation_time = 0.0;          // ms
        double max_lookahead_time = 0.0;       // ms
        size_t segments_processed = 0;
        size_t lookahead_segments = 0;
        double memory_usage = 0.0;             // MB
        double cpu_usage = 0.0;                // %
    };

    PerformanceMetrics GetPerformanceMetrics() const;

    // Debug and visualization
    std::vector<geometry::Point3D> GetSimulatedPath() const;
    std::vector<geometry::Point3D> GetVelocityVectorField() const;
    std::vector<geometry::Point3D> GetAccelerationVectorField() const;
    std::vector<geometry::Point3D> GetVibrationDisplacement() const;

    void EnableDebugMode(bool enable);
    void SetDebugOutputCallback(std::function<void(const std::string&)> callback);

    // Callbacks
    void SetMotionCompleteCallback(std::function<void()> callback);
    void SetWaypointReachedCallback(std::function<void(const Waypoint&)> callback);
    void SetQualityAlertCallback(std::function<void(const std::string&, double)> callback);

private:
    // Configuration
    PrintHeadConfig config_;
    config::PrinterProfile printer_profile_;
    config::PrintConfig print_config_;

    // Motion planning data
    std::vector<Waypoint> waypoints_;
    std::vector<MotionSegment> segments_;
    KinematicsType kinematics_type_;
    MotionPlanning motion_planning_;

    // Current state
    double current_time_ = 0.0;
    size_t current_segment_ = 0;
    geometry::Point3D current_position_;
    geometry::Point3D current_velocity_;
    geometry::Point3D current_acceleration_;
    geometry::Point3D current_jerk_;
    double current_extrusion_ = 0.0;

    // Simulation state
    bool simulation_running_ = false;
    bool simulation_paused_ = false;
    std::chrono::steady_clock::time_point simulation_start_time_;

    // Thermal state
    ThermalState thermal_state_;

    // Pressure advance state
    PressureAdvanceState pressure_advance_state_;

    // Quality metrics
    MotionQualityMetrics quality_metrics_;
    VibrationAnalysis vibration_analysis_;

    // Performance tracking
    PerformanceMetrics performance_metrics_;
    std::chrono::steady_clock::time_point last_performance_update_;

    // Debug state
    bool debug_mode_ = false;
    std::function<void(const std::string&)> debug_callback_;

    // Callbacks
    std::function<void()> motion_complete_callback_;
    std::function<void(const Waypoint&)> waypoint_reached_callback_;
    std::function<void(const std::string&, double)> quality_alert_callback_;

    // Motion planning methods
    bool PlanTrapezoidalMotion(const std::vector<geometry::Point3D>& path_points,
                              const std::vector<double>& feed_rates,
                              const std::vector<bool>& extrusion_flags);

    bool PlanSCurveMotion(const std::vector<geometry::Point3D>& path_points,
                         const std::vector<double>& feed_rates,
                         const std::vector<bool>& extrusion_flags);

    bool PlanJerkLimitedMotion(const std::vector<geometry::Point3D>& path_points,
                              const std::vector<double>& feed_rates,
                              const std::vector<bool>& extrusion_flags);

    bool PlanMinimumJerkMotion(const std::vector<geometry::Point3D>& path_points,
                               const std::vector<double>& feed_rates,
                               const std::vector<bool>& extrusion_flags);

    // Trajectory calculation
    std::vector<double> CalculateSCurveCoefficients(double distance, double start_vel, double end_vel,
                                                   double max_vel, double max_acc, double max_jerk);

    std::vector<double> CalculateMinimumJerkCoefficients(double distance, double duration,
                                                       const geometry::Point3D& start_pos,
                                                       const geometry::Point3D& end_pos);

    // Motion simulation
    void SimulateMotionSegment(const MotionSegment& segment, double time);
    void UpdateCurrentState(double time);
    void SimulateVibrations(double time_step);
    void SimulateThermalEffects(double time_step);

    // Kinematics calculations
    geometry::Point3D CalculateCartesianKinematics(const geometry::Point3D& motor_positions) const;
    geometry::Point3D CalculateCoreXYKinematics(const geometry::Point3D& motor_positions) const;
    geometry::Point3D CalculateDeltaKinematics(const geometry::Point3D& motor_positions) const;

    // Quality assessment
    void AssessMotionQuality();
    void DetectQualityIssues();
    void CalculateAccuracyMetrics();
    void CalculateVibrationMetrics();

    // Collision detection
    bool CheckSelfCollision(const geometry::Point3D& position) const;
    bool CheckBuildVolumeCollision(const geometry::Point3D& position) const;
    bool CheckPrintCollision(const geometry::Point3D& position) const;

    // Optimization algorithms
    bool OptimizeVelocityProfile();
    bool OptimizeAccelerationProfile();
    bool OptimizeCornerHandling();
    bool OptimizeForVibration();

    // Calibration methods
    bool CalibrateAcceleration();
    bool CalibrateJerkLimits();
    bool CalibratePressureAdvance();
    bool CalibrateThermalParameters();

    // Utility methods
    double CalculateDistance(const geometry::Point3D& p1, const geometry::Point3D& p2) const;
    double CalculateAngle(const geometry::Point3D& v1, const geometry::Point3D& v2) const;
    double CalculateCurvature(const geometry::Point3D& p1, const geometry::Point3D& p2, const geometry::Point3D& p3) const;
    double CalculateTimeForSCurve(const std::vector<double>& coefficients, double position) const;

    geometry::Point3D InterpolatePosition(const Waypoint& start, const Waypoint& end, double t) const;
    geometry::Point3D InterpolateVelocity(const Waypoint& start, const Waypoint& end, double t) const;
    geometry::Point3D InterpolateAcceleration(const Waypoint& start, const Waypoint& end, double t) const;

    void UpdatePerformanceMetrics();
    void LogDebugMessage(const std::string& message) const;
    void TriggerQualityAlert(const std::string& alert, double severity);

    // Validation
    bool ValidateMotionPlan() const;
    bool ValidateKinematicsConfig() const;
    bool ValidatePathPoints(const std::vector<geometry::Point3D>& points) const;
};

} // namespace simulation
} // namespace turbo_snail