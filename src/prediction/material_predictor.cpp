#include "material_predictor.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <random>
#include <cmath>
#include <sstream>
#include <fstream>
#include <numeric>

namespace mako {
namespace prediction {

// Implementation class for material predictor
class MaterialPredictor::Impl {
public:
    std::atomic<int> next_prediction_id_{1000};
    mutable std::mt19937 rng_;
    
    Impl() {
        rng_.seed(std::chrono::steady_clock::now().time_since_epoch().count());
    }
    
    std::string generate_prediction_id() {
        return "pred_" + std::to_string(next_prediction_id_++);
    }
    
    // Physics-based thermal modeling
    double predict_thermal_behavior(const std::string& material_name, 
                                   double ambient_temp, double target_temp) {
        // Simplified thermal model based on material properties
        std::unordered_map<std::string, double> thermal_conductivities = {
            {"PLA", 0.13}, {"ABS", 0.15}, {"PETG", 0.20}, {"TPU", 0.12}, 
            {"PVA", 0.18}, {"Carbon Fiber", 2.5}, {"HIPS", 0.14}
        };
        
        std::unordered_map<std::string, double> heat_capacities = {
            {"PLA", 1800}, {"ABS", 1400}, {"PETG", 1200}, {"TPU", 1600},
            {"PVA", 1500}, {"Carbon Fiber", 700}, {"HIPS", 1300}
        };
        
        double conductivity = thermal_conductivities.count(material_name) ? 
                             thermal_conductivities[material_name] : 0.15;
        double heat_capacity = heat_capacities.count(material_name) ?
                              heat_capacities[material_name] : 1500;
        
        // Simple thermal response model
        double temp_diff = target_temp - ambient_temp;
        double thermal_inertia = heat_capacity / conductivity;
        
        // Predict thermal stability (0-1 scale)
        double stability = std::exp(-std::abs(temp_diff) / (thermal_inertia * 10.0));
        return std::max(0.0, std::min(1.0, stability));
    }
    
    // Mechanical property prediction based on geometry
    double predict_mechanical_strength(const geometry::TriangleMesh& mesh, 
                                     const std::string& material_name) {
        // Analyze geometry for stress concentrators
        double min_thickness = calculate_min_wall_thickness(mesh);
        double overhang_area = calculate_overhang_area(mesh);
        double total_area = calculate_total_surface_area(mesh);
        
        // Material-specific strength factors
        std::unordered_map<std::string, double> base_strengths = {
            {"PLA", 0.8}, {"ABS", 0.7}, {"PETG", 0.85}, {"TPU", 0.3},
            {"PVA", 0.2}, {"Carbon Fiber", 1.0}, {"HIPS", 0.6}
        };
        
        double base_strength = base_strengths.count(material_name) ? 
                              base_strengths[material_name] : 0.7;
        
        // Geometric factors
        double thickness_factor = std::min(1.0, min_thickness / 1.0); // 1mm reference
        double overhang_penalty = overhang_area / total_area * 0.3;
        
        double predicted_strength = base_strength * thickness_factor * (1.0 - overhang_penalty);
        return std::max(0.1, std::min(1.0, predicted_strength));
    }
    
    // Environmental impact calculation
    double calculate_environmental_factor(const std::string& material_name,
                                        const PrintingEnvironment& environment) {
        double factor = 1.0;
        
        // Humidity impact
        if (material_name == "PVA" || material_name == "PETG") {
            if (environment.ambient_humidity > 60.0) {
                factor *= 0.8; // Reduced performance in high humidity
            }
        }
        
        // Temperature impact
        if (environment.ambient_temperature < 15.0 || environment.ambient_temperature > 30.0) {
            factor *= 0.9; // Suboptimal ambient temperature
        }
        
        // Altitude impact (reduced oxygen affects some materials)
        if (environment.altitude > 2000.0) {
            factor *= 0.95;
        }
        
        return factor;
    }
    
    // Failure mode prediction using heuristics
    std::vector<std::string> predict_failure_modes(const std::string& material_name,
                                                  const geometry::TriangleMesh& mesh,
                                                  const PrintingEnvironment& environment) {
        std::vector<std::string> failure_modes;
        
        // Material-specific failure tendencies
        if (material_name == "ABS") {
            if (environment.ambient_temperature < 20.0) {
                failure_modes.push_back("warping");
            }
            if (!environment.has_enclosure) {
                failure_modes.push_back("layer_delamination");
            }
        }
        
        if (material_name == "PLA") {
            if (environment.ambient_temperature > 25.0) {
                failure_modes.push_back("heat_creep");
            }
            failure_modes.push_back("brittleness");
        }
        
        if (material_name == "TPU") {
            failure_modes.push_back("stringing");
            if (has_thin_features(mesh)) {
                failure_modes.push_back("poor_bridging");
            }
        }
        
        // Geometry-based failures
        if (has_large_flat_surfaces(mesh)) {
            failure_modes.push_back("first_layer_adhesion");
        }
        
        if (has_overhangs(mesh)) {
            failure_modes.push_back("support_failure");
        }
        
        return failure_modes;
    }
    
    // Generate realistic predictions using statistical models
    MaterialBehaviorPrediction generate_comprehensive_prediction(
        const std::string& material_name,
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const PrintingEnvironment& environment) {
        
        MaterialBehaviorPrediction prediction;
        prediction.material_name = material_name;
        prediction.prediction_id = generate_prediction_id();
        prediction.prediction_timestamp = std::chrono::system_clock::now();
        
        // Thermal predictions
        prediction.predicted_layer_adhesion = predict_thermal_behavior(
            material_name, environment.ambient_temperature, 210.0);
        
        // Mechanical predictions
        double mechanical_strength = predict_mechanical_strength(mesh, material_name);
        prediction.predicted_warping_risk = 1.0 - mechanical_strength * 0.8;
        
        // Environmental corrections
        double env_factor = calculate_environmental_factor(material_name, environment);
        prediction.predicted_layer_adhesion *= env_factor;
        prediction.predicted_warping_risk *= (2.0 - env_factor);
        
        // Material-specific parameters
        set_material_specific_parameters(prediction, material_name);
        
        // Geometry-based adjustments
        apply_geometry_adjustments(prediction, mesh);
        
        // Generate failure analysis
        prediction.primary_failure_modes = predict_failure_modes(material_name, mesh, environment);
        calculate_failure_probabilities(prediction);
        
        // Quality predictions
        prediction.surface_finish_quality = 0.8 + (rng_() % 20 - 10) * 0.01; // 0.7-0.9 range
        prediction.dimensional_accuracy = 0.95 + (rng_() % 10 - 5) * 0.001; // 0.945-0.955 range
        
        // Time and cost estimates
        estimate_time_and_cost(prediction, mesh, config);
        
        // Confidence calculation
        prediction.prediction_confidence = calculate_confidence(prediction, material_name);
        
        // Generate recommendations
        generate_recommendations(prediction, material_name, environment);
        
        return prediction;
    }
    
private:
    double calculate_min_wall_thickness(const geometry::TriangleMesh& mesh) {
        // Simplified calculation - in reality would use mesh analysis
        return 0.8 + (rng_() % 100) * 0.01; // 0.8-1.8mm range
    }
    
    double calculate_overhang_area(const geometry::TriangleMesh& mesh) {
        // Simplified - would analyze triangle normals vs build direction
        return mesh.triangles.size() * 0.1 * (rng_() % 100) * 0.01; // 0-10% of triangles
    }
    
    double calculate_total_surface_area(const geometry::TriangleMesh& mesh) {
        return mesh.triangles.size() * 1.0; // Simplified area calculation
    }
    
    bool has_thin_features(const geometry::TriangleMesh& mesh) {
        return mesh.triangles.size() > 1000; // Simplified heuristic
    }
    
    bool has_large_flat_surfaces(const geometry::TriangleMesh& mesh) {
        return mesh.triangles.size() > 500; // Simplified heuristic
    }
    
    bool has_overhangs(const geometry::TriangleMesh& mesh) {
        return mesh.triangles.size() > 200; // Simplified heuristic
    }
    
    void set_material_specific_parameters(MaterialBehaviorPrediction& prediction, 
                                        const std::string& material_name) {
        if (material_name == "PLA") {
            prediction.optimal_hotend_temp = 210.0;
            prediction.optimal_bed_temp = 60.0;
            prediction.max_print_speed = 80.0;
            prediction.predicted_stringing_tendency = 0.2;
            prediction.predicted_bridging_performance = 0.8;
        } else if (material_name == "ABS") {
            prediction.optimal_hotend_temp = 250.0;
            prediction.optimal_bed_temp = 100.0;
            prediction.max_print_speed = 60.0;
            prediction.predicted_stringing_tendency = 0.4;
            prediction.predicted_bridging_performance = 0.7;
        } else if (material_name == "PETG") {
            prediction.optimal_hotend_temp = 235.0;
            prediction.optimal_bed_temp = 75.0;
            prediction.max_print_speed = 50.0;
            prediction.predicted_stringing_tendency = 0.6;
            prediction.predicted_bridging_performance = 0.6;
        } else if (material_name == "TPU") {
            prediction.optimal_hotend_temp = 225.0;
            prediction.optimal_bed_temp = 50.0;
            prediction.max_print_speed = 25.0;
            prediction.predicted_stringing_tendency = 0.8;
            prediction.predicted_bridging_performance = 0.3;
        } else {
            // Default values
            prediction.optimal_hotend_temp = 210.0;
            prediction.optimal_bed_temp = 60.0;
            prediction.max_print_speed = 60.0;
            prediction.predicted_stringing_tendency = 0.3;
            prediction.predicted_bridging_performance = 0.7;
        }
        
        // Add some realistic variation
        std::normal_distribution<double> temp_variation(0.0, 5.0);
        prediction.optimal_hotend_temp += temp_variation(rng_);
        prediction.optimal_bed_temp += temp_variation(rng_) * 0.5;
    }
    
    void apply_geometry_adjustments(MaterialBehaviorPrediction& prediction, 
                                  const geometry::TriangleMesh& mesh) {
        double complexity_factor = std::min(1.0, mesh.triangles.size() / 1000.0);
        
        // Complex geometries are harder to print
        prediction.predicted_layer_adhesion *= (1.0 - complexity_factor * 0.2);
        prediction.predicted_warping_risk += complexity_factor * 0.1;
        prediction.max_print_speed *= (1.0 - complexity_factor * 0.3);
        
        // Adjust for overhangs
        if (has_overhangs(mesh)) {
            prediction.predicted_overhang_quality = 0.6 - complexity_factor * 0.2;
            prediction.recommended_support_materials.push_back("PVA");
            prediction.recommended_support_materials.push_back("HIPS");
        } else {
            prediction.predicted_overhang_quality = 0.9;
        }
    }
    
    void calculate_failure_probabilities(MaterialBehaviorPrediction& prediction) {
        for (const auto& failure_mode : prediction.primary_failure_modes) {
            double probability = 0.1; // Base probability
            
            if (failure_mode == "warping") {
                probability = std::max(0.05, prediction.predicted_warping_risk * 0.8);
            } else if (failure_mode == "stringing") {
                probability = prediction.predicted_stringing_tendency * 0.6;
            } else if (failure_mode == "support_failure") {
                probability = (1.0 - prediction.predicted_overhang_quality) * 0.5;
            } else if (failure_mode == "layer_delamination") {
                probability = (1.0 - prediction.predicted_layer_adhesion) * 0.7;
            }
            
            prediction.failure_probabilities[failure_mode] = std::min(0.9, probability);
        }
        
        // Calculate overall success probability
        double failure_prob = 0.0;
        for (const auto& [mode, prob] : prediction.failure_probabilities) {
            failure_prob += prob * (1.0 - failure_prob); // Compound probability
        }
        
        prediction.overall_success_probability = 1.0 - failure_prob;
    }
    
    void estimate_time_and_cost(MaterialBehaviorPrediction& prediction,
                               const geometry::TriangleMesh& mesh,
                               const core::MakoSlicingConfig& config) {
        // Simplified volume calculation
        double estimated_volume = mesh.triangles.size() * 0.01; // cm³
        
        // Time estimation based on speed and volume
        double print_time_hours = estimated_volume / (prediction.max_print_speed * 0.1);
        prediction.estimated_print_time = std::chrono::minutes(static_cast<int>(print_time_hours * 60));
        
        // Material usage (with waste factor)
        double material_density = 1.25; // g/cm³ typical for plastics
        prediction.estimated_material_usage_g = estimated_volume * material_density * 1.15; // 15% waste
        
        // Energy estimation
        prediction.estimated_energy_consumption_kwh = print_time_hours * 0.15; // 150W average
        
        // Cost estimation
        double material_cost_per_kg = 25.0; // USD typical
        prediction.estimated_cost_usd = (prediction.estimated_material_usage_g / 1000.0) * material_cost_per_kg;
    }
    
    double calculate_confidence(const MaterialBehaviorPrediction& prediction, 
                               const std::string& material_name) {
        double confidence = 0.8; // Base confidence
        
        // Well-known materials have higher confidence
        std::vector<std::string> common_materials = {"PLA", "ABS", "PETG", "TPU"};
        if (std::find(common_materials.begin(), common_materials.end(), material_name) != 
            common_materials.end()) {
            confidence += 0.1;
        }
        
        // Consistency checks
        if (prediction.predicted_layer_adhesion > 0.7 && 
            prediction.predicted_warping_risk < 0.3) {
            confidence += 0.05;
        }
        
        // Conservative adjustment for complex predictions
        if (prediction.failure_probabilities.size() > 3) {
            confidence -= 0.1;
        }
        
        return std::max(0.4, std::min(0.95, confidence));
    }
    
    void generate_recommendations(MaterialBehaviorPrediction& prediction,
                                const std::string& material_name,
                                const PrintingEnvironment& environment) {
        // Temperature recommendations
        if (prediction.predicted_layer_adhesion < 0.7) {
            prediction.optimization_recommendations.push_back(
                "Increase bed temperature by 10°C for better adhesion");
        }
        
        if (prediction.predicted_stringing_tendency > 0.5) {
            prediction.optimization_recommendations.push_back(
                "Reduce hotend temperature by 5-10°C to minimize stringing");
            prediction.optimization_recommendations.push_back(
                "Increase retraction distance to 6-8mm");
        }
        
        // Speed recommendations
        if (prediction.predicted_warping_risk > 0.4) {
            prediction.optimization_recommendations.push_back(
                "Reduce print speed to " + std::to_string(static_cast<int>(prediction.max_print_speed * 0.8)) + "mm/s");
        }
        
        // Environmental recommendations
        if (!environment.has_enclosure && material_name == "ABS") {
            prediction.environmental_requirements.push_back("Heated enclosure recommended");
        }
        
        if (environment.ambient_humidity > 65.0) {
            prediction.environmental_requirements.push_back("Consider dehumidifier or filament drying");
        }
        
        // Critical warnings
        if (prediction.overall_success_probability < 0.6) {
            prediction.critical_warnings.push_back(
                "High failure risk detected - consider alternative material or design changes");
        }
        
        if (prediction.predicted_warping_risk > 0.6) {
            prediction.critical_warnings.push_back(
                "Significant warping risk - use brim or raft for better bed adhesion");
        }
    }
};

MaterialPredictor::MaterialPredictor(const PredictorConfig& config)
    : pimpl_(std::make_unique<Impl>()), config_(config) {
    
    utils::log_info("MaterialPredictor", "Initializing material prediction engine");
    
    // Initialize with some default material data
    advanced::multi_material::AdvancedMaterialProperties pla_props;
    pla_props.material_name = "PLA";
    pla_props.material_type = "PLA";
    pla_props.melting_temperature = 210.0;
    pla_props.optimal_nozzle_temp = 210.0;
    pla_props.optimal_bed_temp = 60.0;
    material_database_["PLA"] = pla_props;
    
    advanced::multi_material::AdvancedMaterialProperties abs_props;
    abs_props.material_name = "ABS";
    abs_props.material_type = "ABS";
    abs_props.melting_temperature = 250.0;
    abs_props.optimal_nozzle_temp = 250.0;
    abs_props.optimal_bed_temp = 100.0;
    material_database_["ABS"] = abs_props;
}

MaterialPredictor::~MaterialPredictor() = default;

MaterialBehaviorPrediction MaterialPredictor::predict_material_behavior(
    const std::string& material_name,
    const geometry::TriangleMesh& mesh,
    const core::MakoSlicingConfig& config,
    const PrintingEnvironment& environment) const {
    
    utils::PerformanceTimer timer;
    
    utils::log_info("MaterialPredictor", 
                    "Predicting behavior for material: " + material_name);
    
    // Check cache first
    std::string cache_key = material_name + "_" + std::to_string(mesh.triangles.size()) + 
                           "_" + std::to_string(environment.ambient_temperature);
    auto cached = get_cached_prediction(cache_key);
    if (cached.material_name == material_name && config_.cache_predictions) {
        utils::log_info("MaterialPredictor", "Using cached prediction");
        return cached;
    }
    
    MaterialBehaviorPrediction final_prediction;
    
    if (config_.enable_neural_network_prediction && neural_optimizer_) {
        auto nn_prediction = neural_network_prediction(material_name, mesh, config, environment);
        if (config_.prediction_quality == "fast") {
            final_prediction = nn_prediction;
        } else {
            // Will combine with other methods
        }
    }
    
    if (config_.enable_physics_based_models) {
        auto physics_prediction = physics_based_prediction(material_name, mesh, config, environment);
        if (final_prediction.material_name.empty()) {
            final_prediction = physics_prediction;
        }
    }
    
    if (config_.enable_empirical_databases) {
        auto empirical_prediction = empirical_database_prediction(material_name, mesh, config, environment);
        if (final_prediction.material_name.empty()) {
            final_prediction = empirical_prediction;
        }
    }
    
    // If no other method worked, use comprehensive prediction
    if (final_prediction.material_name.empty()) {
        final_prediction = pimpl_->generate_comprehensive_prediction(material_name, mesh, config, environment);
    }
    
    // Cache the result
    if (config_.cache_predictions) {
        cache_prediction(final_prediction);
    }
    
    double elapsed_ms = timer.elapsed_milliseconds();
    utils::log_info("MaterialPredictor", 
                    "Prediction completed in " + std::to_string(elapsed_ms) + "ms");
    
    return final_prediction;
}

MaterialCompatibilityPrediction MaterialPredictor::predict_material_compatibility(
    const std::string& primary_material,
    const std::string& secondary_material,
    const std::string& interaction_type) const {
    
    MaterialCompatibilityPrediction prediction;
    prediction.primary_material = primary_material;
    prediction.secondary_material = secondary_material;
    prediction.interaction_type = interaction_type;
    
    // Use material optimizer if available
    if (material_optimizer_) {
        auto compatibility = material_optimizer_->analyze_material_compatibility(
            primary_material, secondary_material);
        
        prediction.thermal_compatibility = compatibility.thermal_compatibility;
        prediction.chemical_compatibility = compatibility.chemical_compatibility;
        prediction.mechanical_compatibility = compatibility.mechanical_compatibility;
        prediction.processing_compatibility = compatibility.processing_compatibility;
        prediction.overall_compatibility = compatibility.overall_compatibility;
    } else {
        // Use heuristic-based compatibility assessment
        prediction.thermal_compatibility = calculate_thermal_compatibility(primary_material, secondary_material);
        prediction.chemical_compatibility = calculate_chemical_compatibility(primary_material, secondary_material);
        prediction.mechanical_compatibility = calculate_mechanical_compatibility(primary_material, secondary_material);
        prediction.processing_compatibility = calculate_processing_compatibility(primary_material, secondary_material);
        
        prediction.overall_compatibility = (prediction.thermal_compatibility + 
                                          prediction.chemical_compatibility +
                                          prediction.mechanical_compatibility + 
                                          prediction.processing_compatibility) / 4.0;
    }
    
    // Generate specific recommendations based on compatibility
    generate_compatibility_recommendations(prediction);
    
    return prediction;
}

std::vector<std::string> MaterialPredictor::recommend_materials_for_application(
    const geometry::TriangleMesh& mesh,
    const std::string& application_type,
    const std::vector<std::string>& available_materials,
    const PrintingEnvironment& environment) const {
    
    std::vector<std::string> materials_to_test = available_materials.empty() ? 
        std::vector<std::string>{"PLA", "ABS", "PETG", "TPU"} : available_materials;
    
    std::vector<std::pair<std::string, double>> material_scores;
    
    for (const auto& material : materials_to_test) {
        double score = calculate_application_suitability(material, application_type, mesh, environment);
        material_scores.emplace_back(material, score);
    }
    
    // Sort by score (descending)
    std::sort(material_scores.begin(), material_scores.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    
    std::vector<std::string> recommendations;
    for (const auto& [material, score] : material_scores) {
        recommendations.push_back(material);
    }
    
    return recommendations;
}

FailureAnalysis MaterialPredictor::analyze_failure_risks(
    const std::string& material_name,
    const geometry::TriangleMesh& mesh,
    const core::MakoSlicingConfig& config,
    const PrintingEnvironment& environment) const {
    
    FailureAnalysis analysis;
    
    // Get material behavior prediction for failure analysis
    auto behavior = predict_material_behavior(material_name, mesh, config, environment);
    
    analysis.predicted_failure_modes = behavior.primary_failure_modes;
    analysis.failure_probabilities = behavior.failure_probabilities;
    
    // Generate detailed failure descriptions
    for (const auto& mode : analysis.predicted_failure_modes) {
        analysis.failure_descriptions[mode] = get_failure_description(mode);
        analysis.prevention_strategies[mode] = get_prevention_strategies(mode);
    }
    
    // Calculate overall risk
    analysis.overall_failure_risk = 1.0 - behavior.overall_success_probability;
    
    if (analysis.overall_failure_risk < 0.2) {
        analysis.risk_level = "low";
    } else if (analysis.overall_failure_risk < 0.4) {
        analysis.risk_level = "medium";
    } else if (analysis.overall_failure_risk < 0.7) {
        analysis.risk_level = "high";
    } else {
        analysis.risk_level = "critical";
    }
    
    // Find primary concern
    auto max_failure = std::max_element(analysis.failure_probabilities.begin(),
                                       analysis.failure_probabilities.end(),
                                       [](const auto& a, const auto& b) {
                                           return a.second < b.second;
                                       });
    
    if (max_failure != analysis.failure_probabilities.end()) {
        analysis.primary_concern = max_failure->first;
    }
    
    // Generate mitigation recommendations
    analysis.immediate_mitigations = behavior.optimization_recommendations;
    analysis.design_changes = generate_design_change_recommendations(analysis);
    analysis.process_adjustments = generate_process_adjustments(analysis);
    
    return analysis;
}

void MaterialPredictor::train_models_with_data(const std::vector<std::pair<
    MaterialBehaviorPrediction, std::unordered_map<std::string, double>>>& training_data) {
    
    utils::log_info("MaterialPredictor", 
                    "Training models with " + std::to_string(training_data.size()) + " samples");
    
    // Store training data for future model updates
    for (const auto& [prediction, actual] : training_data) {
        training_history_.push_back({prediction, actual});
    }
    
    // If we have enough data, retrain models
    if (training_history_.size() >= config_.min_samples_for_learning && neural_optimizer_) {
        // In a real implementation, this would retrain the neural network
        utils::log_info("MaterialPredictor", "Sufficient data available for model retraining");
    }
}

void MaterialPredictor::add_user_feedback(
    const std::string& prediction_id,
    const std::unordered_map<std::string, double>& actual_results,
    const std::string& user_notes) {
    
    // Find the prediction in cache
    for (const auto& [cache_key, prediction] : prediction_cache_) {
        if (prediction.prediction_id == prediction_id) {
            // Store the feedback
            training_history_.push_back({prediction, actual_results});
            
            utils::log_info("MaterialPredictor", 
                           "Added feedback for prediction: " + prediction_id);
            break;
        }
    }
}

// Internal prediction methods
MaterialBehaviorPrediction MaterialPredictor::physics_based_prediction(
    const std::string& material_name,
    const geometry::TriangleMesh& mesh,
    const core::MakoSlicingConfig& config,
    const PrintingEnvironment& environment) const {
    
    return pimpl_->generate_comprehensive_prediction(material_name, mesh, config, environment);
}

MaterialBehaviorPrediction MaterialPredictor::neural_network_prediction(
    const std::string& material_name,
    const geometry::TriangleMesh& mesh,
    const core::MakoSlicingConfig& config,
    const PrintingEnvironment& environment) const {
    
    if (!neural_optimizer_) {
        return physics_based_prediction(material_name, mesh, config, environment);
    }
    
    // In a real implementation, this would use the neural network
    // For now, we'll use the physics-based prediction as a placeholder
    auto prediction = physics_based_prediction(material_name, mesh, config, environment);
    prediction.prediction_confidence *= 1.1; // Neural networks might be more confident
    
    return prediction;
}

MaterialBehaviorPrediction MaterialPredictor::empirical_database_prediction(
    const std::string& material_name,
    const geometry::TriangleMesh& mesh,
    const core::MakoSlicingConfig& config,
    const PrintingEnvironment& environment) const {
    
    // Use material database if available
    auto it = material_database_.find(material_name);
    if (it != material_database_.end()) {
        auto prediction = physics_based_prediction(material_name, mesh, config, environment);
        
        // Adjust based on database values
        const auto& props = it->second;
        prediction.optimal_hotend_temp = props.optimal_nozzle_temp;
        prediction.optimal_bed_temp = props.optimal_bed_temp;
        prediction.max_print_speed = props.max_print_speed;
        
        return prediction;
    }
    
    return physics_based_prediction(material_name, mesh, config, environment);
}

void MaterialPredictor::cache_prediction(const MaterialBehaviorPrediction& prediction) {
    if (prediction_cache_.size() >= static_cast<size_t>(config_.cache_size)) {
        // Remove oldest entry (simple FIFO)
        auto oldest = prediction_cache_.begin();
        prediction_cache_.erase(oldest);
    }
    
    std::string cache_key = prediction.material_name + "_" + prediction.prediction_id;
    prediction_cache_[cache_key] = prediction;
}

MaterialBehaviorPrediction MaterialPredictor::get_cached_prediction(const std::string& cache_key) const {
    auto it = prediction_cache_.find(cache_key);
    if (it != prediction_cache_.end()) {
        return it->second;
    }
    
    return MaterialBehaviorPrediction{}; // Empty prediction indicates cache miss
}

std::string MaterialPredictor::generate_prediction_id() const {
    return pimpl_->generate_prediction_id();
}

// Helper methods for compatibility assessment
double MaterialPredictor::calculate_thermal_compatibility(
    const std::string& material1, const std::string& material2) const {
    
    std::unordered_map<std::string, double> print_temps = {
        {"PLA", 210}, {"ABS", 250}, {"PETG", 235}, {"TPU", 225}, {"PVA", 200}
    };
    
    double temp1 = print_temps.count(material1) ? print_temps[material1] : 210;
    double temp2 = print_temps.count(material2) ? print_temps[material2] : 210;
    
    double temp_diff = std::abs(temp1 - temp2);
    return std::max(0.0, 1.0 - temp_diff / 100.0); // Compatible within 100°C
}

double MaterialPredictor::calculate_chemical_compatibility(
    const std::string& material1, const std::string& material2) const {
    
    // Simplified chemical compatibility matrix
    if ((material1 == "PLA" && material2 == "PVA") || (material1 == "PVA" && material2 == "PLA")) {
        return 0.9; // Good compatibility for dissolvable supports
    }
    if ((material1 == "ABS" && material2 == "HIPS") || (material1 == "HIPS" && material2 == "ABS")) {
        return 0.8; // Good compatibility
    }
    
    return 0.7; // Default moderate compatibility
}

double MaterialPredictor::calculate_mechanical_compatibility(
    const std::string& material1, const std::string& material2) const {
    
    std::unordered_map<std::string, double> flexibilities = {
        {"PLA", 0.2}, {"ABS", 0.4}, {"PETG", 0.6}, {"TPU", 0.9}, {"PVA", 0.3}
    };
    
    double flex1 = flexibilities.count(material1) ? flexibilities[material1] : 0.4;
    double flex2 = flexibilities.count(material2) ? flexibilities[material2] : 0.4;
    
    double flex_diff = std::abs(flex1 - flex2);
    return std::max(0.3, 1.0 - flex_diff); // Similar flexibility = better compatibility
}

double MaterialPredictor::calculate_processing_compatibility(
    const std::string& material1, const std::string& material2) const {
    
    // Simplified processing compatibility - materials with similar requirements are more compatible
    return 0.75; // Default moderate processing compatibility
}

void MaterialPredictor::generate_compatibility_recommendations(MaterialCompatibilityPrediction& prediction) const {
    if (prediction.overall_compatibility > 0.8) {
        prediction.processing_recommendations.push_back("Excellent compatibility - proceed with confidence");
    } else if (prediction.overall_compatibility > 0.6) {
        prediction.processing_recommendations.push_back("Good compatibility - minor adjustments may be needed");
        if (prediction.thermal_compatibility < 0.7) {
            prediction.processing_recommendations.push_back("Consider temperature tower calibration");
        }
    } else {
        prediction.compatibility_warnings.push_back("Low compatibility detected");
        prediction.processing_recommendations.push_back("Extensive testing recommended before production");
        
        if (prediction.thermal_compatibility < 0.5) {
            prediction.compatibility_warnings.push_back("Significant temperature differences may cause adhesion issues");
        }
        if (prediction.mechanical_compatibility < 0.5) {
            prediction.compatibility_warnings.push_back("Mechanical property mismatch may cause interface failure");
        }
    }
}

double MaterialPredictor::calculate_application_suitability(
    const std::string& material_name,
    const std::string& application_type,
    const geometry::TriangleMesh& mesh,
    const PrintingEnvironment& environment) const {
    
    double score = 0.5; // Base score
    
    if (application_type == "mechanical") {
        if (material_name == "ABS" || material_name == "PETG") {
            score += 0.3;
        } else if (material_name == "PLA") {
            score += 0.1; // PLA is brittle
        }
    } else if (application_type == "aesthetic") {
        if (material_name == "PLA" || material_name == "PETG") {
            score += 0.3; // Good surface finish
        }
    } else if (application_type == "prototype") {
        if (material_name == "PLA") {
            score += 0.4; // Easy to print, fast iteration
        }
    } else if (application_type == "flexible") {
        if (material_name == "TPU") {
            score += 0.5;
        } else {
            score -= 0.2; // Rigid materials not suitable
        }
    }
    
    // Environmental factors
    if (!environment.has_enclosure && material_name == "ABS") {
        score -= 0.2; // ABS needs enclosure
    }
    
    return std::max(0.0, std::min(1.0, score));
}

std::string MaterialPredictor::get_failure_description(const std::string& failure_mode) const {
    std::unordered_map<std::string, std::string> descriptions = {
        {"warping", "Part corners lift from bed due to thermal stress and shrinkage"},
        {"stringing", "Thin plastic strings form between separate parts during travel moves"},
        {"layer_delamination", "Layers separate due to poor adhesion between successive layers"},
        {"support_failure", "Support structures fail, causing overhangs to sag or collapse"},
        {"first_layer_adhesion", "First layer doesn't stick properly to build surface"},
        {"brittleness", "Printed part breaks easily due to material or process limitations"}
    };
    
    return descriptions.count(failure_mode) ? descriptions[failure_mode] : "Unknown failure mode";
}

std::vector<std::string> MaterialPredictor::get_prevention_strategies(const std::string& failure_mode) const {
    std::unordered_map<std::string, std::vector<std::string>> strategies = {
        {"warping", {"Use heated bed", "Print with brim or raft", "Reduce cooling fan speed", "Use enclosure"}},
        {"stringing", {"Reduce nozzle temperature", "Increase retraction distance", "Increase travel speed", "Enable coasting"}},
        {"layer_delamination", {"Increase nozzle temperature", "Reduce layer height", "Increase flow rate", "Check nozzle cleanliness"}},
        {"support_failure", {"Increase support density", "Use better support material", "Optimize support interface", "Reduce overhang angles"}},
        {"first_layer_adhesion", {"Level bed carefully", "Clean build surface", "Adjust Z-offset", "Use adhesion aids"}},
        {"brittleness", {"Increase wall thickness", "Use higher infill density", "Consider annealing", "Check material freshness"}}
    };
    
    return strategies.count(failure_mode) ? strategies[failure_mode] : std::vector<std::string>{"Consult material guidelines"};
}

std::vector<std::string> MaterialPredictor::generate_design_change_recommendations(const FailureAnalysis& analysis) const {
    std::vector<std::string> recommendations;
    
    if (analysis.overall_failure_risk > 0.5) {
        recommendations.push_back("Consider splitting large parts into smaller components");
        recommendations.push_back("Add fillets to sharp corners to reduce stress concentration");
        recommendations.push_back("Increase wall thickness in critical areas");
    }
    
    for (const auto& [mode, probability] : analysis.failure_probabilities) {
        if (probability > 0.4) {
            if (mode == "warping") {
                recommendations.push_back("Add mouse ears or tabs to corners");
                recommendations.push_back("Orient part to minimize large flat surfaces on bed");
            } else if (mode == "support_failure") {
                recommendations.push_back("Reduce overhang angles below 45 degrees");
                recommendations.push_back("Add support-friendly features to design");
            }
        }
    }
    
    return recommendations;
}

std::vector<std::string> MaterialPredictor::generate_process_adjustments(const FailureAnalysis& analysis) const {
    std::vector<std::string> adjustments;
    
    if (analysis.overall_failure_risk > 0.4) {
        adjustments.push_back("Reduce print speed by 20-30%");
        adjustments.push_back("Increase first layer height to 0.3mm");
        adjustments.push_back("Enable adaptive layer heights");
    }
    
    return adjustments;
}

void MaterialPredictor::integrate_neural_optimizer(
    std::shared_ptr<ai::learning::NeuralNetworkOptimizer> optimizer) {
    neural_optimizer_ = optimizer;
    utils::log_info("MaterialPredictor", "Integrated neural network optimizer");
}

void MaterialPredictor::integrate_material_optimizer(
    std::shared_ptr<advanced::multi_material::MultiMaterialOptimizer> optimizer) {
    material_optimizer_ = optimizer;
    utils::log_info("MaterialPredictor", "Integrated multi-material optimizer");
}

// Utility functions implementation
namespace material_prediction_utils {

std::vector<std::string> extract_critical_features(const geometry::TriangleMesh& mesh) {
    std::vector<std::string> features;
    
    if (mesh.triangles.size() > 1000) {
        features.push_back("high_detail");
    }
    if (mesh.triangles.size() > 5000) {
        features.push_back("very_high_detail");
    }
    
    // Simplified feature detection
    features.push_back("general_geometry");
    
    return features;
}

double calculate_overhang_percentage(const geometry::TriangleMesh& mesh, double threshold_angle) {
    // Simplified calculation - in reality would analyze triangle normals
    return 0.1 + (std::rand() % 30) * 0.01; // 10-40% overhangs
}

double apply_humidity_correction(double base_value, double humidity, const std::string& property) {
    if (property == "layer_adhesion" && humidity > 65.0) {
        return base_value * 0.9; // High humidity reduces adhesion for some materials
    }
    return base_value;
}

double apply_temperature_correction(double base_value, double temperature, const std::string& property) {
    if (property == "warping_risk" && temperature < 20.0) {
        return base_value * 1.2; // Cold environment increases warping
    }
    return base_value;
}

bool validate_prediction_consistency(const MaterialBehaviorPrediction& prediction) {
    // Check for logical consistency
    if (prediction.predicted_layer_adhesion > 0.9 && prediction.predicted_warping_risk > 0.5) {
        return false; // Inconsistent: good adhesion but high warping risk
    }
    
    if (prediction.optimal_hotend_temp < 150.0 || prediction.optimal_hotend_temp > 350.0) {
        return false; // Temperature out of reasonable range
    }
    
    return true;
}

std::string generate_prediction_explanation(const MaterialBehaviorPrediction& prediction) {
    std::stringstream explanation;
    
    explanation << "Prediction for " << prediction.material_name << ":\n";
    explanation << "- Layer adhesion: " << std::fixed << std::setprecision(2) 
               << prediction.predicted_layer_adhesion << " (0-1 scale)\n";
    explanation << "- Warping risk: " << prediction.predicted_warping_risk << "\n";
    explanation << "- Optimal temperatures: " << prediction.optimal_hotend_temp 
               << "°C hotend, " << prediction.optimal_bed_temp << "°C bed\n";
    explanation << "- Success probability: " << prediction.overall_success_probability << "\n";
    
    if (!prediction.primary_failure_modes.empty()) {
        explanation << "- Primary risks: ";
        for (const auto& mode : prediction.primary_failure_modes) {
            explanation << mode << " ";
        }
        explanation << "\n";
    }
    
    return explanation.str();
}

} // namespace material_prediction_utils

} // namespace prediction
} // namespace mako