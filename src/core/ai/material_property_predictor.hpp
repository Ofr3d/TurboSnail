#pragma once
#include "neural_physics_trainer.hpp"
#include "../../algorithms/width_distribution/physics_validator.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <future>
#include <chrono>

namespace mako::core::ai {

// AI-driven material property prediction and characterization system
class MaterialPropertyPredictor {
public:
    // Comprehensive material property definition
    struct ComprehensiveMaterialProperties {
        // Basic thermal properties
        float glass_transition_temperature = 60.0f;     // °C
        float melting_temperature = 175.0f;             // °C
        float thermal_conductivity = 0.13f;             // W/mK
        float specific_heat_capacity = 1800.0f;         // J/kgK
        float thermal_expansion_coefficient = 68e-6f;   // 1/K
        float thermal_diffusivity = 0.096e-6f;          // m²/s
        
        // Mechanical properties
        float youngs_modulus = 3500.0f;                 // MPa
        float yield_strength = 60.0f;                   // MPa
        float ultimate_tensile_strength = 65.0f;        // MPa
        float elongation_at_break = 6.0f;               // %
        float flexural_strength = 80.0f;                // MPa
        float impact_strength = 16.0f;                  // kJ/m²
        float hardness_shore_d = 75.0f;                 // Shore D
        float fatigue_strength = 30.0f;                 // MPa
        
        // Rheological properties (flow behavior)
        float melt_flow_index = 6.0f;                   // g/10min
        float viscosity_at_print_temp = 1200.0f;        // Pa·s
        float shear_thinning_index = 0.8f;              // n in power law
        float die_swell_ratio = 1.15f;                  // Diameter expansion after extrusion
        float melt_strength = 2.5f;                     // cN
        
        // Printing-specific properties
        float optimal_nozzle_temperature_min = 190.0f;  // °C
        float optimal_nozzle_temperature_max = 220.0f;  // °C
        float optimal_bed_temperature = 60.0f;          // °C
        float recommended_print_speed_min = 30.0f;      // mm/s
        float recommended_print_speed_max = 80.0f;      // mm/s
        float layer_adhesion_strength = 0.85f;          // Relative strength (0-1)
        float bed_adhesion_coefficient = 0.9f;          // Adhesion quality (0-1)
        float support_adhesion_strength = 0.7f;         // Support removal ease (0-1)
        
        // Environmental sensitivity
        float moisture_absorption_rate = 0.2f;          // %/day in 50% RH
        float humidity_print_threshold = 70.0f;         // Max RH for good prints (%)
        float ambient_temperature_sensitivity = 0.1f;   // Quality loss per °C deviation
        float uv_resistance_rating = 3.0f;              // 1=poor, 5=excellent
        float chemical_resistance_rating = 3.5f;        // 1=poor, 5=excellent
        
        // Quality indicators
        float surface_finish_quality = 0.8f;           // Ra improvement factor (0-1)
        float dimensional_accuracy_factor = 0.95f;     // Typical accuracy achievement (0-1)
        float warping_tendency = 0.3f;                 // Warping likelihood (0=none, 1=severe)
        float stringing_tendency = 0.2f;               // Stringing likelihood (0=none, 1=severe)
        float bridging_capability = 0.7f;              // Bridging success rate (0-1)
        
        // Advanced properties
        float crystallinity_degree = 0.0f;             // % for semi-crystalline polymers
        float orientation_factor = 0.0f;               // Polymer chain alignment (0-1)
        float molecular_weight = 100000.0f;            // g/mol
        float polydispersity_index = 2.0f;             // Mw/Mn
        std::vector<float> rheological_curve;          // Viscosity vs shear rate
        std::vector<float> thermal_profile;            // Properties vs temperature
        
        // Metadata
        std::string material_name = "Unknown";
        std::string material_brand = "Generic";
        std::string material_grade = "Standard";
        std::string color = "Natural";
        std::chrono::time_point<std::chrono::system_clock> last_updated;
        float prediction_confidence = 0.0f;            // AI prediction confidence (0-1)
        std::vector<std::string> uncertainty_factors;   // Sources of prediction uncertainty
    };
    
    // Input data for material characterization
    struct MaterialCharacterizationInput {
        // Basic material identification
        std::string material_type = "Unknown";          // PLA, ABS, PETG, etc.
        std::string brand_name = "Unknown";
        std::string specific_grade = "Unknown";
        std::string color = "Natural";
        std::string lot_number = "";
        
        // Available test data (if any)
        std::optional<float> measured_glass_transition_temp;
        std::optional<float> measured_melting_temp;
        std::optional<float> measured_melt_flow_index;
        std::optional<float> measured_tensile_strength;
        std::optional<std::vector<float>> dsc_curve;    // Differential scanning calorimetry
        std::optional<std::vector<float>> tga_curve;    // Thermogravimetric analysis
        std::optional<std::vector<float>> ftir_spectrum; // Fourier-transform infrared
        
        // Print-based characterization data
        std::vector<PrintCharacterizationTest> print_tests;
        
        // Environmental storage conditions
        float storage_temperature = 20.0f;             // °C
        float storage_humidity = 50.0f;                // %
        int storage_days_since_opening = 0;
        bool vacuum_sealed = false;
        
        // User observations
        std::vector<std::string> user_notes;
        std::vector<std::pair<std::string, float>> subjective_ratings; // "ease_of_use" -> 4.2
    };
    
    // Print-based material testing results
    struct PrintCharacterizationTest {
        // Test conditions
        algorithms::PrintingConditions print_conditions;
        std::string test_geometry_type = "calibration_cube"; // standard test geometries
        
        // Measured results
        bool print_successful = true;
        float dimensional_accuracy_x = 1.0f;           // Measured/intended ratio
        float dimensional_accuracy_y = 1.0f;
        float dimensional_accuracy_z = 1.0f;
        float surface_roughness_ra = 12.5f;            // μm
        float warping_measurement = 0.0f;              // mm max deviation
        float stringing_length = 0.0f;                 // mm
        float bridging_success_rate = 1.0f;            // 0-1
        float overhang_quality_45deg = 1.0f;           // Quality score 0-1
        
        // Failure modes observed
        std::vector<algorithms::FailureMode> observed_failures;
        std::vector<std::string> failure_descriptions;
        
        // Thermal measurements during printing
        std::vector<float> nozzle_temperature_log;
        std::vector<float> bed_temperature_log;
        std::vector<float> ambient_temperature_log;
        
        std::chrono::time_point<std::chrono::system_clock> test_timestamp;
    };
    
    // AI model configuration for material property prediction
    struct MaterialAIConfig {
        // Model architecture selection
        enum ModelType {
            PHYSICS_INFORMED_NEURAL_NET,    // Physics constraints embedded
            TRANSFORMER_WITH_ATTENTION,     // For sequence data (thermal curves)
            GRAPH_CONVOLUTIONAL_NETWORK,    // For molecular structure
            ENSEMBLE_MULTI_MODEL,           // Combination of multiple models
            BAYESIAN_NEURAL_NETWORK         // Uncertainty quantification
        };
        
        ModelType primary_model = ENSEMBLE_MULTI_MODEL;
        
        // Training configuration
        int max_training_epochs = 2000;
        float learning_rate = 0.0005f;
        int batch_size = 128;
        float validation_split = 0.15f;
        
        // Uncertainty quantification
        bool enable_uncertainty_estimation = true;
        int num_ensemble_models = 5;            // For ensemble uncertainty
        int num_monte_carlo_samples = 100;      // For MC dropout
        
        // Physics constraints
        bool enforce_thermodynamic_consistency = true;
        bool enforce_mechanical_property_bounds = true;
        bool use_polymer_physics_priors = true;
        
        // Active learning
        bool enable_active_learning = true;     // Request targeted experiments
        float uncertainty_threshold = 0.3f;    // Threshold for requesting more data
        
        std::string model_save_path = "./material_ai_models/";
    };

public:
    explicit MaterialPropertyPredictor(const MaterialAIConfig& config = {});
    ~MaterialPropertyPredictor();
    
    // Core prediction functionality
    std::future<ComprehensiveMaterialProperties> predict_material_properties(
        const MaterialCharacterizationInput& input
    );
    
    std::vector<ComprehensiveMaterialProperties> predict_batch(
        const std::vector<MaterialCharacterizationInput>& inputs
    );
    
    // Material database and learning
    void add_material_to_database(
        const ComprehensiveMaterialProperties& properties,
        const MaterialCharacterizationInput& source_data
    );
    
    void update_material_from_print_results(
        const std::string& material_id,
        const PrintCharacterizationTest& test_result
    );
    
    // Advanced characterization methods
    struct OptimalPrintingParameters {
        algorithms::PrintingConditions recommended_settings;
        std::vector<algorithms::PrintingConditions> alternative_settings;
        float expected_success_rate = 0.0f;
        float expected_quality_score = 0.0f;
        std::vector<std::string> optimization_reasoning;
        
        // Parameter sensitivity analysis
        std::unordered_map<std::string, float> parameter_sensitivity;
        std::unordered_map<std::string, std::pair<float, float>> safe_parameter_ranges;
    };
    
    OptimalPrintingParameters predict_optimal_printing_parameters(
        const ComprehensiveMaterialProperties& material,
        const algorithms::PhysicsFailurePredictor::PrintGeometry& geometry,
        const std::vector<float>& user_priorities = {0.4f, 0.3f, 0.2f, 0.1f} // quality, speed, cost, ease
    );
    
    // Material compatibility and mixing analysis
    struct MaterialCompatibility {
        float adhesion_compatibility = 0.0f;        // How well materials bond (0-1)
        float thermal_compatibility = 0.0f;         // Temperature range overlap (0-1)
        float chemical_compatibility = 0.0f;        // Chemical interaction safety (0-1)
        float processing_compatibility = 0.0f;      // Similar printing requirements (0-1)
        
        std::vector<std::string> compatibility_warnings;
        std::vector<std::string> recommended_interface_techniques;
        algorithms::PrintingConditions suggested_transition_settings;
    };
    
    MaterialCompatibility analyze_multi_material_compatibility(
        const std::vector<ComprehensiveMaterialProperties>& materials
    );
    
    // Quality prediction for specific print scenarios
    struct QualityPrediction {
        float overall_quality_score = 0.0f;        // 0-1 overall quality
        float dimensional_accuracy_score = 0.0f;   // Expected accuracy achievement
        float surface_finish_score = 0.0f;         // Expected surface quality
        float mechanical_property_retention = 0.0f; // Strength vs bulk material
        
        // Specific quality metrics
        float expected_ra_surface_roughness = 12.5f; // μm
        float expected_dimensional_tolerance = 0.1f;  // mm
        float expected_layer_adhesion_strength = 0.8f; // Relative to bulk (0-1)
        
        std::vector<algorithms::FailureMode> likely_failure_modes;
        std::vector<float> failure_mode_probabilities;
        std::vector<std::string> quality_improvement_recommendations;
    };
    
    QualityPrediction predict_print_quality(
        const ComprehensiveMaterialProperties& material,
        const algorithms::PrintingConditions& conditions,
        const algorithms::PhysicsFailurePredictor::PrintGeometry& geometry
    );
    
    // Experimental design for material characterization
    struct RecommendedExperiment {
        std::string experiment_type;                 // "temperature_tower", "flow_calibration", etc.
        std::string test_geometry;                   // STL file or standard geometry
        std::vector<algorithms::PrintingConditions> test_conditions;
        std::vector<std::string> measurements_needed;
        float expected_information_gain = 0.0f;     // How much this will improve predictions
        int estimated_time_minutes = 0;
        float estimated_material_cost = 0.0f;
    };
    
    std::vector<RecommendedExperiment> recommend_characterization_experiments(
        const MaterialCharacterizationInput& partial_input,
        int max_experiments = 5,
        int max_total_time_minutes = 480 // 8 hours
    );
    
    // Material property interpolation and extrapolation
    ComprehensiveMaterialProperties interpolate_material_blend(
        const ComprehensiveMaterialProperties& material1,
        const ComprehensiveMaterialProperties& material2,
        float blend_ratio_1_to_2 = 0.5f // 0=pure material1, 1=pure material2
    );
    
    ComprehensiveMaterialProperties extrapolate_temperature_effects(
        const ComprehensiveMaterialProperties& base_material,
        float new_ambient_temperature
    );
    
    // Material aging and degradation prediction
    struct MaterialDegradation {
        float property_retention_factor = 1.0f;     // Multiplier for key properties (0-1)
        float print_quality_degradation = 0.0f;     // Expected quality loss (0-1)
        std::vector<std::string> degradation_mechanisms;
        std::vector<std::string> mitigation_strategies;
        int estimated_shelf_life_days = 365;
        
        // Time-dependent property changes
        std::function<float(int)> strength_vs_age_days;
        std::function<float(int)> flexibility_vs_age_days;
    };
    
    MaterialDegradation predict_material_aging(
        const ComprehensiveMaterialProperties& material,
        const std::vector<float>& storage_conditions, // temp, humidity, UV exposure
        int prediction_horizon_days = 365
    );
    
    // Database and knowledge management
    std::vector<std::string> list_available_materials() const;
    ComprehensiveMaterialProperties lookup_material_by_name(const std::string& name) const;
    std::vector<ComprehensiveMaterialProperties> search_similar_materials(
        const ComprehensiveMaterialProperties& target_properties,
        float similarity_threshold = 0.8f
    ) const;
    
    void export_material_database(const std::string& filepath) const;
    void import_material_database(const std::string& filepath);
    void sync_with_online_database(const std::string& api_endpoint = "");
    
    // Model training and improvement
    struct TrainingMetrics {
        float prediction_accuracy = 0.0f;           // R² for continuous properties
        float classification_accuracy = 0.0f;       // For categorical properties
        float uncertainty_calibration = 0.0f;       // How well uncertainty matches actual error
        int num_training_samples = 0;
        std::vector<float> property_prediction_errors; // MAE for each property
        bool model_converged = false;
        uint64_t training_time_ms = 0;
    };
    
    std::future<TrainingMetrics> retrain_model_async();
    void add_expert_knowledge_constraints(
        const std::unordered_map<std::string, std::pair<float, float>>& property_bounds
    );
    
    // Real-time adaptation and personalization
    void personalize_for_user_printer(
        const std::string& printer_model,
        const std::vector<PrintCharacterizationTest>& user_print_history
    );
    
    void adapt_to_local_conditions(
        float typical_ambient_temperature,
        float typical_humidity,
        float altitude_meters = 0.0f
    );
    
    // Uncertainty and confidence analysis
    struct PredictionUncertainty {
        std::unordered_map<std::string, float> property_uncertainties; // Standard deviation for each property
        std::unordered_map<std::string, std::pair<float, float>> confidence_intervals_95; // 95% CI
        float overall_confidence = 0.0f;           // Overall prediction confidence (0-1)
        std::vector<std::string> high_uncertainty_properties;
        std::vector<std::string> uncertainty_sources;
    };
    
    PredictionUncertainty assess_prediction_uncertainty(
        const MaterialCharacterizationInput& input,
        const ComprehensiveMaterialProperties& prediction
    ) const;

private:
    MaterialAIConfig m_config;
    
    // Material database
    std::unordered_map<std::string, ComprehensiveMaterialProperties> m_material_database;
    std::unordered_map<std::string, std::vector<PrintCharacterizationTest>> m_test_history;
    mutable std::shared_mutex m_database_mutex;
    
    // AI models (type-erased implementations)
    std::unique_ptr<void> m_primary_model;
    std::vector<std::unique_ptr<void>> m_ensemble_models;
    std::unique_ptr<void> m_uncertainty_model;
    
    // Feature engineering and preprocessing
    std::vector<float> extract_material_features(
        const MaterialCharacterizationInput& input
    ) const;
    
    std::vector<float> extract_spectroscopic_features(
        const std::vector<float>& spectrum,
        const std::string& spectrum_type
    ) const;
    
    std::vector<float> extract_thermal_curve_features(
        const std::vector<float>& curve
    ) const;
    
    // Physics-based constraints and priors
    bool validate_property_consistency(
        const ComprehensiveMaterialProperties& properties
    ) const;
    
    ComprehensiveMaterialProperties apply_physics_constraints(
        const ComprehensiveMaterialProperties& raw_prediction
    ) const;
    
    // Active learning and experiment design
    float calculate_information_gain(
        const RecommendedExperiment& experiment,
        const MaterialCharacterizationInput& current_input
    ) const;
    
    std::vector<RecommendedExperiment> generate_experiment_candidates(
        const MaterialCharacterizationInput& input
    ) const;
    
    // Similarity and clustering
    float calculate_material_similarity(
        const ComprehensiveMaterialProperties& mat1,
        const ComprehensiveMaterialProperties& mat2
    ) const;
    
    std::vector<std::string> find_material_clusters() const;
    
    // Model management
    void initialize_models();
    void save_models(const std::string& directory) const;
    void load_models(const std::string& directory);
    
    // Performance optimization
    void optimize_inference_performance();
    void cache_frequent_predictions();
    
    // Prediction cache
    struct PredictionCacheEntry {
        MaterialCharacterizationInput input;
        ComprehensiveMaterialProperties prediction;
        std::chrono::time_point<std::chrono::system_clock> timestamp;
        size_t access_count = 0;
    };
    
    mutable std::unordered_map<size_t, PredictionCacheEntry> m_prediction_cache;
    mutable std::mutex m_cache_mutex;
    size_t calculate_input_hash(const MaterialCharacterizationInput& input) const;
};

// Utility functions for material property prediction
namespace material_prediction_utils {
    
    // Standard test geometry generators
    std::string generate_temperature_tower_gcode(
        float start_temp,
        float end_temp,
        int num_steps,
        const algorithms::PrintingConditions& base_conditions
    );
    
    std::string generate_flow_calibration_gcode(
        float start_flow,
        float end_flow,
        int num_steps,
        const algorithms::PrintingConditions& base_conditions
    );
    
    std::string generate_bridging_test_gcode(
        const std::vector<float>& bridge_lengths, // mm
        const algorithms::PrintingConditions& conditions
    );
    
    // Property validation and bounds checking
    bool validate_thermal_properties(
        const MaterialPropertyPredictor::ComprehensiveMaterialProperties& props
    );
    
    bool validate_mechanical_properties(
        const MaterialPropertyPredictor::ComprehensiveMaterialProperties& props
    );
    
    // Material identification helpers
    std::string identify_material_from_ftir(
        const std::vector<float>& ftir_spectrum,
        float confidence_threshold = 0.8f
    );
    
    std::string identify_material_from_thermal_profile(
        const std::vector<float>& dsc_curve,
        float confidence_threshold = 0.8f
    );
    
    // Statistical analysis
    float calculate_property_correlation(
        const std::string& property1,
        const std::string& property2,
        const std::vector<MaterialPropertyPredictor::ComprehensiveMaterialProperties>& materials
    );
    
    std::vector<std::string> identify_property_outliers(
        const MaterialPropertyPredictor::ComprehensiveMaterialProperties& material,
        const std::vector<MaterialPropertyPredictor::ComprehensiveMaterialProperties>& reference_materials
    );
}

} // namespace mako::core::ai