#pragma once

#include <vector>
#include <string>
#include <memory>
#include <functional>
#include "../geometry/polygon.hpp"
#include "../parameters/print_parameters.hpp"

namespace mako {
namespace calibration {

/**
 * @brief Flow measurement point for calibration
 */
struct FlowMeasurement {
    double flow_multiplier;             // Flow multiplier being tested
    double expected_width;              // mm - Expected line width
    double measured_width;              // mm - Actual measured width (if available)
    double quality_score;               // 0.0-1.0 - Visual quality assessment
    bool under_extruded;                // True if under-extruded
    bool over_extruded;                 // True if over-extruded
    std::string notes;                  // Human-readable notes
};

/**
 * @brief Calibration tower segment
 */
struct CalibrationSegment {
    int layer_start;                    // Starting layer
    int layer_end;                      // Ending layer
    double parameter_value;             // Value being tested (flow, temp, PA, etc.)
    std::string parameter_name;         // Parameter being calibrated
    std::vector<mako::geometry::Polygon> geometry; // Tower geometry for this segment
};

/**
 * @brief Calibration tower configuration
 */
struct CalibrationTower {
    std::string calibration_type;       // "flow", "temperature", "pressure_advance"
    std::vector<CalibrationSegment> segments;
    double tower_width = 20.0;          // mm - Tower width
    double tower_depth = 20.0;          // mm - Tower depth  
    double segment_height = 10.0;       // mm - Height per segment
    int walls_count = 2;                // Number of perimeter walls
    double infill_density = 20.0;       // % infill density
    
    // Test patterns
    bool include_single_wall = true;    // Include single wall test
    bool include_bridging = true;       // Include bridge test
    bool include_overhang = true;       // Include overhang test
    bool include_retraction = true;     // Include retraction test
};

/**
 * @brief Flow analysis results
 */
struct FlowAnalysis {
    double optimal_flow_multiplier;     // Recommended flow multiplier
    double confidence_level;            // 0.0-1.0 - Confidence in recommendation
    std::vector<FlowMeasurement> measurements;
    std::string analysis_method;        // Method used for analysis
    std::string recommendations;        // Text recommendations
    
    // Quality metrics
    double dimensional_accuracy;        // How close to target dimensions
    double surface_quality;             // Surface finish quality
    double layer_adhesion;              // Inter-layer bonding strength
};

/**
 * @brief Advanced flow calibration system
 */
class FlowCalibrator {
private:
    mako::parameters::FlowCalibrationParameters params_;
    
    // Calibration data
    std::vector<FlowMeasurement> calibration_history_;
    double current_optimal_flow_ = 1.0;
    
public:
    explicit FlowCalibrator(const mako::parameters::FlowCalibrationParameters& params);
    
    /**
     * @brief Generate flow calibration tower G-code
     */
    std::string generateFlowCalibrationTower(
        const std::string& material_type,
        double nozzle_diameter,
        double layer_height
    );
    
    /**
     * @brief Generate pressure advance calibration pattern
     */
    std::string generatePressureAdvanceCalibration(
        double start_pa = 0.0,
        double end_pa = 0.1,
        double step_pa = 0.005
    );
    
    /**
     * @brief Generate temperature tower
     */
    std::string generateTemperatureTower(
        int start_temp = 180,
        int end_temp = 220,
        int temp_step = 5
    );
    
    /**
     * @brief Analyze flow based on single wall test
     */
    FlowAnalysis analyzeSingleWallTest(
        const std::vector<double>& measured_widths,
        const std::vector<double>& flow_multipliers,
        double target_width
    );
    
    /**
     * @brief Automatic flow optimization based on geometry
     */
    double calculateOptimalFlow(
        const std::vector<mako::geometry::Polygon>& layer_contours,
        double nozzle_diameter,
        double layer_height,
        const std::string& feature_type = "perimeter"
    );
    
    /**
     * @brief Real-time flow adjustment during printing
     */
    double adjustFlowForGeometry(
        const mako::geometry::Polygon& current_feature,
        double base_flow,
        const std::string& feature_type
    );
    
    /**
     * @brief Generate comprehensive calibration suite
     */
    struct CalibrationSuite {
        std::string flow_tower_gcode;
        std::string temp_tower_gcode;  
        std::string pa_test_gcode;
        std::string retraction_test_gcode;
        std::string instructions;
    };
    
    CalibrationSuite generateCalibrationSuite(
        const std::string& material_type,
        const std::string& printer_profile
    );
    
    /**
     * @brief Adaptive flow control for different feature types
     */
    struct FlowSettings {
        double perimeter_flow = 1.0;
        double infill_flow = 1.0;
        double bridge_flow = 0.95;
        double first_layer_flow = 1.05;
        double support_flow = 0.9;
    };
    
    FlowSettings calculateAdaptiveFlowSettings(
        const std::string& material_type,
        double nozzle_diameter,
        double layer_height
    );
    
    /**
     * @brief Machine learning-based flow prediction
     */
    double predictOptimalFlow(
        const std::string& material_type,
        double temperature,
        double speed,
        double layer_height,
        const std::string& feature_type
    );
    
    /**
     * @brief Save calibration results for future use
     */
    void saveCalibrationResults(const FlowAnalysis& results, const std::string& material_id);
    
    /**
     * @brief Load previous calibration results
     */
    FlowAnalysis loadCalibrationResults(const std::string& material_id);
    
private:
    // Helper methods
    std::string generateTowerLayer(
        int layer_number,
        double flow_multiplier,
        const CalibrationTower& tower_config
    );
    
    std::string generateTestPattern(
        const std::string& pattern_type,
        double parameter_value,
        const mako::geometry::Point& position
    );
    
    double calculateDimensionalAccuracy(
        const std::vector<double>& measured_values,
        const std::vector<double>& expected_values
    );
    
    double evaluateFlowQuality(
        double flow_multiplier,
        const std::vector<double>& quality_metrics
    );
    
    // Advanced analysis
    double calculateVolumetricFlow(
        double speed,           // mm/s
        double width,          // mm  
        double height,         // mm
        double flow_multiplier = 1.0
    );
    
    bool isFlowOptimal(
        double measured_width,
        double expected_width,
        double tolerance = 0.05  // 5% tolerance
    );
    
    // G-code generation helpers
    std::string generateMoveTo(double x, double y, double z = -1, double f = -1);
    std::string generateExtrudeTo(double x, double y, double e, double f = -1);
    std::string generateRetract(double distance = 2.0);
    std::string generateUnretract(double distance = 2.0);
    std::string generateComment(const std::string& comment);
};

/**
 * @brief Linear advance calibration pattern generator
 */
class LinearAdvanceCalibrator {
private:
    double start_k_factor_;
    double end_k_factor_;
    double step_size_;
    
public:
    LinearAdvanceCalibrator(double start_k = 0.0, double end_k = 0.1, double step = 0.005);
    
    /**
     * @brief Generate linear advance calibration pattern
     */
    std::string generateCalibrationPattern();
    
    /**
     * @brief Analyze linear advance results
     */
    double analyzeResults(const std::vector<double>& quality_scores);
};

} // namespace calibration
} // namespace mako