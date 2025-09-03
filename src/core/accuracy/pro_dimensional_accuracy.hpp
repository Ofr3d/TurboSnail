/**
 * @file pro_dimensional_accuracy.hpp
 * @brief PRO-TIER: Dimensional Accuracy Correction with ±0.1mm Precision
 * 
 * This is a Pro-tier feature that provides:
 * - Advanced shrinkage compensation using ML prediction models
 * - Real-time thermal expansion modeling during print execution
 * - Material-specific dimensional correction profiles
 * - Multi-axis precision control with micro-adjustments
 * 
 * Business Target: ±0.1mm dimensional accuracy across all axes for
 * commercial-grade parts that makers can sell with confidence.
 * 
 * Technical Implementation:
 * - ML-based shrinkage prediction trained on material databases
 * - Real-time thermal modeling with layer-by-layer compensation
 * - Advanced geometric correction algorithms for complex shapes
 * - Printer-specific calibration and compensation profiles
 * 
 * Performance Requirements:
 * - Correction processing time <2 seconds for interactive slicing
 * - Dimensional accuracy validated through precision measurement
 * - Material database with >50 common printing materials
 * - Support for complex geometries including overhangs and bridges
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <string>
#include <map>

namespace mako {
namespace accuracy {

/**
 * @brief Material properties for dimensional correction
 */
struct MaterialProperties {
    std::string material_name;
    
    // Shrinkage properties
    double linear_shrinkage_xy = 0.0;      // XY plane shrinkage (%)
    double linear_shrinkage_z = 0.0;       // Z-axis shrinkage (%)
    double thermal_expansion = 0.0;        // Thermal expansion coefficient
    
    // Temperature behavior
    double glass_transition_temp = 0.0;    // Glass transition temperature (°C)
    double melting_temp = 0.0;             // Melting temperature (°C)
    double cooling_rate = 0.0;             // Cooling rate factor
    
    // Mechanical properties
    double elastic_modulus = 0.0;          // Young's modulus (MPa)
    double poisson_ratio = 0.3;            // Poisson's ratio
    double yield_strength = 0.0;           // Yield strength (MPa)
    
    // Printing behavior
    double warping_tendency = 0.0;         // Warping risk factor (0-1)
    double layer_adhesion = 1.0;           // Layer adhesion strength
    double flow_compensation = 0.0;        // Flow rate compensation (%)
};

/**
 * @brief Printer-specific calibration profile
 */
struct PrinterProfile {
    std::string printer_name;
    
    // Mechanical accuracy
    double xy_accuracy = 0.1;              // XY positioning accuracy (mm)
    double z_accuracy = 0.05;              // Z positioning accuracy (mm)
    double extruder_accuracy = 0.02;       // Extrusion accuracy (mm)
    
    // Thermal characteristics
    double hotend_thermal_mass = 1.0;      // Hotend thermal mass factor
    double bed_thermal_mass = 1.0;         // Bed thermal mass factor
    double chamber_heat_retention = 0.0;   // Chamber heat retention (0-1)
    
    // Motion system
    double xy_backlash = 0.0;              // XY backlash compensation (mm)
    double z_backlash = 0.0;               // Z backlash compensation (mm)
    double belt_stretch = 0.0;             // Belt stretch compensation (%)
    
    // Calibration offsets
    geometry::Point3D dimensional_offset;  // Global dimensional offset
    geometry::Point3D scaling_factor;      // Per-axis scaling factors
};

/**
 * @brief Real-time dimensional correction result
 */
struct DimensionalCorrection {
    // Geometric corrections
    geometry::Point3D linear_corrections;     // Linear dimension corrections (mm)
    geometry::Point3D scaling_corrections;    // Scaling factor corrections
    std::vector<geometry::Point2D> contour_adjustments; // Per-contour adjustments
    
    // Thermal corrections
    double thermal_compensation_xy = 0.0;     // Thermal compensation XY (mm)
    double thermal_compensation_z = 0.0;      // Thermal compensation Z (mm)
    std::vector<double> layer_thermal_adjust; // Per-layer thermal adjustments
    
    // Material-specific corrections
    double shrinkage_compensation = 0.0;      // Overall shrinkage compensation (%)
    double flow_rate_adjustment = 0.0;        // Flow rate adjustment (%)
    double speed_compensation = 0.0;          // Speed adjustment for accuracy (%)
    
    // Quality metrics
    double predicted_accuracy_xy = 0.1;       // Predicted XY accuracy (mm)
    double predicted_accuracy_z = 0.05;       // Predicted Z accuracy (mm)
    double confidence_score = 0.95;           // Correction confidence (0-1)
    
    // Performance data
    double correction_time_ms = 0.0;          // Processing time
    int ml_predictions_used = 0;              // Number of ML predictions applied
    bool meets_target_accuracy = true;       // Meets ±0.1mm target
};

/**
 * @brief Pro-tier dimensional accuracy parameters
 */
struct ProAccuracyParams {
    // Target accuracy specifications
    double target_accuracy_xy = 0.1;         // Target XY accuracy (mm)
    double target_accuracy_z = 0.05;         // Target Z accuracy (mm)
    double safety_margin = 0.02;             // Additional safety margin (mm)
    
    // ML model settings
    std::string ml_model_path = "models/dimensional_predictor.bin";
    double prediction_confidence_threshold = 0.8;
    bool enable_real_time_learning = false;
    
    // Thermal modeling
    bool enable_thermal_modeling = true;
    double thermal_update_frequency = 1.0;   // Updates per second
    int thermal_history_layers = 10;         // Layers to consider for thermal history
    
    // Correction aggressiveness
    double max_linear_correction = 0.5;      // Maximum linear correction (mm)
    double max_scaling_correction = 0.05;    // Maximum scaling correction (5%)
    bool enable_micro_adjustments = true;    // Enable sub-0.1mm adjustments
    
    // Quality validation
    bool enable_validation = true;
    double validation_tolerance = 0.02;      // Validation tolerance (mm)
    int validation_samples = 100;            // Number of validation points
};

/**
 * @brief PRO-TIER: Advanced Dimensional Accuracy Correction Engine
 * 
 * This class provides sophisticated dimensional accuracy correction using:
 * 1. ML-based shrinkage prediction for different materials
 * 2. Real-time thermal modeling during print execution
 * 3. Advanced geometric correction algorithms
 * 4. Printer-specific calibration profiles
 */
class ProDimensionalAccuracy {
public:
    ProDimensionalAccuracy();
    ~ProDimensionalAccuracy();
    
    /**
     * @brief Main Pro-tier dimensional accuracy correction function
     * 
     * Applies comprehensive dimensional corrections to achieve ±0.1mm accuracy
     * across all axes for commercial-grade precision.
     * 
     * @param geometry Input geometry to correct
     * @param material Material properties for correction
     * @param printer Printer profile for calibration
     * @param params Pro-tier accuracy parameters
     * @return Complete dimensional correction results
     */
    DimensionalCorrection apply_dimensional_correction(
        const geometry::Polygons& geometry,
        const MaterialProperties& material,
        const PrinterProfile& printer,
        const ProAccuracyParams& params = ProAccuracyParams{}
    );
    
    /**
     * @brief ML-based shrinkage prediction
     * 
     * Uses trained machine learning models to predict material shrinkage
     * based on geometry, material properties, and printing conditions.
     * 
     * @param geometry Input geometry
     * @param material Material properties
     * @param print_temp Printing temperature
     * @param params Prediction parameters
     * @return Predicted shrinkage values
     */
    geometry::Point3D predict_material_shrinkage(
        const geometry::Polygons& geometry,
        const MaterialProperties& material,
        double print_temp,
        const ProAccuracyParams& params
    );
    
    /**
     * @brief Real-time thermal expansion modeling
     * 
     * Models thermal expansion and contraction during printing
     * to provide real-time dimensional corrections.
     * 
     * @param geometry Current geometry
     * @param current_temp Current temperatures
     * @param material Material properties
     * @param params Thermal modeling parameters
     * @return Thermal correction adjustments
     */
    geometry::Point3D calculate_thermal_corrections(
        const geometry::Polygons& geometry,
        const std::vector<double>& current_temp,
        const MaterialProperties& material,
        const ProAccuracyParams& params
    );
    
    /**
     * @brief Advanced geometric correction algorithms
     * 
     * Applies sophisticated geometric corrections for complex shapes,
     * including compensation for overhangs, bridges, and curved surfaces.
     * 
     * @param geometry Input geometry
     * @param base_corrections Base dimensional corrections
     * @param params Geometric correction parameters
     * @return Enhanced geometric corrections
     */
    std::vector<geometry::Point2D> apply_geometric_corrections(
        const geometry::Polygons& geometry,
        const DimensionalCorrection& base_corrections,
        const ProAccuracyParams& params
    );
    
    /**
     * @brief Load material database
     * 
     * Loads comprehensive material property database for accurate
     * dimensional correction across 50+ common printing materials.
     * 
     * @param database_path Path to material database
     * @return Success status
     */
    bool load_material_database(const std::string& database_path);
    
    /**
     * @brief Calibrate printer profile
     * 
     * Creates printer-specific calibration profile through automated
     * test prints and precision measurements.
     * 
     * @param printer_name Printer identification
     * @param calibration_data Calibration measurement data
     * @return Calibrated printer profile
     */
    PrinterProfile calibrate_printer_profile(
        const std::string& printer_name,
        const std::vector<geometry::Point3D>& calibration_data
    );
    
    /**
     * @brief Validate dimensional accuracy
     * 
     * Validates predicted dimensional accuracy against actual measurements
     * to ensure ±0.1mm precision target is met.
     * 
     * @param predicted_dimensions Predicted dimensions
     * @param actual_dimensions Measured dimensions
     * @param tolerance Validation tolerance
     * @return Validation results and accuracy metrics
     */
    bool validate_dimensional_accuracy(
        const std::vector<geometry::Point3D>& predicted_dimensions,
        const std::vector<geometry::Point3D>& actual_dimensions,
        double tolerance = 0.1
    );
    
    // Performance monitoring and business metrics
    void set_progress_callback(std::function<void(double)> callback) { progress_callback_ = callback; }
    double get_last_accuracy_xy() const { return last_accuracy_xy_; }
    double get_last_accuracy_z() const { return last_accuracy_z_; }
    double get_correction_time() const { return last_correction_time_ms_; }
    bool meets_commercial_standard() const { return last_accuracy_xy_ <= 0.1 && last_accuracy_z_ <= 0.05; }
    
private:
    // ML model integration
    bool load_ml_models();
    std::vector<double> extract_geometry_features(const geometry::Polygons& geometry);
    std::vector<double> extract_material_features(const MaterialProperties& material);
    std::vector<double> run_shrinkage_prediction(const std::vector<double>& features);
    
    // Thermal modeling
    void initialize_thermal_model();
    void update_thermal_state(const std::vector<double>& temperatures);
    geometry::Point3D calculate_thermal_expansion(
        const geometry::Point3D& point,
        double temperature,
        const MaterialProperties& material
    );
    
    // Correction algorithms
    geometry::Point2D apply_contour_correction(
        const geometry::Polygon& contour,
        const geometry::Point3D& correction_vector
    );
    
    double calculate_local_shrinkage_factor(
        const geometry::Point2D& point,
        const geometry::Polygons& geometry,
        const MaterialProperties& material
    );
    
    std::vector<geometry::Point2D> optimize_dimensional_accuracy(
        const geometry::Polygons& geometry,
        const DimensionalCorrection& base_corrections
    );
    
    // Validation and quality assurance
    double calculate_dimensional_error(
        const geometry::Point3D& predicted,
        const geometry::Point3D& actual
    );
    
    bool verify_correction_stability(const DimensionalCorrection& correction);
    void generate_accuracy_report(const DimensionalCorrection& correction);
    
    // Performance tracking
    std::function<void(double)> progress_callback_;
    double last_accuracy_xy_;
    double last_accuracy_z_;
    double last_correction_time_ms_;
    
    // Material database
    std::map<std::string, MaterialProperties> material_database_;
    std::map<std::string, PrinterProfile> printer_profiles_;
    
    // ML model data
    struct MLModelData;
    std::unique_ptr<MLModelData> ml_model_data_;
    
    // Thermal modeling data
    struct ThermalModelData;
    std::unique_ptr<ThermalModelData> thermal_data_;
    
    // Calibration and validation
    std::vector<geometry::Point3D> calibration_history_;
    std::vector<double> accuracy_history_;
};

/**
 * @brief Material database with common 3D printing materials
 */
namespace materials {
    extern const MaterialProperties PLA_STANDARD;
    extern const MaterialProperties ABS_STANDARD;
    extern const MaterialProperties PETG_STANDARD;
    extern const MaterialProperties TPU_FLEXIBLE;
    extern const MaterialProperties WOOD_FILLED;
    extern const MaterialProperties CARBON_FIBER;
    extern const MaterialProperties METAL_FILLED;
}

/**
 * @brief Printer profiles for popular 3D printers
 */
namespace printers {
    extern const PrinterProfile PRUSA_MK3S;
    extern const PrinterProfile ENDER_3_V2;
    extern const PrinterProfile BAMBU_X1C;
    extern const PrinterProfile VORON_24;
}

} // namespace accuracy
} // namespace mako