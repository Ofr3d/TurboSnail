/**
 * @file advanced_features.hpp
 * @brief Advanced G-code Features for TurboSnail
 *
 * Implements advanced G-code features including arc welding (G2/G3),
 * pressure advance, linear advance, variable extrusion, and custom macros.
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <unordered_map>
#include <cmath>
#include <chrono>

namespace turbo_snail {
namespace output {

/**
 * @brief Advanced feature types
 */
enum class AdvancedFeatureType {
    ARC_WELDING,          // G2/G3 arc commands
    PRESSURE_ADVANCE,     // Pressure advance compensation
    LINEAR_ADVANCE,       // Linear advance compensation
    VARIABLE_EXTRUSION,   // Variable extrusion rates
    CUSTOM_MACROS,        // Custom G-code macros
    SURFACE_FINISHING,    // Surface finishing operations
    VIBRATION_COMPENSATION, // Vibration compensation
    COASTING,            // Coasting at layer ends
    WIPE,                // Nozzle wiping
    RETRACTION_OPTIMIZATION, // Optimized retraction
    Z_HOP               // Z-hop during travel moves
};

/**
 * @brief Arc welding parameters
 */
struct ArcWeldingParams {
    bool enabled = true;
    double min_arc_radius = 0.1;        // Minimum radius for arc fitting
    double max_arc_radius = 1000.0;     // Maximum radius for arc fitting
    double arc_tolerance = 0.01;         // Tolerance for arc fitting
    bool prefer_clockwise = false;      // Prefer clockwise arcs
    bool merge_small_arcs = true;       // Merge very small arcs into lines
    double max_segment_angle = M_PI / 6; // Maximum angle per arc segment (30 degrees)

    ArcWeldingParams() = default;
};

/**
 * @brief Pressure advance parameters
 */
struct PressureAdvanceParams {
    bool enabled = true;
    double pressure_advance_factor = 0.05;    // Pressure advance factor
    double max_pressure_advance = 0.2;         // Maximum pressure advance
    double smoothing_time = 0.1;                // Smoothing time in seconds
    bool adaptive_advance = true;               // Adaptive pressure advance
    double minimum_advance_speed = 5.0;         // Minimum speed for advance
    double advance_acceleration_limit = 1000.0; // Acceleration limit

    PressureAdvanceParams() = default;
};

/**
 * @brief Linear advance parameters
 */
struct LinearAdvanceParams {
    bool enabled = true;
    double linear_advance_factor = 0.04;       // Linear advance factor (K factor)
    double max_linear_advance = 0.2;          // Maximum linear advance
    bool enable_crossing_compensation = true;  // Crossing compensation
    double crossing_compensation_factor = 0.8; // Crossing compensation factor
    double jerk_limit = 10.0;                  // Jerk limit for acceleration

    LinearAdvanceParams() = default;
};

/**
 * @brief Variable extrusion parameters
 */
struct VariableExtrusionParams {
    bool enabled = true;
    double min_extrusion_multiplier = 0.8;     // Minimum extrusion multiplier
    double max_extrusion_multiplier = 1.2;     // Maximum extrusion multiplier
    bool adaptive_flow = true;                 // Adaptive flow control
    double flow_smoothing_factor = 0.5;         // Flow smoothing factor
    bool corner_compensation = true;           // Corner compensation
    double corner_compensation_distance = 2.0;  // Corner compensation distance
    double thin_wall_compensation = 1.2;        // Thin wall compensation factor

    VariableExtrusionParams() = default;
};

/**
 * @brief Custom macro parameters
 */
struct CustomMacroParams {
    bool enabled = true;
    std::unordered_map<std::string, std::string> custom_macros;
    bool enable_conditional_macros = true;      // Enable conditional macros
    std::string macro_language = "gcode";       // Macro language (gcode, lua, python)
    bool enable_parameter_substitution = true;  // Enable parameter substitution

    CustomMacroParams() = default;
};

/**
 * @brief Surface finishing parameters
 */
struct SurfaceFinishingParams {
    bool enabled = true;
    bool enable_ironing = true;                 // Enable surface ironing
    double ironing_spacing = 0.2;              // Ironing line spacing
    double ironing_speed = 30.0;               // Ironing speed
    double ironing_flow = 0.8;                 // Ironing flow rate
    bool enable_polishing = false;              // Enable polishing operations
    double polishing_pressure = 0.5;            // Polishing pressure
    int polishing_passes = 2;                   // Number of polishing passes

    SurfaceFinishingParams() = default;
};

/**
 * @brief Vibration compensation parameters
 */
struct VibrationCompensationParams {
    bool enabled = true;
    double resonance_frequency = 50.0;         // Printer resonance frequency
    double damping_factor = 0.7;                // Damping factor
    bool adaptive_compensation = true;           // Adaptive compensation
    double max_compensation_factor = 0.3;       // Maximum compensation factor
    double smoothing_window = 0.1;              // Smoothing window in seconds

    VibrationCompensationParams() = default;
};

/**
 * @brief Coasting parameters
 */
struct CoastingParams {
    bool enabled = true;
    double coasting_distance = 0.5;             // Coasting distance in mm
    double coasting_speed_factor = 0.8;         // Speed factor during coasting
    bool adaptive_coasting = true;              // Adaptive coasting
    double min_coasting_length = 0.1;           // Minimum coasting length
    double max_coasting_length = 2.0;           // Maximum coasting length

    CoastingParams() = default;
};

/**
 * @brief Wipe parameters
 */
struct WipeParams {
    bool enabled = true;
    double wipe_distance = 2.0;                // Wipe distance in mm
    double wipe_speed = 30.0;                   // Wipe speed
    bool enable_nozzle_cleaning = true;         // Enable nozzle cleaning
    double cleaning_distance = 5.0;             // Cleaning distance
    int cleaning_passes = 2;                   // Number of cleaning passes

    WipeParams() = default;
};

/**
 * @brief Retraction optimization parameters
 */
struct RetractionOptimizationParams {
    bool enabled = true;
    double adaptive_retraction_distance = 1.0;  // Adaptive retraction distance
    double min_retraction_distance = 0.5;       // Minimum retraction distance
    double max_retraction_distance = 5.0;       // Maximum retraction distance
    bool enable_deretractions = true;           // Enable deretractions
    double deretraction_speed_factor = 0.7;     // Deretraction speed factor
    bool smart_retraction = true;               // Smart retraction based on travel distance

    RetractionOptimizationParams() = default;
};

/**
 * @brief Z-hop parameters
 */
struct ZHopParams {
    bool enabled = true;
    double z_hop_height = 0.2;                 // Z-hop height
    bool adaptive_z_hop = true;                 // Adaptive Z-hop
    double min_hop_height = 0.1;                // Minimum hop height
    double max_hop_height = 0.5;                // Maximum hop height
    bool enable_lift_speed_control = true;      // Lift speed control
    double lift_speed = 10.0;                    // Lift speed

    ZHopParams() = default;
};

/**
 * @brief Advanced features configuration
 */
struct AdvancedFeaturesConfig {
    ArcWeldingParams arc_welding;
    PressureAdvanceParams pressure_advance;
    LinearAdvanceParams linear_advance;
    VariableExtrusionParams variable_extrusion;
    CustomMacroParams custom_macros;
    SurfaceFinishingParams surface_finishing;
    VibrationCompensationParams vibration_compensation;
    CoastingParams coasting;
    WipeParams wipe;
    RetractionOptimizationParams retraction_optimization;
    ZHopParams z_hop;

    // Global settings
    bool enable_all_features = true;
    bool optimize_for_speed = false;            // Optimize for speed vs quality
    bool enable_detailed_logging = false;       // Enable detailed logging
    double performance_threshold = 0.1;          // Performance threshold in seconds

    AdvancedFeaturesConfig() = default;
};

/**
 * @brief Arc segment representation
 */
struct ArcSegment {
    double start_x, start_y;                    // Start coordinates
    double end_x, end_y;                        // End coordinates
    double center_x, center_y;                  // Center coordinates
    double radius;                              // Radius
    bool clockwise;                             // Clockwise direction
    double start_angle, end_angle;              // Start and end angles

    ArcSegment() : radius(0), clockwise(false), start_angle(0), end_angle(0) {}
};

/**
 * @brief Extrusion adjustment
 */
struct ExtrusionAdjustment {
    double position;                            // Position along path (0.0 to 1.0)
    double multiplier;                          // Extrusion multiplier
    double smoothing_factor;                     // Smoothing factor

    ExtrusionAdjustment() : position(0), multiplier(1.0), smoothing_factor(0.5) {}
};

/**
 * @brief Macro context
 */
struct MacroContext {
    double current_x = 0.0;
    double current_y = 0.0;
    double current_z = 0.0;
    double current_e = 0.0;
    double current_feed_rate = 0.0;
    int current_layer = 0;
    double current_temp = 0.0;
    double current_bed_temp = 0.0;
    double print_progress = 0.0;
    double print_time_elapsed = 0.0;

    std::unordered_map<std::string, double> variables;
    std::unordered_map<std::string, std::string> strings;

    MacroContext() = default;
};

/**
 * @brief Advanced G-code Features System
 *
 * Implements advanced G-code features for improved print quality and performance.
 */
class AdvancedGCodeFeatures {
public:
    /**
     * @brief Constructor
     */
    AdvancedGCodeFeatures();

    /**
     * @brief Destructor
     */
    ~AdvancedGCodeFeatures();

    // Configuration
    void set_config(const AdvancedFeaturesConfig& config);
    const AdvancedFeaturesConfig& get_config() const;

    // Feature processing
    std::string process_gcode(const std::string& gcode, const MacroContext& context = MacroContext());
    std::vector<std::string> process_gcode_lines(const std::vector<std::string>& gcode_lines, const MacroContext& context = MacroContext());

    // Arc welding
    std::vector<ArcSegment> detect_arcs(const std::vector<std::string>& gcode_lines);
    std::string generate_arc_gcode(const ArcSegment& arc);
    bool can_fit_arc(const std::vector<std::string>& line_segments, ArcSegment& result);

    // Pressure advance
    std::string apply_pressure_advance(const std::string& gcode, const MacroContext& context);
    double calculate_pressure_advance_factor(double speed, double acceleration) const;
    std::string generate_pressure_advance_gcode(double factor, double duration);

    // Linear advance
    std::string apply_linear_advance(const std::string& gcode, const MacroContext& context);
    double calculate_linear_advance_factor(double speed, double extrusion_rate) const;
    std::string generate_linear_advance_gcode(double k_factor, double extrusion_rate);

    // Variable extrusion
    std::string apply_variable_extrusion(const std::string& gcode, const MacroContext& context);
    std::vector<ExtrusionAdjustment> calculate_extrusion_adjustments(const std::string& gcode) const;
    std::string generate_variable_extrusion_gcode(const ExtrusionAdjustment& adjustment);

    // Custom macros
    std::string process_custom_macros(const std::string& gcode, const MacroContext& context);
    bool register_custom_macro(const std::string& name, const std::string& macro_code);
    bool unregister_custom_macro(const std::string& name);
    std::string execute_macro(const std::string& name, const MacroContext& context);

    // Surface finishing
    std::string apply_surface_finishing(const std::string& gcode, const MacroContext& context);
    std::string generate_ironing_gcode(const std::string& layer_geometry);
    std::string generate_polishing_gcode(const std::string& surface_geometry);

    // Vibration compensation
    std::string apply_vibration_compensation(const std::string& gcode, const MacroContext& context);
    double calculate_vibration_compensation_factor(double speed, double acceleration) const;
    std::string generate_vibration_compensation_gcode(double factor);

    // Coasting
    std::string apply_coasting(const std::string& gcode, const MacroContext& context);
    std::string generate_coasting_gcode(double distance, double speed_factor);

    // Wipe
    std::string apply_wipe(const std::string& gcode, const MacroContext& context);
    std::string generate_wipe_gcode(double distance, double speed);

    // Retraction optimization
    std::string apply_retraction_optimization(const std::string& gcode, const MacroContext& context);
    double calculate_optimal_retraction_distance(double travel_distance) const;
    std::string generate_optimized_retraction_gcode(double distance, double speed);

    // Z-hop
    std::string apply_z_hop(const std::string& gcode, const MacroContext& context);
    double calculate_optimal_z_hop_height(double travel_distance) const;
    std::string generate_z_hop_gcode(double height, double speed);

    // Performance optimization
    bool is_feature_enabled(AdvancedFeatureType feature) const;
    void enable_feature(AdvancedFeatureType feature, bool enable);
    std::vector<AdvancedFeatureType> get_enabled_features() const;

    // Statistics and analysis
    struct FeatureStats {
        size_t arcs_generated = 0;
        size_t pressure_advance_commands = 0;
        size_t linear_advance_commands = 0;
        size_t variable_extrusion_adjustments = 0;
        size_t custom_macros_executed = 0;
        size_t surface_finishing_operations = 0;
        size_t vibration_compensation_commands = 0;
        size_t coasting_operations = 0;
        size_t wipe_operations = 0;
        size_t optimized_retractions = 0;
        size_t z_hop_operations = 0;
        double processing_time_ms = 0.0;
        double size_reduction_percent = 0.0;
    };

    FeatureStats get_statistics() const;
    void reset_statistics();

    // Validation and analysis
    bool validate_gcode_with_features(const std::string& gcode, std::string& error_message) const;
    std::vector<std::string> analyze_gcode_optimizations(const std::string& gcode) const;
    double estimate_performance_improvement(const std::string& original_gcode, const std::string& optimized_gcode) const;

private:
    // Arc detection and generation
    bool is_arc_candidate(const std::vector<std::string>& gcode_lines) const;
    ArcSegment fit_arc_to_points(const std::vector<std::string>& points) const;
    double calculate_arc_error(const std::vector<std::string>& points, const ArcSegment& arc) const;
    std::string generate_arc_command(const ArcSegment& arc, double feed_rate);

    // Motion analysis
    std::vector<double> extract_motion_data(const std::string& gcode) const;
    std::vector<double> calculate_velocities(const std::vector<double>& motion_data) const;
    std::vector<double> calculate_accelerations(const std::vector<double>& velocities) const;

    // Extrusion analysis
    std::vector<double> extract_extrusion_data(const std::string& gcode) const;
    std::vector<double> calculate_extrusion_rates(const std::vector<double>& extrusion_data) const;

    // Surface analysis
    std::vector<std::string> detect_surface_features(const std::string& gcode) const;
    std::vector<std::string> identify_top_surfaces(const std::string& gcode) const;
    std::vector<std::string> identify_critical_surfaces(const std::string& gcode) const;

    // Macro processing
    std::string substitute_macro_parameters(const std::string& macro_code, const MacroContext& context) const;
    bool evaluate_macro_condition(const std::string& condition, const MacroContext& context) const;
    std::string execute_macro_logic(const std::string& macro_code, const MacroContext& context);

    // Feature combination logic
    std::string combine_features(const std::string& gcode, const std::vector<std::string>& feature_results) const;
    bool are_features_compatible(const std::vector<AdvancedFeatureType>& features) const;
    std::vector<AdvancedFeatureType> prioritize_features(const std::vector<AdvancedFeatureType>& features) const;

    // Utility functions
    std::string clean_gcode(const std::string& gcode) const;
    std::vector<std::string> split_gcode_lines(const std::string& gcode) const;
    std::string join_gcode_lines(const std::vector<std::string>& lines) const;
    bool is_movement_command(const std::string& gcode_line) const;
    bool is_extrusion_command(const std::string& gcode_line) const;
    double extract_coordinate(const std::string& gcode_line, char axis) const;

    // Thread safety
    mutable std::mutex config_mutex_;
    mutable std::mutex stats_mutex_;

    // Configuration and state
    AdvancedFeaturesConfig config_;
    FeatureStats statistics_;
    std::unordered_map<std::string, std::string> custom_macros_;

    // Feature flags
    std::unordered_map<AdvancedFeatureType, bool> feature_enabled_;
};

/**
 * @brief Factory functions for common configurations
 */
AdvancedFeaturesConfig create_quality_focused_config();
AdvancedFeaturesConfig create_speed_focused_config();
AdvancedFeaturesConfig create_balanced_config();
AdvancedFeaturesConfig create_minimal_config();

/**
 * @brief Utility functions
 */
std::string feature_type_to_string(AdvancedFeatureType type);
AdvancedFeatureType string_to_feature_type(const std::string& type_str);
bool is_motion_optimization_feature(AdvancedFeatureType type);
bool is_quality_enhancement_feature(AdvancedFeatureType type);
bool is_compatibility_feature(AdvancedFeatureType type);

/**
 * @brief Validation functions
 */
bool validate_arc_welding_params(const ArcWeldingParams& params);
bool validate_pressure_advance_params(const PressureAdvanceParams& params);
bool validate_linear_advance_params(const LinearAdvanceParams& params);
bool validate_variable_extrusion_params(const VariableExtrusionParams& params);
bool validate_advanced_features_config(const AdvancedFeaturesConfig& config);

/**
 * @brief Analysis functions
 */
double estimate_arc_reduction(const std::string& gcode);
double estimate_pressure_advance_benefit(const std::string& gcode);
double estimate_linear_advance_benefit(const std::string& gcode);
std::vector<AdvancedFeatureType> recommend_features(const std::string& gcode, const std::string& printer_type);

} // namespace output
} // namespace turbo_snail