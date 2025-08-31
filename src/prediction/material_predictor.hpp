#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/config/print_config.hpp"
#include "../ai/learning/neural_network_optimizer.hpp"
#include "../advanced/multi_material/material_optimizer.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <chrono>
#include <functional>

namespace mako {
namespace prediction {

// Environmental and printing conditions
struct PrintingEnvironment {
    double ambient_temperature = 22.0;        // °C
    double ambient_humidity = 45.0;           // % RH
    double air_pressure = 1013.25;           // mbar
    double air_flow_velocity = 0.0;          // m/s
    
    // Printer-specific conditions
    bool has_enclosure = false;
    double enclosure_temperature = 0.0;      // °C if enclosed
    bool has_air_filtration = false;
    double chamber_humidity = 45.0;          // % RH in chamber
    
    // Geographical and temporal factors
    double altitude = 0.0;                   // meters above sea level
    std::string geographic_region = "temperate";
    std::chrono::system_clock::time_point print_time;
    int season = 2;                          // 0=winter, 1=spring, 2=summer, 3=fall
    
    // Power and infrastructure
    double power_stability = 1.0;            // 0-1, 1=stable power
    double vibration_environment = 0.0;      // 0-10, 0=no vibration
    bool has_ups = false;                    // Uninterruptible power supply
};

// Material behavior prediction results
struct MaterialBehaviorPrediction {
    std::string material_name;
    std::string prediction_id;
    std::chrono::system_clock::time_point prediction_timestamp;
    
    // Physical property predictions
    double predicted_layer_adhesion = 0.0;   // 0-1 normalized strength
    double predicted_warping_risk = 0.0;     // 0-1 probability
    double predicted_stringing_tendency = 0.0; // 0-1 tendency
    double predicted_bridging_performance = 0.0; // 0-1 quality
    double predicted_overhang_quality = 0.0; // 0-1 quality for 45° overhang
    
    // Temperature behavior
    double optimal_hotend_temp = 210.0;      // °C predicted optimal
    double optimal_bed_temp = 60.0;          // °C predicted optimal
    double temp_tolerance_range = 10.0;      // ±°C safe range
    double heat_distortion_temp = 60.0;      // °C when distortion begins
    
    // Flow and extrusion predictions
    double optimal_flow_rate = 100.0;        // % of nominal
    double recommended_line_width = 0.4;     // mm
    double min_layer_height = 0.1;           // mm
    double max_layer_height = 0.3;           // mm
    double retraction_distance = 4.0;        // mm
    double retraction_speed = 45.0;          // mm/s
    
    // Speed recommendations
    double max_print_speed = 60.0;           // mm/s safe maximum
    double recommended_travel_speed = 150.0; // mm/s
    double first_layer_speed = 20.0;         // mm/s
    double outer_perimeter_speed = 40.0;     // mm/s
    double infill_speed = 80.0;              // mm/s
    
    // Support material predictions
    double support_adhesion_strength = 0.5;  // 0-1, how well supports stick
    bool requires_interface_layers = false;
    double support_removal_difficulty = 0.3; // 0-1, 0=easy removal
    std::vector<std::string> recommended_support_materials;
    
    // Post-processing predictions
    double surface_finish_quality = 0.8;     // 0-1 predicted finish
    double dimensional_accuracy = 0.95;      // 0-1 predicted accuracy
    bool requires_post_processing = false;
    std::vector<std::string> recommended_post_processing;
    
    // Failure predictions
    double overall_success_probability = 0.9; // 0-1 probability of success
    std::vector<std::string> primary_failure_modes;
    std::unordered_map<std::string, double> failure_probabilities;
    
    // Time and cost predictions
    std::chrono::minutes estimated_print_time{0};
    double estimated_material_usage_g = 0.0;
    double estimated_energy_consumption_kwh = 0.0;
    double estimated_cost_usd = 0.0;
    
    // Environmental sensitivity
    double temperature_sensitivity = 0.5;    // 0-1, sensitivity to temp changes
    double humidity_sensitivity = 0.3;       // 0-1, sensitivity to humidity
    double vibration_sensitivity = 0.2;      // 0-1, sensitivity to vibration
    
    // Quality predictions by print feature
    std::unordered_map<std::string, double> feature_quality_predictions; // feature -> quality
    
    // Confidence metrics
    double prediction_confidence = 0.8;      // 0-1 model confidence
    std::string confidence_explanation;
    std::vector<std::string> uncertainty_factors;
    
    // Recommendations and warnings
    std::vector<std::string> optimization_recommendations;
    std::vector<std::string> critical_warnings;
    std::vector<std::string> environmental_requirements;
    
    // Comparative analysis
    struct AlternativeMaterial {
        std::string material_name;
        double suitability_score = 0.0;       // 0-1 how suitable as alternative
        std::string suitability_reason;
        std::vector<std::string> advantages;
        std::vector<std::string> disadvantages;
    };
    std::vector<AlternativeMaterial> alternative_materials;
};

// Material compatibility and interaction predictions
struct MaterialCompatibilityPrediction {
    std::string primary_material;
    std::string secondary_material;
    std::string interaction_type; // "support", "multi_color", "composite", "dissolvable"
    
    // Compatibility scores
    double thermal_compatibility = 0.0;      // 0-1 temperature compatibility
    double chemical_compatibility = 0.0;     // 0-1 chemical interaction safety
    double mechanical_compatibility = 0.0;   // 0-1 bonding strength
    double processing_compatibility = 0.0;   // 0-1 ease of co-processing
    double overall_compatibility = 0.0;      // 0-1 overall score
    
    // Interface predictions
    double interface_bonding_strength = 0.0; // 0-1 predicted bond strength
    bool requires_bonding_agent = false;
    std::string recommended_bonding_method;
    double interface_failure_risk = 0.0;     // 0-1 risk of delamination
    
    // Processing requirements
    double transition_purge_volume = 15.0;   // mm³ needed to purge
    double transition_time = 30.0;           // seconds for transition
    bool requires_temperature_tower = false;
    bool requires_separate_extruders = false;
    
    // Quality impact
    double dimensional_accuracy_impact = 0.0; // -1 to 1, impact on accuracy
    double surface_quality_impact = 0.0;     // -1 to 1, impact on finish
    double strength_impact = 0.0;            // -1 to 1, impact on part strength
    
    // Recommendations
    std::vector<std::string> processing_recommendations;
    std::vector<std::string> compatibility_warnings;
    std::string optimal_print_sequence;      // Which material to print first
    
    // Success predictions
    double multi_material_success_rate = 0.0; // 0-1 probability of success
    std::vector<std::string> common_failure_modes;
    std::unordered_map<std::string, double> failure_mode_probabilities;
};

// Advanced material prediction engine
class MaterialPredictor {
public:
    struct PredictorConfig {
        // Model configuration
        bool enable_neural_network_prediction = true;
        bool enable_physics_based_models = true;
        bool enable_empirical_databases = true;
        bool enable_environmental_modeling = true;
        
        // Prediction accuracy vs speed tradeoff
        std::string prediction_quality = "balanced"; // "fast", "balanced", "high_accuracy"
        int max_prediction_time_ms = 5000;
        bool cache_predictions = true;
        int cache_size = 1000;
        
        // Training and learning
        bool enable_online_learning = true;
        bool update_models_from_feedback = true;
        double learning_rate = 0.001;
        int min_samples_for_learning = 50;
        
        // Confidence thresholds
        double min_prediction_confidence = 0.6;
        double fallback_to_empirical_threshold = 0.4;
        bool provide_uncertainty_estimates = true;
        
        // Integration settings
        bool integrate_with_material_database = true;
        bool enable_manufacturer_data_integration = true;
        bool enable_community_data_integration = true;
        
        // Environmental modeling
        bool model_seasonal_variations = true;
        bool model_geographic_variations = true;
        bool model_printer_specific_behavior = true;
        
        // Advanced features
        bool enable_molecular_modeling = false;  // Computationally expensive
        bool enable_failure_mode_prediction = true;
        bool enable_optimization_suggestions = true;
        bool enable_alternative_material_suggestions = true;
    };
    
    explicit MaterialPredictor(const PredictorConfig& config = PredictorConfig{});
    ~MaterialPredictor();
    
    // Core prediction methods
    MaterialBehaviorPrediction predict_material_behavior(
        const std::string& material_name,
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const PrintingEnvironment& environment = PrintingEnvironment{}) const;
    
    MaterialCompatibilityPrediction predict_material_compatibility(
        const std::string& primary_material,
        const std::string& secondary_material,
        const std::string& interaction_type = "support") const;
    
    // Batch predictions
    std::vector<MaterialBehaviorPrediction> predict_multiple_materials(
        const std::vector<std::string>& materials,
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const PrintingEnvironment& environment = PrintingEnvironment{}) const;
    
    // Material selection and optimization
    std::vector<std::string> recommend_materials_for_application(
        const geometry::TriangleMesh& mesh,
        const std::string& application_type, // "mechanical", "aesthetic", "prototype", etc.
        const std::vector<std::string>& available_materials = {},
        const PrintingEnvironment& environment = PrintingEnvironment{}) const;
    
    struct MaterialOptimizationResult {
        std::string original_material;
        std::string optimized_material;
        std::unordered_map<std::string, double> optimized_parameters;
        double predicted_improvement = 0.0;     // 0-1 expected improvement
        std::string optimization_focus;         // "strength", "quality", "speed", "cost"
        std::vector<std::string> parameter_changes;
    };
    
    MaterialOptimizationResult optimize_material_parameters(
        const std::string& material_name,
        const geometry::TriangleMesh& mesh,
        const std::string& optimization_target = "balanced") const;
    
    // Environmental impact predictions
    struct EnvironmentalImpactPrediction {
        std::string material_name;
        double carbon_footprint_kg = 0.0;       // kg CO2 equivalent
        double energy_consumption_kwh = 0.0;     // Total energy for print
        bool is_recyclable = true;
        bool is_biodegradable = false;
        int recyclability_cycles = 0;           // How many times recyclable
        
        // End-of-life predictions
        std::chrono::years expected_lifespan{5};
        std::vector<std::string> disposal_methods;
        double disposal_cost_usd = 0.0;
        
        // Sustainability score
        double sustainability_score = 0.0;      // 0-1, higher = more sustainable
        std::vector<std::string> sustainability_factors;
    };
    
    EnvironmentalImpactPrediction predict_environmental_impact(
        const std::string& material_name,
        double material_volume_cm3,
        const PrintingEnvironment& environment = PrintingEnvironment{}) const;
    
    // Failure analysis and prevention
    struct FailureAnalysis {
        std::vector<std::string> predicted_failure_modes;
        std::unordered_map<std::string, double> failure_probabilities;
        std::unordered_map<std::string, std::string> failure_descriptions;
        std::unordered_map<std::string, std::vector<std::string>> prevention_strategies;
        
        // Critical failure points
        std::vector<geometry::Region> high_risk_regions;
        std::vector<int> critical_layers;
        std::vector<std::string> critical_features;
        
        // Mitigation recommendations
        std::vector<std::string> immediate_mitigations;
        std::vector<std::string> design_changes;
        std::vector<std::string> process_adjustments;
        
        // Overall risk assessment
        double overall_failure_risk = 0.0;      // 0-1 probability
        std::string risk_level;                 // "low", "medium", "high", "critical"
        std::string primary_concern;
    };
    
    FailureAnalysis analyze_failure_risks(
        const std::string& material_name,
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const PrintingEnvironment& environment = PrintingEnvironment{}) const;
    
    // Real-time prediction updates
    void update_prediction_with_sensor_data(
        const std::string& prediction_id,
        const std::unordered_map<std::string, double>& sensor_data);
    
    MaterialBehaviorPrediction get_updated_prediction(const std::string& prediction_id) const;
    
    // Model training and improvement
    void train_models_with_data(const std::vector<std::pair<
        MaterialBehaviorPrediction, // Predicted values
        std::unordered_map<std::string, double> // Actual results
    >>& training_data);
    
    void add_user_feedback(
        const std::string& prediction_id,
        const std::unordered_map<std::string, double>& actual_results,
        const std::string& user_notes = "");
    
    // Database and knowledge integration
    void integrate_material_database(
        const std::vector<advanced::multi_material::AdvancedMaterialProperties>& materials);
    
    void load_manufacturer_data(const std::string& manufacturer_data_file);
    void load_community_database(const std::string& community_data_file);
    
    // Advanced modeling features
    struct MolecularAnalysis {
        std::string material_composition;
        std::vector<std::string> polymer_chains;
        std::unordered_map<std::string, double> molecular_properties;
        
        // Thermal behavior at molecular level
        double glass_transition_prediction = 0.0;
        double crystallization_tendency = 0.0;
        double thermal_degradation_temp = 0.0;
        
        // Mechanical properties from molecular structure
        double predicted_tensile_strength = 0.0;
        double predicted_flexibility = 0.0;
        double predicted_impact_resistance = 0.0;
        
        // Chemical interactions
        std::vector<std::string> reactive_groups;
        std::vector<std::string> incompatible_chemicals;
        double oxidation_resistance = 0.0;
        double uv_resistance = 0.0;
    };
    
    MolecularAnalysis perform_molecular_analysis(const std::string& material_name) const;
    
    // Comparative analysis
    struct MaterialComparison {
        std::vector<std::string> materials;
        std::string comparison_criteria;         // "strength", "printability", "cost", etc.
        
        std::unordered_map<std::string, std::unordered_map<std::string, double>> scores;
        std::vector<std::string> ranking;       // Materials ranked by criteria
        
        struct ComparisonInsight {
            std::string material_name;
            std::vector<std::string> advantages;
            std::vector<std::string> disadvantages;
            std::string best_use_case;
            double overall_score = 0.0;
        };
        
        std::vector<ComparisonInsight> detailed_comparison;
        std::string recommendation_summary;
    };
    
    MaterialComparison compare_materials(
        const std::vector<std::string>& materials,
        const geometry::TriangleMesh& mesh,
        const std::string& comparison_criteria = "overall",
        const PrintingEnvironment& environment = PrintingEnvironment{}) const;
    
    // Predictive maintenance and material tracking
    struct MaterialAging {
        std::string material_name;
        std::chrono::system_clock::time_point storage_start;
        
        // Storage conditions impact
        double humidity_exposure = 45.0;        // Average % RH
        double temperature_exposure = 22.0;     // Average °C
        double light_exposure = 0.5;            // 0-1 scale
        double oxidation_level = 0.0;           // 0-1 degradation
        
        // Predicted property changes
        double strength_degradation = 0.0;      // 0-1 loss of strength
        double printability_degradation = 0.0;  // 0-1 loss of printability
        double color_change = 0.0;              // 0-1 color shift
        double brittleness_increase = 0.0;      // 0-1 increased brittleness
        
        // Remaining usability
        std::chrono::days estimated_remaining_life{365};
        double usability_score = 1.0;           // 0-1 current usability
        std::vector<std::string> storage_recommendations;
        bool requires_drying = false;
        double recommended_drying_temp = 60.0;  // °C
        std::chrono::hours recommended_drying_time{8};
    };
    
    MaterialAging predict_material_aging(
        const std::string& material_name,
        const std::chrono::system_clock::time_point& storage_start,
        const std::unordered_map<std::string, double>& storage_conditions) const;
    
    // Statistical analysis and reporting
    struct PredictionAccuracyReport {
        int total_predictions = 0;
        int accurate_predictions = 0;           // Within tolerance
        double average_error = 0.0;             // Average prediction error
        double accuracy_rate = 0.0;             // 0-1 accuracy rate
        
        // Accuracy by prediction type
        std::unordered_map<std::string, double> accuracy_by_category;
        std::unordered_map<std::string, double> error_by_category;
        
        // Model performance
        std::string best_performing_model;
        std::string worst_performing_model;
        std::unordered_map<std::string, double> model_accuracies;
        
        // Improvement recommendations
        std::vector<std::string> model_improvement_suggestions;
        std::vector<std::string> data_collection_needs;
        std::string overall_assessment;
    };
    
    PredictionAccuracyReport generate_accuracy_report(
        const std::chrono::system_clock::time_point& start_date = {},
        const std::chrono::system_clock::time_point& end_date = {}) const;
    
    // Configuration and utilities
    void update_config(const PredictorConfig& new_config);
    PredictorConfig get_config() const { return config_; }
    
    void save_models(const std::string& directory) const;
    void load_models(const std::string& directory);
    
    void clear_prediction_cache();
    int get_cache_size() const;
    
    // Integration with other systems
    void integrate_neural_optimizer(std::shared_ptr<ai::learning::NeuralNetworkOptimizer> optimizer);
    void integrate_material_optimizer(std::shared_ptr<advanced::multi_material::MultiMaterialOptimizer> optimizer);
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    PredictorConfig config_;
    
    // Prediction models
    std::shared_ptr<ai::learning::NeuralNetworkOptimizer> neural_optimizer_;
    std::shared_ptr<advanced::multi_material::MultiMaterialOptimizer> material_optimizer_;
    
    // Knowledge bases
    std::unordered_map<std::string, advanced::multi_material::AdvancedMaterialProperties> material_database_;
    std::unordered_map<std::string, MaterialBehaviorPrediction> prediction_cache_;
    
    // Learning and feedback
    std::vector<std::pair<MaterialBehaviorPrediction, std::unordered_map<std::string, double>>> training_history_;
    
    // Internal prediction methods
    MaterialBehaviorPrediction physics_based_prediction(
        const std::string& material_name,
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const PrintingEnvironment& environment) const;
    
    MaterialBehaviorPrediction neural_network_prediction(
        const std::string& material_name,
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const PrintingEnvironment& environment) const;
    
    MaterialBehaviorPrediction empirical_database_prediction(
        const std::string& material_name,
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const PrintingEnvironment& environment) const;
    
    MaterialBehaviorPrediction ensemble_prediction(
        const std::vector<MaterialBehaviorPrediction>& individual_predictions) const;
    
    double calculate_environmental_impact_factor(
        const std::string& material_name,
        const PrintingEnvironment& environment) const;
    
    std::vector<std::string> analyze_geometric_features(const geometry::TriangleMesh& mesh) const;
    
    double predict_failure_probability(
        const std::string& material_name,
        const std::vector<std::string>& geometric_features,
        const core::MakoSlicingConfig& config) const;
    
    std::string generate_prediction_id() const;
    void cache_prediction(const MaterialBehaviorPrediction& prediction);
    MaterialBehaviorPrediction get_cached_prediction(const std::string& cache_key) const;
};

// Utility functions for material prediction
namespace material_prediction_utils {
    // Feature extraction from geometry
    std::vector<std::string> extract_critical_features(const geometry::TriangleMesh& mesh);
    double calculate_overhang_percentage(const geometry::TriangleMesh& mesh, double threshold_angle = 45.0);
    double calculate_bridge_span_stats(const geometry::TriangleMesh& mesh);
    double calculate_thin_wall_percentage(const geometry::TriangleMesh& mesh, double min_thickness = 0.8);
    
    // Environmental corrections
    double apply_humidity_correction(double base_value, double humidity, const std::string& property);
    double apply_temperature_correction(double base_value, double temperature, const std::string& property);
    double apply_altitude_correction(double base_value, double altitude, const std::string& property);
    
    // Uncertainty quantification
    double calculate_prediction_uncertainty(
        const std::vector<double>& model_predictions,
        const std::vector<double>& model_confidences);
    
    std::string categorize_uncertainty_level(double uncertainty_value);
    
    // Material property interpolation
    double interpolate_material_property(
        const std::string& property,
        const std::string& base_material,
        const std::string& target_material,
        double blend_ratio);
    
    // Prediction validation
    bool validate_prediction_consistency(const MaterialBehaviorPrediction& prediction);
    std::vector<std::string> identify_prediction_anomalies(const MaterialBehaviorPrediction& prediction);
    
    // Data preprocessing for ML models
    std::vector<double> encode_geometric_features(const geometry::TriangleMesh& mesh);
    std::vector<double> encode_material_properties(const std::string& material_name);
    std::vector<double> encode_printing_parameters(const core::MakoSlicingConfig& config);
    std::vector<double> encode_environmental_conditions(const PrintingEnvironment& environment);
    
    // Post-processing and interpretation
    MaterialBehaviorPrediction apply_safety_margins(const MaterialBehaviorPrediction& prediction, double safety_factor = 1.2);
    std::vector<std::string> generate_optimization_recommendations(const MaterialBehaviorPrediction& prediction);
    std::string generate_prediction_explanation(const MaterialBehaviorPrediction& prediction);
}

} // namespace prediction
} // namespace mako