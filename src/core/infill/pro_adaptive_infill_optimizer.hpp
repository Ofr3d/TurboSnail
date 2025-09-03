/**
 * @file pro_adaptive_infill_optimizer.hpp
 * @brief PRO-TIER: Structure-Aware Adaptive Infill with Embree Ray-casting and ML Prediction
 * 
 * This is a Pro-tier feature that provides:
 * - Advanced structural analysis using Embree ray-casting
 * - ML-based stress prediction for weak zone identification
 * - Real-time finite element analysis during slicing
 * - Sparse connectivity algorithms for optimal strength-to-weight ratio
 * 
 * Business Target: 10-20% material savings compared to uniform infill while
 * maintaining or improving mechanical performance under typical loads.
 * 
 * Technical Implementation:
 * - Fast approximate structural analysis (simplified FEA) during slicing
 * - Stress maps defining reinforcement zones with variable infill patterns
 * - ML models trained on print failure data for improved weak zone prediction
 * - Sparse infill generation with controlled connectivity for strength
 * 
 * Performance Requirements:
 * - Stress prediction runtime <5 seconds for interactive slicing
 * - Mechanical performance validated through standardized load tests
 * - Failure prediction accuracy >90% for structural weak points
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../slicing/adaptive_infill.hpp"
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace infill {

/**
 * @brief Pro-tier stress analysis result with ML predictions
 */
struct ProStressAnalysis {
    // Stress field data
    std::vector<std::vector<double>> stress_field;        // 2D stress magnitude field
    std::vector<std::vector<double>> principal_stress;    // Principal stress directions
    std::vector<geometry::Point2D> critical_points;      // High-stress concentration points
    
    // Load path analysis
    std::vector<std::vector<geometry::Point2D>> load_paths;  // Primary load transmission paths
    std::vector<double> path_criticality;                    // Criticality score for each path
    
    // ML predictions
    double failure_risk_score;                            // Overall failure probability (0-1)
    std::vector<geometry::Point2D> predicted_failure_zones; // ML-predicted failure locations
    std::vector<double> confidence_scores;                // Prediction confidence levels
    
    // Performance metrics
    double analysis_time_ms;                              // Processing time
    int ray_cast_operations;                              // Number of Embree ray casts performed
    double structural_efficiency;                         // Strength-to-weight ratio estimate
};

/**
 * @brief Pro-tier material optimization result
 */
struct ProMaterialOptimization {
    // Material distribution
    std::vector<std::vector<double>> density_field;      // Variable density distribution
    std::vector<geometry::Polygon> reinforcement_zones;  // Areas requiring extra material
    std::vector<geometry::Polygon> sparse_zones;         // Areas that can use less material
    
    // Connectivity analysis
    std::vector<std::vector<geometry::Point2D>> connectivity_paths; // Critical connection paths
    std::vector<double> connection_strength;             // Required connection strength
    
    // Business metrics
    double material_savings_percentage;                  // Material reduction vs uniform infill
    double estimated_strength_retention;                // Mechanical strength retention (%)
    double time_to_failure_improvement;                  // Estimated fatigue life improvement
    
    // Quality assurance
    bool meets_safety_margin;                            // Passes safety factor requirements
    double minimum_wall_thickness;                       // Thinnest allowable section
    std::vector<std::string> optimization_warnings;     // Any concerns or limitations
};

/**
 * @brief Advanced Pro-tier infill optimization parameters
 */
struct ProAdaptiveInfillParams {
    // Structural analysis settings
    double safety_factor = 2.0;                         // Safety margin for stress calculations
    double max_stress_threshold = 50.0;                 // Maximum allowable stress (MPa)
    double min_wall_thickness = 0.8;                    // Minimum wall thickness (mm)
    
    // ML model parameters
    std::string ml_model_path = "models/stress_predictor.bin";  // Path to trained model
    double confidence_threshold = 0.8;                  // Minimum confidence for ML predictions
    bool enable_online_learning = false;                // Update model with new data
    
    // Embree ray-casting settings
    int ray_density = 1024;                             // Rays per unit area for analysis
    double ray_max_distance = 50.0;                     // Maximum ray travel distance (mm)
    bool enable_parallel_raycast = true;                // Use multi-threading for rays
    
    // Material optimization targets
    double target_material_savings = 15.0;              // Target material reduction (%)
    double min_strength_retention = 95.0;               // Minimum strength retention (%)
    
    // Performance constraints
    double max_analysis_time_ms = 5000.0;               // Maximum processing time
    int max_iterations = 10;                            // Maximum optimization iterations
};

/**
 * @brief PRO-TIER: Advanced Structure-Aware Adaptive Infill Optimizer
 * 
 * This class provides sophisticated infill optimization using:
 * 1. Embree ray-casting for fast structural analysis
 * 2. Machine learning for stress prediction and failure zone identification
 * 3. Real-time finite element analysis during slicing
 * 4. Advanced sparse connectivity algorithms
 */
class ProAdaptiveInfillOptimizer {
public:
    ProAdaptiveInfillOptimizer();
    ~ProAdaptiveInfillOptimizer();
    
    /**
     * @brief Main Pro-tier infill optimization function
     * 
     * Performs comprehensive structural analysis and material optimization
     * to achieve 10-20% material savings while maintaining mechanical performance.
     * 
     * @param layer_geometry Layer geometry for analysis
     * @param mechanical_loads Expected load conditions
     * @param params Pro-tier optimization parameters
     * @return Complete optimization result with material savings and performance data
     */
    ProMaterialOptimization optimize_infill_structure(
        const geometry::Polygons& layer_geometry,
        const std::vector<geometry::Point3D>& mechanical_loads,
        const ProAdaptiveInfillParams& params = ProAdaptiveInfillParams{}
    );
    
    /**
     * @brief Advanced structural analysis using Embree ray-casting
     * 
     * Performs fast structural analysis by casting rays through the geometry
     * to identify load paths, stress concentrations, and critical zones.
     * 
     * @param geometry Input layer geometry
     * @param loads Applied mechanical loads
     * @param params Analysis parameters
     * @return Comprehensive stress analysis results
     */
    ProStressAnalysis analyze_structure_with_embree(
        const geometry::Polygons& geometry,
        const std::vector<geometry::Point3D>& loads,
        const ProAdaptiveInfillParams& params
    );
    
    /**
     * @brief ML-based stress prediction and failure zone identification
     * 
     * Uses trained machine learning models to predict stress distributions
     * and identify potential failure zones based on geometry and load conditions.
     * 
     * @param geometry Input geometry
     * @param loads Applied loads
     * @param params ML parameters
     * @return ML-enhanced stress analysis
     */
    ProStressAnalysis predict_stress_with_ml(
        const geometry::Polygons& geometry,
        const std::vector<geometry::Point3D>& loads,
        const ProAdaptiveInfillParams& params
    );
    
    /**
     * @brief Generate optimal material distribution
     * 
     * Creates variable-density infill distribution based on structural analysis,
     * optimizing for material savings while maintaining required strength.
     * 
     * @param stress_analysis Results from structural analysis
     * @param params Optimization parameters
     * @return Optimized material distribution
     */
    ProMaterialOptimization generate_optimal_material_distribution(
        const ProStressAnalysis& stress_analysis,
        const ProAdaptiveInfillParams& params
    );
    
    /**
     * @brief Real-time simplified finite element analysis
     * 
     * Performs fast FEA during slicing to validate structural integrity
     * and optimize material placement.
     * 
     * @param geometry Input geometry
     * @param loads Applied loads
     * @param material_distribution Current material distribution
     * @param params Analysis parameters
     * @return FEA validation results
     */
    bool validate_structure_with_fea(
        const geometry::Polygons& geometry,
        const std::vector<geometry::Point3D>& loads,
        const ProMaterialOptimization& material_distribution,
        const ProAdaptiveInfillParams& params
    );
    
    /**
     * @brief Generate sparse connectivity for optimal strength
     * 
     * Creates connectivity paths between critical structural elements
     * to maintain strength while minimizing material usage.
     * 
     * @param critical_zones High-stress areas requiring connection
     * @param params Connectivity parameters
     * @return Sparse connectivity paths
     */
    std::vector<std::vector<geometry::Point2D>> generate_sparse_connectivity(
        const std::vector<geometry::Point2D>& critical_zones,
        const ProAdaptiveInfillParams& params
    );
    
    // Performance monitoring and validation
    void set_progress_callback(std::function<void(double)> callback) { progress_callback_ = callback; }
    void enable_performance_monitoring(bool enable) { monitor_performance_ = enable; }
    
    // Business metrics
    double get_last_material_savings() const { return last_material_savings_; }
    double get_last_strength_retention() const { return last_strength_retention_; }
    double get_last_analysis_time() const { return last_analysis_time_ms_; }
    
private:
    // Embree ray-casting implementation
    void initialize_embree_scene();
    void cleanup_embree_scene();
    std::vector<geometry::Point2D> cast_structural_rays(
        const geometry::Polygons& geometry,
        const geometry::Point2D& origin,
        int ray_count
    );
    
    // ML model integration
    bool load_ml_model(const std::string& model_path);
    std::vector<double> predict_stress_field(
        const geometry::Polygons& geometry,
        const std::vector<geometry::Point3D>& loads
    );
    
    // FEA implementation
    void setup_fea_mesh(const geometry::Polygons& geometry);
    std::vector<std::vector<double>> calculate_stress_distribution(
        const std::vector<geometry::Point3D>& loads
    );
    
    // Material optimization algorithms
    geometry::Polygon optimize_infill_density(
        const geometry::Polygon& region,
        double target_density,
        const ProStressAnalysis& stress_analysis
    );
    
    // Performance monitoring
    std::function<void(double)> progress_callback_;
    bool monitor_performance_;
    double last_material_savings_;
    double last_strength_retention_;
    double last_analysis_time_ms_;
    
    // Embree integration (forward declarations)
    struct EmbreeData;
    std::unique_ptr<EmbreeData> embree_data_;
    
    // ML model data
    struct MLModelData;
    std::unique_ptr<MLModelData> ml_model_data_;
    
    // FEA solver data
    struct FEAData;
    std::unique_ptr<FEAData> fea_data_;
    
    // Additional helper functions
    std::vector<double> extract_geometric_features(const geometry::Polygons& geometry);
    std::vector<double> extract_load_features(const std::vector<geometry::Point3D>& loads);
    std::vector<double> run_ml_inference(const std::vector<double>& input);
    
    double calculate_local_stress(
        const geometry::Point2D& point,
        const std::vector<geometry::Point2D>& ray_intersections,
        const std::vector<geometry::Point3D>& loads
    );
    
    double calculate_principal_stress_angle(
        const geometry::Point2D& point,
        const std::vector<geometry::Point3D>& loads
    );
    
    std::vector<std::vector<geometry::Point2D>> detect_load_paths_from_stress_field(
        const std::vector<std::vector<double>>& stress_field,
        double min_x, double min_y, double width, double height
    );
    
    double calculate_path_criticality(
        const std::vector<geometry::Point2D>& path,
        const std::vector<std::vector<double>>& stress_field
    );
    
    geometry::Point2D find_ray_intersection(
        const geometry::Point2D& origin,
        const geometry::Vector2D& direction,
        const geometry::Polygons& geometry
    );
    
    geometry::Point2D calculate_line_intersection(
        const geometry::Point2D& p1, const geometry::Point2D& p2,
        const geometry::Point2D& p3, const geometry::Point2D& p4
    );
    
    double calculate_critical_zone_coverage(
        const std::vector<geometry::Point2D>& critical_points,
        const std::vector<std::vector<double>>& density_field
    );
    
    void identify_material_zones(
        ProMaterialOptimization& optimization,
        const ProStressAnalysis& stress_analysis
    );
    
    // Utility functions for geometric calculations
    double calculate_polygon_area(const geometry::Polygon& polygon);
    double calculate_polygon_perimeter(const geometry::Polygon& polygon);
    geometry::Point2D calculate_centroid(const geometry::Polygons& geometry);
};

} // namespace infill
} // namespace turbo_snail