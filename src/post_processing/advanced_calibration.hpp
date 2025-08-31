#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "../geometry/polygon.hpp"
#include "../materials/filament_database.hpp"

namespace mako {
namespace post_processing {

/**
 * @brief Comprehensive calibration test suite
 */
struct CalibrationTest {
    std::string test_name;
    std::string description;
    std::string gcode_content;
    std::vector<std::string> instructions;
    std::string expected_result;
    
    // Test parameters
    std::unordered_map<std::string, double> test_parameters;
    std::vector<std::string> measurement_points;
    
    // Validation criteria
    double success_threshold = 0.95;   // 95% accuracy threshold
    std::string validation_method;     // "measurement", "visual", "mechanical"
};

/**
 * @brief Calibration result analysis
 */
struct CalibrationResult {
    std::string test_name;
    bool passed = false;
    double accuracy_score = 0.0;       // 0.0-1.0
    std::vector<double> measured_values;
    std::vector<double> expected_values;
    std::vector<std::string> issues_found;
    std::vector<std::string> recommendations;
    
    // Specific result data
    std::unordered_map<std::string, double> result_parameters;
    std::string result_summary;
};

/**
 * @brief Advanced calibration suite generator
 */
class AdvancedCalibration {
private:
    mako::materials::FilamentDatabase* material_db_;
    
    // Calibration test registry
    std::vector<CalibrationTest> available_tests_;
    
public:
    explicit AdvancedCalibration(mako::materials::FilamentDatabase* material_db = nullptr);
    
    /**
     * @brief Generate complete calibration suite for printer/material combination
     */
    struct CalibrationSuite {
        std::vector<CalibrationTest> tests;
        std::string setup_instructions;
        std::string post_print_instructions;
        double estimated_total_time; // minutes
        double total_material_usage; // grams
    };
    
    CalibrationSuite generateFullCalibrationSuite(
        const std::string& printer_profile,
        const std::string& material_type,
        double nozzle_diameter = 0.4
    );
    
    /**
     * @brief Individual calibration test generators
     */
    
    // Dimensional accuracy tests
    CalibrationTest generateDimensionalAccuracyTest(double nozzle_diameter);
    CalibrationTest generateXYCalibrationCube();
    CalibrationTest generateHoleTolerance Test();
    
    // Temperature optimization
    CalibrationTest generateTemperatureTowerTest(int start_temp, int end_temp, int step = 5);
    CalibrationTest generateOverhangTemperatureTest();
    CalibrationTest generateBridgingTemperatureTest();
    
    // Flow and extrusion
    CalibrationTest generateFlowRateTest();
    CalibrationTest generateExtrusionMultiplierTest();
    CalibrationTest generateLinearAdvanceTest();
    CalibrationTest generateVolumetricFlowTest();
    
    // Mechanical calibration
    CalibrationTest generateRetractionTest();
    CalibrationTest generateCoastingTest();
    CalibrationTest generateWipingTest();
    CalibrationTest generateZOffsetTest();
    
    // Speed and acceleration
    CalibrationTest generateSpeedTest();
    CalibrationTest generateAccelerationTest();
    CalibrationTest generateJerkTest();
    CalibrationTest generateInputShapingTest();
    
    // Quality and surface finish
    CalibrationTest generateSeamAlignmentTest();
    CalibrationTest generateSurfaceFinishTest();
    CalibrationTest generateLayerAdhesionTest();
    CalibrationTest generateStringingTest();
    
    // Multi-material specific
    CalibrationTest generatePurgeVolumeTest();
    CalibrationTest generateToolChangeTest();
    CalibrationTest generateColorTransitionTest();
    
    /**
     * @brief Advanced printer characterization
     */
    struct PrinterCharacterization {
        // Motion system
        double max_achievable_speed = 0.0;     // mm/s
        double max_acceleration = 0.0;          // mm/s²
        double resonance_frequencies[3] = {0}; // Hz for X, Y, Z axes
        double positioning_accuracy = 0.0;     // mm RMS error
        
        // Thermal characteristics
        double heating_rate = 0.0;             // °C/min
        double cooling_rate = 0.0;             // °C/min
        double temperature_stability = 0.0;     // ±°C variation
        double thermal_runaway_threshold = 0.0; // °C/s
        
        // Extrusion system
        double max_volumetric_flow = 0.0;      // mm³/s
        double pressure_advance_k = 0.0;        // K-factor
        double extruder_steps_per_mm = 0.0;    // steps/mm
        double bowden_length = 0.0;            // mm (0 for direct drive)
        
        // Mechanical properties
        double belt_tension[2] = {0};          // X, Y belt tensions
        double backlash[3] = {0};              // X, Y, Z backlash in mm
        double layer_height_consistency = 0.0; // Standard deviation
        
        std::string characterization_summary;
    };
    
    PrinterCharacterization characterizePrinter(const std::string& printer_profile);
    
    /**
     * @brief Automatic parameter optimization
     */
    struct OptimizationTarget {
        std::string parameter_name;
        double current_value;
        double min_value;
        double max_value;
        double step_size;
        std::string optimization_goal; // "minimize", "maximize", "target"
        double target_value = 0.0;     // For target optimization
    };
    
    std::unordered_map<std::string, double> optimizeParameters(
        const std::vector<OptimizationTarget>& targets,
        const std::string& quality_metric,
        int max_iterations = 20
    );
    
    /**
     * @brief Material-specific calibration optimization
     */
    struct MaterialOptimization {
        std::string material_id;
        double optimal_temperature;
        double optimal_flow_rate;
        double optimal_print_speed;
        double optimal_cooling_fan_speed;
        double optimal_retraction_distance;
        
        std::vector<std::string> optimization_notes;
        double confidence_level; // 0.0-1.0
    };
    
    MaterialOptimization optimizeForMaterial(
        const mako::materials::FilamentSpec& material,
        const std::string& printer_profile
    );
    
    /**
     * @brief Calibration result analysis and recommendations
     */
    CalibrationResult analyzeCalibrationPrint(
        const CalibrationTest& test,
        const std::vector<double>& measurements
    );
    
    /**
     * @brief Generate calibration report
     */
    struct CalibrationReport {
        std::string printer_profile;
        std::string material_type;
        std::vector<CalibrationResult> test_results;
        std::unordered_map<std::string, double> optimized_parameters;
        std::string overall_assessment;
        std::vector<std::string> critical_issues;
        std::vector<std::string> improvement_suggestions;
        double overall_score; // 0.0-1.0
    };
    
    CalibrationReport generateCalibrationReport(
        const std::vector<CalibrationResult>& results
    );
    
    /**
     * @brief Quality scoring system
     */
    struct QualityMetrics {
        double dimensional_accuracy = 0.0;     // % accuracy
        double surface_quality = 0.0;          // 0.0-1.0 score
        double layer_adhesion = 0.0;          // 0.0-1.0 score  
        double overhang_quality = 0.0;        // 0.0-1.0 score
        double bridging_quality = 0.0;        // 0.0-1.0 score
        double stringing_score = 0.0;         // 0.0-1.0 (1.0 = no stringing)
        double seam_quality = 0.0;            // 0.0-1.0 score
        
        double overall_quality = 0.0;         // Weighted average
    };
    
    QualityMetrics evaluateQuality(const CalibrationResult& result);
    
    /**
     * @brief Predictive print success analysis
     */
    struct SuccessPrediction {
        double success_probability = 0.0;     // 0.0-1.0
        std::vector<std::string> risk_factors;
        std::vector<std::string> success_factors;
        std::string confidence_level;         // "high", "medium", "low"
        std::vector<std::string> recommendations;
    };
    
    SuccessPrediction predictPrintSuccess(
        const std::string& gcode_file,
        const CalibrationReport& calibration_data
    );
    
    /**
     * @brief Advanced measurement tools integration
     */
    struct MeasurementInterface {
        std::string device_type;              // "caliper", "micrometer", "camera", "manual"
        std::function<std::vector<double>(const std::string&)> measurement_function;
        double accuracy = 0.01;               // mm measurement accuracy
        bool automated = false;
    };
    
    void registerMeasurementDevice(const MeasurementInterface& device);
    
    /**
     * @brief Calibration scheduling and automation
     */
    struct CalibrationSchedule {
        std::vector<std::string> test_sequence;
        std::vector<int> print_counts_between; // Prints between each test
        bool auto_trigger = false;
        std::chrono::hours schedule_interval{168}; // Weekly by default
    };
    
    void schedulePeriodicCalibration(const CalibrationSchedule& schedule);
    
private:
    // Test generation helpers
    std::string generateTestGeometry(const std::string& test_type, double scale = 1.0);
    std::string addCalibrationMarkers(const std::string& gcode, const std::vector<std::string>& markers);
    
    // Analysis helpers
    double calculateDimensionalError(const std::vector<double>& measured, const std::vector<double>& expected);
    double evaluateSurfaceQuality(const std::vector<double>& roughness_measurements);
    bool detectStringing(const std::string& test_result_image_path);
    
    // Optimization algorithms
    std::unordered_map<std::string, double> gradientDescentOptimization(
        const std::function<double(const std::unordered_map<std::string, double>&)>& objective_function,
        const std::vector<OptimizationTarget>& parameters,
        int max_iterations
    );
    
    std::unordered_map<std::string, double> bayesianOptimization(
        const std::function<double(const std::unordered_map<std::string, double>&)>& objective_function,
        const std::vector<OptimizationTarget>& parameters,
        int max_iterations
    );
    
    // Quality assessment
    double calculateWeightedQualityScore(const QualityMetrics& metrics);
    std::vector<std::string> identifyQualityIssues(const QualityMetrics& metrics);
    
    // Material compatibility
    bool isMaterialCompatibleWithTest(const std::string& material_type, const std::string& test_type);
    void adjustTestForMaterial(CalibrationTest& test, const mako::materials::FilamentSpec& material);
};

/**
 * @brief Automated calibration workflow manager
 */
class CalibrationWorkflow {
private:
    AdvancedCalibration* calibration_system_;
    std::vector<CalibrationTest> pending_tests_;
    std::vector<CalibrationResult> completed_results_;
    
public:
    explicit CalibrationWorkflow(AdvancedCalibration* calibration_system);
    
    /**
     * @brief Start automated calibration workflow
     */
    void startWorkflow(const std::string& printer_profile, const std::string& material_type);
    
    /**
     * @brief Process completed test result
     */
    void processTestResult(const std::string& test_name, const std::vector<double>& measurements);
    
    /**
     * @brief Get next test in sequence
     */
    CalibrationTest getNextTest();
    
    /**
     * @brief Check if workflow is complete
     */
    bool isComplete() const;
    
    /**
     * @brief Generate final calibration profile
     */
    std::unordered_map<std::string, double> generateOptimizedProfile();
    
    /**
     * @brief Save calibration profile to file
     */
    bool saveProfile(const std::string& file_path);
    
    /**
     * @brief Load existing calibration profile
     */
    bool loadProfile(const std::string& file_path);
};

} // namespace post_processing
} // namespace mako