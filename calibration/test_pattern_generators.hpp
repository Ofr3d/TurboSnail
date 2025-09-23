#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Test pattern generators for calibration workflows
 *
 * This class provides comprehensive test pattern generation for all calibration types,
 * with optimized geometries and professional-grade accuracy.
 */
class TestPatternGenerators {
public:
    TestPatternGenerators();
    ~TestPatternGenerators() = default;

    // Flow calibration patterns
    CalibrationPattern generate_flow_calibration_tower(
        double flow_rate_min,
        double flow_rate_max,
        int steps,
        double test_line_width = 0.4,
        double layer_height = 0.2
    );

    CalibrationPattern generate_flow_accuracy_test(
        double target_line_width,
        int test_lines = 10,
        double line_length = 100.0
    );

    CalibrationPattern generate_extrusion_consistency_test(
        double extrusion_length,
        int test_segments = 20,
        double segment_spacing = 5.0
    );

    // Pressure advance calibration patterns
    CalibrationPattern generate_pressure_advance_test_pattern(
        double pressure_min,
        double pressure_max,
        int steps,
        double corner_angle = 90.0,
        double test_speed = 50.0
    );

    CalibrationPattern generate_corner_quality_test(
        std::vector<double> pressure_values,
        std::vector<double> corner_angles,
        double test_speed = 50.0
    );

    CalibrationPattern generate_acceleration_response_test(
        std::vector<double> pressure_values,
        double acceleration_min = 500.0,
        double acceleration_max = 5000.0
    );

    // Vibration calibration patterns
    CalibrationPattern generate_vibration_test_pattern(
        double frequency_min,
        double frequency_max,
        int steps,
        double amplitude = 1.0,
        std::string test_axis = "XY"
    );

    CalibrationPattern generate_resonance_detection_pattern(
        const std::vector<double>& test_frequencies,
        double pattern_size = 100.0
    );

    CalibrationPattern generate_input_shaping_test(
        const std::vector<double>& shaping_frequencies,
        double pattern_complexity = 1.0
    );

    // Temperature calibration patterns
    CalibrationPattern generate_temperature_tower(
        double temp_min,
        double temp_max,
        int steps,
        double test_height = 50.0,
        double base_size = 20.0
    );

    CalibrationPattern generate_overhang_test(
        std::vector<double> temperatures,
        std::vector<double> overhang_angles,
        double test_size = 40.0
    );

    CalibrationPattern generate_bridging_test(
        std::vector<double> temperatures,
        std::vector<double> bridge_lengths,
        double support_spacing = 10.0
    );

    // Bed leveling calibration patterns
    CalibrationPattern generate_bed_leveling_grid(
        int grid_points_x = 5,
        int grid_points_y = 5,
        double grid_spacing = 40.0,
        double line_width = 0.4
    );

    CalibrationPattern generate_first_layer_test(
        double test_area_x = 100.0,
        double test_area_y = 100.0,
        double line_spacing = 0.8
    );

    CalibrationPattern generate_bed_adhesion_test(
        std::vector<double> bed_temperatures,
        std::vector<double> nozzle_temperatures,
        double test_size = 30.0
    );

    // Linear advance calibration patterns
    CalibrationPattern generate_linear_advance_test_pattern(
        double advance_min,
        double advance_max,
        int steps,
        double speed_min = 20.0,
        double speed_max = 100.0
    );

    CalibrationPattern generate_speed_advance_test(
        std::vector<double> advance_factors,
        std::vector<double> test_speeds,
        double pattern_length = 50.0
    );

    CalibrationPattern generate_acceleration_advance_test(
        std::vector<double> advance_factors,
        std::vector<double> accelerations,
        double test_distance = 30.0
    );

    // Retraction calibration patterns
    CalibrationPattern generate_retraction_tower(
        double retraction_min,
        double retraction_max,
        int steps,
        double travel_distance = 20.0,
        double tower_spacing = 5.0
    );

    CalibrationPattern generate_stringing_test(
        std::vector<double> retraction_distances,
        std::vector<double> retraction_speeds,
        double travel_distance = 30.0
    );

    CalibrationPattern generate_oozing_test(
        std::vector<double> retraction_distances,
        std::vector<double> cooldown_times,
        double test_height = 20.0
    );

    // Multi-material calibration patterns
    CalibrationPattern generate_multi_material_flow_test(
        int material_count,
        std::vector<double> flow_rates,
        double transition_distance = 10.0
    );

    CalibrationPattern generate_material_transition_test(
        int material_count,
        std::vector<double> purge_volumes,
        double test_length = 50.0
    );

    CalibrationPattern generate_color_calibration_test(
        int material_count,
        double test_size = 40.0,
        double gradient_height = 5.0
    );

    // Advanced quality test patterns
    CalibrationPattern generate_surface_quality_test(
        std::vector<double> layer_heights,
        std::vector<double> extrusion_widths,
        double test_area = 50.0
    );

    CalibrationPattern generate_dimensional_accuracy_test(
        std::vector<double> target_dimensions,
        double tolerance = 0.1,
        double test_height = 10.0
    );

    CalibrationPattern generate_tolerance_test(
        std::vector<double> clearances,
        std::vector<double> fit_types,
        double test_size = 30.0
    );

    // Comprehensive test suites
    std::vector<CalibrationPattern> generate_complete_calibration_suite(
        const PrinterProfile& printer,
        const MaterialProfile& material
    );

    std::vector<CalibrationPattern> generate_quality_assessment_suite(
        const std::vector<std::string>& test_types,
        double complexity_level = 1.0
    );

    std::vector<CalibrationPattern> generate_production_validation_suite(
        const PrinterProfile& printer,
        const MaterialProfile& material,
        int validation_level = 1
    );

    // Pattern optimization
    CalibrationPattern optimize_pattern_for_printer(
        const CalibrationPattern& pattern,
        const PrinterProfile& printer
    );

    CalibrationPattern optimize_pattern_for_material(
        const CalibrationPattern& pattern,
        const MaterialProfile& material
    );

    CalibrationPattern optimize_pattern_print_time(
        const CalibrationPattern& pattern,
        double target_time_minutes
    );

    // Pattern validation
    bool validate_pattern_geometry(const CalibrationPattern& pattern) const;
    bool validate_pattern_printability(const CalibrationPattern& pattern, const PrinterProfile& printer) const;
    std::vector<std::string> get_pattern_warnings(const CalibrationPattern& pattern) const;

    // Pattern analysis
    struct PatternAnalysis {
        double estimated_print_time_minutes;
        double estimated_filament_usage_mm;
        double estimated_material_usage_grams;
        int total_layers;
        double max_dimension_x;
        double max_dimension_y;
        double max_dimension_z;
        std::vector<std::string> quality_assessments;
        double complexity_score;
    };

    PatternAnalysis analyze_pattern(const CalibrationPattern& pattern, const PrinterProfile& printer) const;

    // Custom pattern generation
    CalibrationPattern generate_custom_pattern(
        const std::map<std::string, std::variant<double, std::string, bool>>& parameters,
        const std::string& pattern_type
    );

    bool register_custom_pattern_generator(
        const std::string& pattern_type,
        std::function<CalibrationPattern(const std::map<std::string, std::variant<double, std::string, bool>>&)> generator
    );

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Internal geometry generation
    std::vector<std::vector<double>> generate_tower_geometry(
        double base_size,
        double height,
        int steps,
        double step_height
    ) const;

    std::vector<std::vector<double>> generate_grid_geometry(
        int grid_points_x,
        int grid_points_y,
        double spacing,
        double line_width
    ) const;

    std::vector<std::vector<double>> generate_spiral_geometry(
        double start_radius,
        double end_radius,
        double height,
        int turns,
        int points_per_turn
    ) const;

    std::vector<std::vector<double>> generate_test_line_geometry(
        std::vector<std::vector<double>> start_points,
        std::vector<std::vector<double>> end_points,
        double line_width
    ) const;

    // Pattern utilities
    std::vector<std::vector<int>> generate_triangular_topology(
        const std::vector<std::vector<double>>& vertices
    ) const;

    std::vector<std::vector<int>> generate_quad_topology(
        const std::vector<std::vector<double>>& vertices
    ) const;

    std::vector<std::vector<int>> generate_line_topology(
        const std::vector<std::vector<double>>& vertices
    ) const;

    // Parameter validation
    bool validate_flow_parameters(double flow_min, double flow_max, int steps) const;
    bool validate_temperature_parameters(double temp_min, double temp_max, int steps) const;
    bool validate_pattern_dimensions(const std::vector<std::vector<double>>& vertices) const;
};

/**
 * @brief Advanced 3D pattern generation
 */
class AdvancedPatternGenerator {
public:
    AdvancedPatternGenerator();
    ~AdvancedPatternGenerator() = default;

    // Complex 3D geometries
    CalibrationPattern generate_sphere_test(
        double radius,
        int resolution_u = 32,
        int resolution_v = 16
    );

    CalibrationPattern generate_cylinder_test(
        double radius,
        double height,
        int resolution = 32
    );

    CalibrationPattern generate_torus_test(
        double major_radius,
        double minor_radius,
        int resolution_u = 32,
        int resolution_v = 16
    );

    // Organic shapes
    CalibrationPattern generate_organic_shape_test(
        const std::vector<std::vector<double>>& control_points,
        double complexity = 1.0
    );

    CalibrationPattern generate_fractal_pattern(
        const std::string& fractal_type,
        int iterations,
        double base_size = 50.0
    );

    // Functional test patterns
    CalibrationPattern generate_mechanical_test_pattern(
        const std::string& test_type,
        std::vector<double> dimensions,
        double tolerance = 0.1
    );

    CalibrationPattern generate_interference_test_pattern(
        std::vector<double> clearances,
        std::vector<double> tolerances
    );

    // Stress test patterns
    CalibrationPattern generate_structural_test_pattern(
        const std::string& structure_type,
        std::vector<double> loads,
        double safety_factor = 2.0
    );

    CalibrationPattern generate_thermal_expansion_test(
        std::vector<double> temperature_ranges,
        std::vector<double> expansion_coefficients
    );

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Intelligent pattern optimization
 */
class IntelligentPatternOptimizer {
public:
    IntelligentPatternOptimizer();
    ~IntelligentPatternOptimizer() = default;

    // Optimization algorithms
    CalibrationPattern optimize_for_print_quality(
        const CalibrationPattern& pattern,
        const PrinterProfile& printer,
        const MaterialProfile& material
    );

    CalibrationPattern optimize_for_print_speed(
        const CalibrationPattern& pattern,
        const PrinterProfile& printer,
        double target_time_reduction = 0.3
    );

    CalibrationPattern optimize_for_material_efficiency(
        const CalibrationPattern& pattern,
        const MaterialProfile& material,
        double target_material_saving = 0.2
    );

    // Multi-objective optimization
    CalibrationPattern multi_objective_optimization(
        const CalibrationPattern& pattern,
        const std::map<std::string, double>& optimization_weights,
        const PrinterProfile& printer,
        const MaterialProfile& material
    );

    // Adaptive pattern generation
    CalibrationPattern generate_adaptive_pattern(
        const std::string& calibration_type,
        const std::map<std::string, double>& printer_capabilities,
        const std::map<std::string, double>& material_properties
    );

    // Learning-based optimization
    bool learn_from_previous_results(
        const std::vector<CalibrationResult>& previous_results,
        const std::string& calibration_type
    );

    CalibrationPattern generate_intelligent_pattern(
        const std::string& calibration_type,
        const PrinterProfile& printer,
        const MaterialProfile& material
    );

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace turbo_snail