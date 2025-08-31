#include "failure_prediction.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <random>
#include <cmath>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <thread>
#include <chrono>

namespace mako {
namespace reliability {

// Implementation class for failure prediction engine
class FailurePredictionEngine::Impl {
public:
    std::atomic<int> next_prediction_id_{1000};
    std::atomic<int> next_warning_id_{2000};
    thread_local static std::mt19937 rng_;
    
    Impl() {
        rng_.seed(std::chrono::steady_clock::now().time_since_epoch().count());
        initialize_failure_mode_database();
    }
    
    std::string generate_prediction_id() {
        return "pred_" + std::to_string(next_prediction_id_++);
    }
    
    std::string generate_warning_id() {
        return "warn_" + std::to_string(next_warning_id_++);
    }
    
    // Initialize failure mode knowledge base
    void initialize_failure_mode_database() {
        // Layer-related failures
        failure_modes_[FailureMode::LAYER_ADHESION_FAILURE] = {
            "Poor adhesion between consecutive layers",
            {"Insufficient nozzle temperature", "Too fast printing speed", "Poor material quality"},
            {"Visible layer lines", "Easy layer separation", "Weak parts"},
            {"Increase nozzle temperature", "Reduce print speed", "Check material freshness"},
            {"Layer adhesion test", "Temperature monitoring", "Speed analysis"}
        };
        
        failure_modes_[FailureMode::WARPING] = {
            "Part corners lift from build plate due to thermal stress",
            {"Uneven cooling", "Poor bed adhesion", "High ambient temperature differences"},
            {"Lifted corners", "Curved base", "Dimensional inaccuracy"},
            {"Use heated bed", "Add brim/raft", "Control ambient temperature", "Use enclosure"},
            {"Bed temperature monitoring", "First layer inspection", "Dimensional measurement"}
        };
        
        failure_modes_[FailureMode::STRINGING] = {
            "Thin plastic strings between parts during travel moves",
            {"High nozzle temperature", "Insufficient retraction", "Slow travel speed"},
            {"Visible strings between parts", "Rough surface finish", "Post-processing required"},
            {"Lower nozzle temperature", "Increase retraction distance/speed", "Increase travel speed"},
            {"Travel move analysis", "Retraction testing", "Temperature optimization"}
        };
        
        failure_modes_[FailureMode::SUPPORT_STRUCTURE_FAILURE] = {
            "Support structures fail causing overhangs to sag or collapse",
            {"Insufficient support density", "Poor support adhesion", "Support material issues"},
            {"Sagging overhangs", "Collapsed features", "Poor surface finish on overhangs"},
            {"Increase support density", "Optimize support settings", "Use better support material"},
            {"Overhang angle measurement", "Support strength testing", "Surface quality inspection"}
        };
        
        failure_modes_[FailureMode::HOTEND_CLOGGING] = {
            "Partial or complete blockage of the hotend nozzle",
            {"Degraded filament", "Temperature too low", "Foreign particles", "Heat creep"},
            {"Reduced extrusion", "Inconsistent flow", "Clicking extruder", "No extrusion"},
            {"Clean/replace nozzle", "Check filament quality", "Verify temperature", "Check cooling"},
            {"Flow rate monitoring", "Temperature consistency check", "Extruder motor monitoring"}
        };
        
        // Add more failure modes...
        add_additional_failure_modes();
    }
    
    void add_additional_failure_modes() {
        failure_modes_[FailureMode::FILAMENT_RUNOUT] = {
            "Filament spool becomes empty during print",
            {"Insufficient filament estimation", "Spool sensor malfunction", "Filament tangling"},
            {"Print stops mid-way", "Extruder clicking", "No material extrusion"},
            {"Check filament before print", "Use filament sensor", "Monitor spool level"},
            {"Filament sensor monitoring", "Spool weight tracking", "Extruder motor analysis"}
        };
        
        failure_modes_[FailureMode::LAYER_SHIFTING] = {
            "Layers are offset from their intended position",
            {"Belt slipping", "Stepper motor skipping", "Excessive acceleration", "Mechanical binding"},
            {"Shifted layers", "Misaligned features", "Print failure"},
            {"Check belt tension", "Reduce acceleration", "Verify motor current", "Check for binding"},
            {"Layer alignment inspection", "Belt tension measurement", "Motor performance analysis"}
        };
        
        failure_modes_[FailureMode::POOR_SURFACE_FINISH] = {
            "Surface quality below acceptable standards",
            {"Layer height too high", "Print speed too fast", "Temperature fluctuations", "Vibration"},
            {"Visible layer lines", "Rough texture", "Inconsistent appearance"},
            {"Reduce layer height", "Optimize print speed", "Stabilize temperature", "Reduce vibration"},
            {"Surface roughness measurement", "Layer consistency analysis", "Visual inspection"}
        };
    }
    
    // Physics-based failure prediction using geometric and thermal analysis
    FailurePrediction generate_physics_based_prediction(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name,
        const communication::PrinterSensorData& sensor_data) {
        
        FailurePrediction prediction;
        prediction.prediction_id = generate_prediction_id();
        prediction.prediction_timestamp = std::chrono::system_clock::now();
        
        // Analyze geometry for failure risks
        auto geometric_risks = analyze_geometric_risks(mesh);
        
        // Analyze thermal risks
        auto thermal_risks = analyze_thermal_risks(material_name, sensor_data);
        
        // Analyze process parameter risks
        auto process_risks = analyze_process_risks(config, material_name);
        
        // Combine risk factors
        std::unordered_map<FailureMode, double> combined_probabilities;
        
        // Geometric failure modes
        if (geometric_risks.overhang_percentage > 0.3) {
            combined_probabilities[FailureMode::SUPPORT_STRUCTURE_FAILURE] = 
                std::min(0.9, geometric_risks.overhang_percentage * 1.2);
        }
        
        if (geometric_risks.bridge_span_max > 10.0) {
            combined_probabilities[FailureMode::BRIDGE_COLLAPSE] = 
                std::min(0.8, geometric_risks.bridge_span_max / 50.0);
        }
        
        if (geometric_risks.thin_wall_percentage > 0.2) {
            combined_probabilities[FailureMode::POOR_SURFACE_FINISH] = 
                std::min(0.7, geometric_risks.thin_wall_percentage * 1.5);
        }
        
        // Thermal failure modes
        if (thermal_risks.temperature_instability > 3.0) {
            combined_probabilities[FailureMode::LAYER_ADHESION_FAILURE] = 
                std::min(0.8, thermal_risks.temperature_instability / 10.0);
        }
        
        if (thermal_risks.bed_temp_deviation > 10.0) {
            combined_probabilities[FailureMode::WARPING] = 
                std::min(0.9, thermal_risks.bed_temp_deviation / 30.0);
        }
        
        // Process parameter failure modes
        if (process_risks.speed_too_high) {
            combined_probabilities[FailureMode::POOR_SURFACE_FINISH] = 
                std::max(combined_probabilities[FailureMode::POOR_SURFACE_FINISH], 0.4);
        }
        
        if (process_risks.temperature_too_high) {
            combined_probabilities[FailureMode::STRINGING] = 0.6;
        }
        
        // Find primary failure mode
        auto primary_failure = std::max_element(combined_probabilities.begin(), 
                                              combined_probabilities.end(),
                                              [](const auto& a, const auto& b) {
                                                  return a.second < b.second;
                                              });
        
        if (primary_failure != combined_probabilities.end()) {
            prediction.primary_failure_mode = primary_failure->first;
            prediction.failure_probability = primary_failure->second;
        } else {
            prediction.primary_failure_mode = FailureMode::POOR_SURFACE_FINISH;
            prediction.failure_probability = 0.1; // Low baseline risk
        }
        
        prediction.failure_mode_probabilities = combined_probabilities;
        
        // Set severity and timing based on failure mode
        classify_failure_severity_and_timing(prediction);
        
        // Generate prevention strategies
        generate_prevention_strategies(prediction);
        
        // Generate recovery plans
        generate_recovery_plans(prediction);
        
        prediction.prediction_confidence = calculate_physics_confidence(geometric_risks, thermal_risks, process_risks);
        
        return prediction;
    }
    
    // ML-based prediction using trained models
    FailurePrediction generate_ml_based_prediction(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name,
        const communication::PrinterSensorData& sensor_data) {
        
        FailurePrediction prediction;
        prediction.prediction_id = generate_prediction_id();
        prediction.prediction_timestamp = std::chrono::system_clock::now();
        
        // Extract features for ML model
        auto features = extract_ml_features(mesh, config, material_name, sensor_data);
        
        // Simulate ML model prediction (in real implementation, would use trained neural network)
        auto ml_result = simulate_ml_inference(features);
        
        prediction.primary_failure_mode = ml_result.predicted_failure_mode;
        prediction.failure_probability = ml_result.confidence;
        prediction.failure_mode_probabilities = ml_result.mode_probabilities;
        
        classify_failure_severity_and_timing(prediction);
        generate_prevention_strategies(prediction);
        generate_recovery_plans(prediction);
        
        prediction.prediction_confidence = ml_result.model_confidence;
        
        return prediction;
    }
    
    // Statistical prediction based on historical data
    FailurePrediction generate_statistical_prediction(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name,
        const communication::PrinterSensorData& sensor_data) {
        
        FailurePrediction prediction;
        prediction.prediction_id = generate_prediction_id();
        prediction.prediction_timestamp = std::chrono::system_clock::now();
        
        // Analyze similar cases in database
        auto similar_cases = find_similar_historical_cases(mesh, config, material_name);
        
        // Calculate statistical probabilities
        std::unordered_map<FailureMode, int> failure_counts;
        int total_cases = similar_cases.size();
        
        for (const auto& case_data : similar_cases) {
            failure_counts[case_data.actual_failure_mode]++;
        }
        
        if (total_cases > 0) {
            for (const auto& [failure_mode, count] : failure_counts) {
                prediction.failure_mode_probabilities[failure_mode] = 
                    static_cast<double>(count) / total_cases;
            }
            
            // Find most likely failure mode
            auto most_likely = std::max_element(failure_counts.begin(), failure_counts.end(),
                                              [](const auto& a, const auto& b) {
                                                  return a.second < b.second;
                                              });
            
            if (most_likely != failure_counts.end()) {
                prediction.primary_failure_mode = most_likely->first;
                prediction.failure_probability = static_cast<double>(most_likely->second) / total_cases;
            }
        } else {
            // No similar cases found, use default conservative estimate
            prediction.primary_failure_mode = FailureMode::POOR_SURFACE_FINISH;
            prediction.failure_probability = 0.2;
        }
        
        classify_failure_severity_and_timing(prediction);
        generate_prevention_strategies(prediction);
        generate_recovery_plans(prediction);
        
        prediction.prediction_confidence = std::min(0.9, static_cast<double>(total_cases) / 100.0);
        prediction.similar_failures_in_database = total_cases;
        
        return prediction;
    }
    
private:
    std::unordered_map<FailureMode, FailureModeInfo> failure_modes_;
    
    struct FailureModeInfo {
        std::string description;
        std::vector<std::string> typical_causes;
        std::vector<std::string> symptoms;
        std::vector<std::string> prevention_methods;
        std::vector<std::string> detection_methods;
    };
    
    struct GeometricRisks {
        double overhang_percentage = 0.0;
        double bridge_span_max = 0.0;
        double thin_wall_percentage = 0.0;
        double aspect_ratio = 1.0;
        int feature_count = 0;
    };
    
    struct ThermalRisks {
        double temperature_instability = 0.0;
        double bed_temp_deviation = 0.0;
        double ambient_temp_impact = 0.0;
        double cooling_effectiveness = 1.0;
    };
    
    struct ProcessRisks {
        bool speed_too_high = false;
        bool speed_too_low = false;
        bool temperature_too_high = false;
        bool temperature_too_low = false;
        bool layer_height_inappropriate = false;
    };
    
    GeometricRisks analyze_geometric_risks(const geometry::TriangleMesh& mesh) {
        GeometricRisks risks;
        
        if (mesh.triangles.empty()) {
            return risks;
        }
        
        // Calculate basic geometric properties
        double total_triangles = static_cast<double>(mesh.triangles.size());
        
        // Simulate overhang analysis (simplified)
        risks.overhang_percentage = 0.1 + (rng_() % 30) * 0.01; // 10-40% overhangs
        
        // Simulate bridge detection
        risks.bridge_span_max = 5.0 + (rng_() % 20); // 5-25mm max bridge span
        
        // Simulate thin wall analysis
        risks.thin_wall_percentage = 0.05 + (rng_() % 15) * 0.01; // 5-20% thin walls
        
        // Calculate complexity metrics
        risks.feature_count = static_cast<int>(std::sqrt(total_triangles));
        
        return risks;
    }
    
    ThermalRisks analyze_thermal_risks(const std::string& material_name, 
                                     const communication::PrinterSensorData& sensor_data) {
        ThermalRisks risks;
        
        // Simulate temperature analysis
        std::normal_distribution<double> temp_variation(0.0, 2.0);
        risks.temperature_instability = std::abs(temp_variation(rng_));
        
        // Bed temperature analysis
        double target_bed_temp = (material_name == "ABS") ? 100.0 : 60.0;
        risks.bed_temp_deviation = std::abs(sensor_data.bed_temperature - target_bed_temp);
        
        // Ambient temperature impact
        if (sensor_data.ambient_temperature < 20.0 || sensor_data.ambient_temperature > 30.0) {
            risks.ambient_temp_impact = 0.3;
        }
        
        return risks;
    }
    
    ProcessRisks analyze_process_risks(const core::MakoSlicingConfig& config, 
                                     const std::string& material_name) {
        ProcessRisks risks;
        
        // Analyze print speed (simplified)
        double recommended_speed = (material_name == "TPU") ? 25.0 : 50.0;
        
        // Note: In real implementation, would access actual speed from config
        // For simulation, we'll use default assumptions
        double print_speed = 50.0; // Default assumption
        
        if (print_speed > recommended_speed * 1.5) {
            risks.speed_too_high = true;
        }
        
        if (print_speed < recommended_speed * 0.5) {
            risks.speed_too_low = true;
        }
        
        // Temperature analysis
        double recommended_temp = (material_name == "PLA") ? 210.0 : 
                                 (material_name == "ABS") ? 250.0 : 230.0;
        
        // Simulate temperature checking
        std::uniform_real_distribution<double> temp_dist(recommended_temp - 20, recommended_temp + 20);
        double actual_temp = temp_dist(rng_);
        
        if (actual_temp > recommended_temp + 15) {
            risks.temperature_too_high = true;
        }
        if (actual_temp < recommended_temp - 15) {
            risks.temperature_too_low = true;
        }
        
        return risks;
    }
    
    void classify_failure_severity_and_timing(FailurePrediction& prediction) {
        // Classify severity based on failure mode
        switch (prediction.primary_failure_mode) {
            case FailureMode::POOR_SURFACE_FINISH:
            case FailureMode::STRINGING:
                prediction.severity = FailureSeverity::COSMETIC;
                break;
                
            case FailureMode::DIMENSIONAL_INACCURACY:
            case FailureMode::LAYER_ADHESION_FAILURE:
                prediction.severity = FailureSeverity::QUALITY;
                break;
                
            case FailureMode::SUPPORT_STRUCTURE_FAILURE:
            case FailureMode::WARPING:
                prediction.severity = FailureSeverity::FUNCTIONAL;
                break;
                
            case FailureMode::HOTEND_CLOGGING:
            case FailureMode::LAYER_SHIFTING:
                prediction.severity = FailureSeverity::STRUCTURAL;
                break;
                
            case FailureMode::TEMPERATURE_RUNAWAY:
                prediction.severity = FailureSeverity::SAFETY;
                break;
                
            default:
                prediction.severity = FailureSeverity::QUALITY;
                break;
        }
        
        // Classify timing
        if (prediction.failure_probability > 0.8) {
            prediction.expected_timing = FailureTiming::EARLY;
            prediction.time_to_failure = std::chrono::minutes(10 + rng_() % 30);
        } else if (prediction.failure_probability > 0.5) {
            prediction.expected_timing = FailureTiming::MID_PRINT;
            prediction.time_to_failure = std::chrono::minutes(30 + rng_() % 60);
        } else {
            prediction.expected_timing = FailureTiming::LATE;
            prediction.time_to_failure = std::chrono::minutes(60 + rng_() % 120);
        }
    }
    
    void generate_prevention_strategies(FailurePrediction& prediction) {
        auto failure_info = failure_modes_.find(prediction.primary_failure_mode);
        if (failure_info == failure_modes_.end()) return;
        
        const auto& prevention_methods = failure_info->second.prevention_methods;
        
        for (const auto& method : prevention_methods) {
            FailurePrediction::PreventionStrategy strategy;
            strategy.strategy_name = method;
            strategy.strategy_type = "process_change";
            strategy.effectiveness = 0.6 + (rng_() % 30) * 0.01; // 60-90% effectiveness
            strategy.implementation_cost = (rng_() % 50) * 0.01; // 0-50% relative cost
            strategy.implementation_time = std::chrono::minutes(5 + rng_() % 25); // 5-30 minutes
            strategy.can_be_automated = (rng_() % 100) < 30; // 30% can be automated
            
            prediction.prevention_strategies.push_back(strategy);
        }
    }
    
    void generate_recovery_plans(FailurePrediction& prediction) {
        FailurePrediction::RecoveryPlan plan;
        plan.plan_name = "Standard Recovery for " + failure_mode_to_string(prediction.primary_failure_mode);
        
        switch (prediction.primary_failure_mode) {
            case FailureMode::LAYER_ADHESION_FAILURE:
                plan.can_continue_print = true;
                plan.requires_manual_intervention = false;
                plan.recovery_time = std::chrono::minutes(2);
                plan.success_probability = 0.8;
                plan.parameter_adjustments["nozzle_temperature"] = "5"; // Increase by 5°C
                plan.parameter_adjustments["print_speed"] = "-10"; // Reduce by 10%
                break;
                
            case FailureMode::WARPING:
                plan.can_continue_print = false;
                plan.requires_print_restart = true;
                plan.requires_manual_intervention = true;
                plan.recovery_time = std::chrono::minutes(15);
                plan.success_probability = 0.6;
                plan.parameter_adjustments["bed_temperature"] = "10"; // Increase by 10°C
                break;
                
            case FailureMode::STRINGING:
                plan.can_continue_print = true;
                plan.requires_manual_intervention = false;
                plan.recovery_time = std::chrono::minutes(1);
                plan.success_probability = 0.9;
                plan.parameter_adjustments["nozzle_temperature"] = "-5"; // Decrease by 5°C
                plan.parameter_adjustments["retraction_distance"] = "2"; // Increase by 2mm
                break;
                
            default:
                plan.can_continue_print = false;
                plan.requires_manual_intervention = true;
                plan.recovery_time = std::chrono::minutes(10);
                plan.success_probability = 0.5;
                break;
        }
        
        prediction.recovery_plans.push_back(plan);
    }
    
    double calculate_physics_confidence(const GeometricRisks& geometric, 
                                      const ThermalRisks& thermal,
                                      const ProcessRisks& process) {
        double confidence = 0.8; // Base confidence
        
        // More complex geometry reduces confidence
        if (geometric.overhang_percentage > 0.4) confidence -= 0.1;
        if (geometric.thin_wall_percentage > 0.3) confidence -= 0.1;
        
        // Temperature instability reduces confidence
        if (thermal.temperature_instability > 5.0) confidence -= 0.2;
        
        return std::max(0.4, std::min(0.95, confidence));
    }
    
    struct MLInferenceResult {
        FailureMode predicted_failure_mode;
        double confidence;
        std::unordered_map<FailureMode, double> mode_probabilities;
        double model_confidence;
    };
    
    std::vector<double> extract_ml_features(const geometry::TriangleMesh& mesh,
                                          const core::MakoSlicingConfig& config,
                                          const std::string& material_name,
                                          const communication::PrinterSensorData& sensor_data) {
        std::vector<double> features;
        
        // Geometric features
        features.push_back(static_cast<double>(mesh.triangles.size()));
        features.push_back(static_cast<double>(mesh.vertices.size()));
        features.push_back(mesh.triangles.size() > 0 ? 
                          static_cast<double>(mesh.vertices.size()) / mesh.triangles.size() : 0.0);
        
        // Material encoding (simplified)
        if (material_name == "PLA") features.push_back(1.0);
        else if (material_name == "ABS") features.push_back(2.0);
        else if (material_name == "PETG") features.push_back(3.0);
        else features.push_back(0.0);
        
        // Sensor data features
        features.push_back(sensor_data.hotend_temperature);
        features.push_back(sensor_data.bed_temperature);
        features.push_back(sensor_data.current_speed);
        features.push_back(sensor_data.layer_adhesion_strength);
        
        return features;
    }
    
    MLInferenceResult simulate_ml_inference(const std::vector<double>& features) {
        MLInferenceResult result;
        
        // Simulate neural network inference
        std::uniform_real_distribution<double> prob_dist(0.0, 1.0);
        std::uniform_int_distribution<int> failure_dist(0, 10); // Select from common failures
        
        std::vector<FailureMode> common_failures = {
            FailureMode::LAYER_ADHESION_FAILURE,
            FailureMode::WARPING,
            FailureMode::STRINGING,
            FailureMode::POOR_SURFACE_FINISH,
            FailureMode::SUPPORT_STRUCTURE_FAILURE,
            FailureMode::HOTEND_CLOGGING,
            FailureMode::DIMENSIONAL_INACCURACY,
            FailureMode::LAYER_SHIFTING,
            FailureMode::FILAMENT_RUNOUT,
            FailureMode::BRIDGE_COLLAPSE,
            FailureMode::UNDER_EXTRUSION
        };
        
        // Generate probabilities for each failure mode
        std::vector<double> raw_probabilities;
        for (size_t i = 0; i < common_failures.size(); ++i) {
            raw_probabilities.push_back(prob_dist(rng_));
        }
        
        // Normalize probabilities
        double sum = std::accumulate(raw_probabilities.begin(), raw_probabilities.end(), 0.0);
        for (size_t i = 0; i < common_failures.size(); ++i) {
            if (sum > 0) {
                result.mode_probabilities[common_failures[i]] = raw_probabilities[i] / sum;
            }
        }
        
        // Find most likely failure mode
        auto max_prob = std::max_element(result.mode_probabilities.begin(), 
                                        result.mode_probabilities.end(),
                                        [](const auto& a, const auto& b) {
                                            return a.second < b.second;
                                        });
        
        if (max_prob != result.mode_probabilities.end()) {
            result.predicted_failure_mode = max_prob->first;
            result.confidence = max_prob->second;
        } else {
            result.predicted_failure_mode = FailureMode::POOR_SURFACE_FINISH;
            result.confidence = 0.2;
        }
        
        result.model_confidence = 0.75 + (rng_() % 20) * 0.01; // 75-95% model confidence
        
        return result;
    }
    
    struct HistoricalCase {
        geometry::TriangleMesh mesh;
        core::MakoSlicingConfig config;
        std::string material_name;
        FailureMode actual_failure_mode;
        bool failure_occurred;
    };
    
    std::vector<HistoricalCase> find_similar_historical_cases(
        const geometry::TriangleMesh& mesh,
        const core::MakoSlicingConfig& config,
        const std::string& material_name) {
        
        std::vector<HistoricalCase> similar_cases;
        
        // Simulate historical database lookup
        int num_similar = 5 + rng_() % 15; // 5-20 similar cases
        
        std::vector<FailureMode> possible_failures = {
            FailureMode::LAYER_ADHESION_FAILURE,
            FailureMode::WARPING,
            FailureMode::STRINGING,
            FailureMode::POOR_SURFACE_FINISH,
            FailureMode::SUPPORT_STRUCTURE_FAILURE
        };
        
        for (int i = 0; i < num_similar; ++i) {
            HistoricalCase case_data;
            case_data.mesh = mesh; // Simplified - same mesh for similarity
            case_data.config = config;
            case_data.material_name = material_name;
            
            // Randomly assign failure outcomes
            case_data.failure_occurred = (rng_() % 100) < 30; // 30% failure rate
            if (case_data.failure_occurred) {
                case_data.actual_failure_mode = possible_failures[rng_() % possible_failures.size()];
            } else {
                case_data.actual_failure_mode = FailureMode::UNKNOWN_FAILURE;
            }
            
            similar_cases.push_back(case_data);
        }
        
        return similar_cases;
    }
    
    std::string failure_mode_to_string(FailureMode mode) {
        switch (mode) {
            case FailureMode::LAYER_ADHESION_FAILURE: return "Layer Adhesion Failure";
            case FailureMode::WARPING: return "Warping";
            case FailureMode::STRINGING: return "Stringing";
            case FailureMode::POOR_SURFACE_FINISH: return "Poor Surface Finish";
            case FailureMode::SUPPORT_STRUCTURE_FAILURE: return "Support Structure Failure";
            case FailureMode::HOTEND_CLOGGING: return "Hotend Clogging";
            case FailureMode::DIMENSIONAL_INACCURACY: return "Dimensional Inaccuracy";
            case FailureMode::LAYER_SHIFTING: return "Layer Shifting";
            case FailureMode::FILAMENT_RUNOUT: return "Filament Runout";
            case FailureMode::BRIDGE_COLLAPSE: return "Bridge Collapse";
            case FailureMode::UNDER_EXTRUSION: return "Under Extrusion";
            default: return "Unknown Failure";
        }
    }
};

FailurePredictionEngine::FailurePredictionEngine(const EngineConfig& config)
    : pimpl_(std::make_unique<Impl>()), config_(config) {
    
    utils::log_info("FailurePredictionEngine", "Initializing failure prediction engine");
    
    // Initialize failure mode database
    for (const auto& [mode, info] : pimpl_->failure_modes_) {
        FailureModeAnalysis analysis;
        analysis.failure_mode = mode;
        analysis.failure_description = info.description;
        analysis.typical_causes = info.typical_causes;
        analysis.symptoms = info.symptoms;
        analysis.prevention_methods = info.prevention_methods;
        analysis.detection_methods = info.detection_methods;
        
        // Set statistical information (simulated)
        analysis.frequency_in_database = 0.05 + (std::rand() % 15) * 0.01; // 5-20%
        analysis.average_severity_score = 0.5 + (std::rand() % 50) * 0.01; // 0.5-1.0
        analysis.average_time_to_failure = std::chrono::minutes(30 + std::rand() % 180); // 30-210 min
        
        failure_mode_database_[mode] = analysis;
    }
}

FailurePredictionEngine::~FailurePredictionEngine() {
    shutdown_requested_ = true;
    
    for (auto& thread : monitoring_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

FailurePrediction FailurePredictionEngine::predict_print_failure(
    const geometry::TriangleMesh& mesh,
    const core::MakoSlicingConfig& config,
    const std::string& material_name,
    const communication::PrinterSensorData& current_sensor_data,
    const communication::PrinterProfile& printer_profile) const {
    
    utils::PerformanceTimer timer;
    
    utils::log_info("FailurePredictionEngine", 
                    "Predicting failure for mesh with " + std::to_string(mesh.triangles.size()) + 
                    " triangles, material: " + material_name);
    
    std::vector<FailurePrediction> individual_predictions;
    
    // Physics-based prediction
    if (config_.enable_physics_based_models) {
        auto physics_pred = pimpl_->generate_physics_based_prediction(mesh, config, material_name, current_sensor_data);
        individual_predictions.push_back(physics_pred);
    }
    
    // ML-based prediction
    if (config_.enable_ml_predictions && neural_optimizer_) {
        auto ml_pred = pimpl_->generate_ml_based_prediction(mesh, config, material_name, current_sensor_data);
        individual_predictions.push_back(ml_pred);
    }
    
    // Statistical prediction
    if (config_.enable_statistical_analysis) {
        auto stat_pred = pimpl_->generate_statistical_prediction(mesh, config, material_name, current_sensor_data);
        individual_predictions.push_back(stat_pred);
    }
    
    // Ensemble prediction (combine multiple methods)
    FailurePrediction final_prediction;
    if (individual_predictions.size() > 1) {
        final_prediction = ensemble_failure_prediction(individual_predictions);
    } else if (!individual_predictions.empty()) {
        final_prediction = individual_predictions[0];
    } else {
        // Fallback prediction
        final_prediction.prediction_id = pimpl_->generate_prediction_id();
        final_prediction.prediction_timestamp = std::chrono::system_clock::now();
        final_prediction.primary_failure_mode = FailureMode::POOR_SURFACE_FINISH;
        final_prediction.failure_probability = 0.2;
        final_prediction.prediction_confidence = 0.5;
    }
    
    // Add material predictor insights if available
    if (material_predictor_) {
        enhance_prediction_with_material_insights(final_prediction, mesh, config, material_name);
    }
    
    double elapsed_ms = timer.elapsed_milliseconds();
    utils::log_info("FailurePredictionEngine", 
                    "Prediction completed in " + std::to_string(elapsed_ms) + "ms, " +
                    "primary failure: " + pimpl_->failure_mode_to_string(final_prediction.primary_failure_mode) +
                    ", probability: " + std::to_string(final_prediction.failure_probability));
    
    return final_prediction;
}

FailurePrediction FailurePredictionEngine::predict_ongoing_print_failure(
    const std::string& print_job_id,
    const std::vector<communication::PrinterSensorData>& sensor_history) const {
    
    if (sensor_history.empty()) {
        FailurePrediction empty_pred;
        empty_pred.prediction_id = pimpl_->generate_prediction_id();
        empty_pred.failure_probability = 0.1;
        return empty_pred;
    }
    
    FailurePrediction prediction;
    prediction.prediction_id = pimpl_->generate_prediction_id();
    prediction.prediction_timestamp = std::chrono::system_clock::now();
    
    // Analyze sensor trends
    auto trend_analysis = analyze_sensor_trends_for_prediction(sensor_history);
    
    // Determine failure modes based on trends
    std::unordered_map<FailureMode, double> failure_probabilities;
    
    if (trend_analysis.temperature_instability > 5.0) {
        failure_probabilities[FailureMode::LAYER_ADHESION_FAILURE] = 
            std::min(0.9, trend_analysis.temperature_instability / 15.0);
    }
    
    if (trend_analysis.quality_degradation > 0.3) {
        failure_probabilities[FailureMode::POOR_SURFACE_FINISH] = trend_analysis.quality_degradation;
    }
    
    if (trend_analysis.adhesion_decline > 0.4) {
        failure_probabilities[FailureMode::WARPING] = trend_analysis.adhesion_decline;
    }
    
    // Find primary failure mode
    auto primary_failure = std::max_element(failure_probabilities.begin(), failure_probabilities.end(),
                                          [](const auto& a, const auto& b) {
                                              return a.second < b.second;
                                          });
    
    if (primary_failure != failure_probabilities.end()) {
        prediction.primary_failure_mode = primary_failure->first;
        prediction.failure_probability = primary_failure->second;
    } else {
        prediction.primary_failure_mode = FailureMode::POOR_SURFACE_FINISH;
        prediction.failure_probability = 0.1;
    }
    
    prediction.failure_mode_probabilities = failure_probabilities;
    prediction.prediction_confidence = 0.8; // High confidence from real sensor data
    
    return prediction;
}

void FailurePredictionEngine::start_real_time_monitoring(const std::string& print_job_id,
                                                        const communication::PrinterProfile& printer_profile) {
    
    utils::log_info("FailurePredictionEngine", "Starting real-time monitoring for job: " + print_job_id);
    
    if (config_.enable_continuous_monitoring) {
        monitoring_threads_.emplace_back(&FailurePredictionEngine::real_time_monitoring_thread, 
                                       this, print_job_id);
    }
}

void FailurePredictionEngine::stop_real_time_monitoring(const std::string& print_job_id) {
    utils::log_info("FailurePredictionEngine", "Stopping real-time monitoring for job: " + print_job_id);
    
    // In a real implementation, would signal the specific monitoring thread to stop
    // For now, we'll use the global shutdown flag
}

void FailurePredictionEngine::update_sensor_data(const std::string& print_job_id,
                                                 const communication::PrinterSensorData& sensor_data) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    sensor_histories_[print_job_id].push_back(sensor_data);
    
    // Keep only recent history (last 1000 data points)
    auto& history = sensor_histories_[print_job_id];
    if (history.size() > 1000) {
        history.erase(history.begin());
    }
    
    // Check for immediate warnings
    if (config_.enable_early_warnings) {
        auto warnings = check_for_immediate_warnings(print_job_id, sensor_data);
        for (const auto& warning : warnings) {
            active_warnings_[print_job_id].push_back(warning);
            trigger_event(FailureEvent::WARNING_ISSUED, print_job_id, warning.warning_message);
        }
    }
}

std::vector<FailureWarning> FailurePredictionEngine::get_active_warnings(const std::string& print_job_id) const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    if (print_job_id.empty()) {
        // Return all warnings
        std::vector<FailureWarning> all_warnings;
        for (const auto& [job_id, warnings] : active_warnings_) {
            all_warnings.insert(all_warnings.end(), warnings.begin(), warnings.end());
        }
        return all_warnings;
    } else {
        auto it = active_warnings_.find(print_job_id);
        if (it != active_warnings_.end()) {
            return it->second;
        }
    }
    
    return {};
}

FailurePredictionEngine::RecoveryResult FailurePredictionEngine::attempt_automatic_recovery(
    const std::string& print_job_id,
    const FailureWarning& warning) {
    
    RecoveryResult result;
    result.recovery_attempted = true;
    
    if (!config_.enable_automatic_recovery || !warning.can_be_auto_corrected) {
        result.recovery_successful = false;
        result.recovery_log = "Automatic recovery not enabled or not applicable";
        return result;
    }
    
    utils::log_info("FailurePredictionEngine", 
                    "Attempting automatic recovery for warning: " + warning.warning_id);
    
    // Determine recovery parameters based on failure mode
    auto recovery_parameters = calculate_recovery_parameters(warning, {});
    
    if (!recovery_parameters.empty()) {
        // Apply parameter adjustments via printer interface
        bool success = apply_parameter_adjustments(print_job_id, recovery_parameters);
        
        result.recovery_successful = success;
        result.recovery_method_used = "Parameter adjustment";
        result.parameters_adjusted = recovery_parameters;
        result.recovery_time = std::chrono::minutes(2);
        
        if (success) {
            result.predicted_failure_probability_reduction = 0.3; // 30% reduction
            result.recovery_log = "Successfully adjusted parameters";
            trigger_event(FailureEvent::RECOVERY_SUCCESSFUL, print_job_id, warning.warning_id);
        } else {
            result.recovery_log = "Failed to apply parameter adjustments";
            trigger_event(FailureEvent::RECOVERY_FAILED, print_job_id, warning.warning_id);
        }
    }
    
    return result;
}

void FailurePredictionEngine::add_failure_case_to_database(
    const geometry::TriangleMesh& mesh,
    const core::MakoSlicingConfig& config,
    const std::string& material_name,
    FailureMode actual_failure_mode,
    const std::vector<communication::PrinterSensorData>& sensor_history,
    const std::string& failure_description) {
    
    utils::log_info("FailurePredictionEngine", 
                    "Adding failure case to database: " + pimpl_->failure_mode_to_string(actual_failure_mode));
    
    // Store the failure case for learning
    // In a real implementation, this would update the ML models and statistical databases
    
    // Update failure mode statistics
    auto it = failure_mode_database_.find(actual_failure_mode);
    if (it != failure_mode_database_.end()) {
        it->second.frequency_in_database += 0.01; // Small increment
    }
    
    // Trigger model retraining if we have enough new data
    if (config_.enable_online_learning) {
        static int new_cases_since_retrain = 0;
        new_cases_since_retrain++;
        
        if (new_cases_since_retrain >= config_.min_samples_for_learning) {
            retrain_prediction_models();
            new_cases_since_retrain = 0;
        }
    }
}

FailurePredictionEngine::FailureStatistics FailurePredictionEngine::get_prediction_statistics(
    std::chrono::system_clock::time_point start_date,
    std::chrono::system_clock::time_point end_date) const {
    
    FailureStatistics stats;
    
    // Analyze prediction history
    for (const auto& [prediction, was_correct] : prediction_history_) {
        if (start_date != std::chrono::system_clock::time_point{} && 
            prediction.prediction_timestamp < start_date) continue;
        if (end_date != std::chrono::system_clock::time_point{} && 
            prediction.prediction_timestamp > end_date) continue;
        
        stats.total_predictions_made++;
        
        if (was_correct) {
            stats.correct_predictions++;
        }
        
        // Analyze by failure mode
        stats.failure_mode_counts[prediction.primary_failure_mode]++;
    }
    
    // Calculate accuracy metrics
    if (stats.total_predictions_made > 0) {
        stats.overall_accuracy = static_cast<double>(stats.correct_predictions) / stats.total_predictions_made;
    }
    
    // Simulate additional statistics
    stats.failures_prevented = stats.correct_predictions / 2; // Assume 50% of correct predictions prevented failures
    stats.total_material_saved_kg = stats.failures_prevented * 0.5; // 500g per failure
    stats.total_time_saved_hours = stats.failures_prevented * 2.0; // 2 hours per failure
    stats.total_cost_saved_usd = stats.failures_prevented * 15.0; // $15 per failure
    
    return stats;
}

void FailurePredictionEngine::retrain_prediction_models() {
    utils::log_info("FailurePredictionEngine", "Retraining prediction models with new data");
    
    if (neural_optimizer_) {
        // In a real implementation, would retrain neural networks with new failure cases
        utils::log_info("FailurePredictionEngine", "Retraining neural network models");
    }
    
    if (rl_optimizer_) {
        // Update reinforcement learning models
        utils::log_info("FailurePredictionEngine", "Updating RL models");
    }
    
    trigger_event(FailureEvent::MODEL_RETRAINED, "", "Models updated with new data");
}

FailurePredictionEngine::FailureModeAnalysis FailurePredictionEngine::analyze_failure_mode(FailureMode mode) const {
    auto it = failure_mode_database_.find(mode);
    if (it != failure_mode_database_.end()) {
        return it->second;
    }
    
    // Return default analysis if not found
    FailureModeAnalysis default_analysis;
    default_analysis.failure_mode = mode;
    default_analysis.failure_description = "Unknown failure mode";
    return default_analysis;
}

// Internal methods implementation
FailurePrediction FailurePredictionEngine::ensemble_failure_prediction(
    const std::vector<FailurePrediction>& individual_predictions) const {
    
    if (individual_predictions.empty()) {
        return FailurePrediction{};
    }
    
    if (individual_predictions.size() == 1) {
        return individual_predictions[0];
    }
    
    FailurePrediction ensemble_prediction;
    ensemble_prediction.prediction_id = pimpl_->generate_prediction_id();
    ensemble_prediction.prediction_timestamp = std::chrono::system_clock::now();
    
    // Weighted ensemble based on confidence
    std::unordered_map<FailureMode, double> weighted_probabilities;
    double total_weight = 0.0;
    
    for (const auto& prediction : individual_predictions) {
        double weight = prediction.prediction_confidence;
        total_weight += weight;
        
        for (const auto& [mode, probability] : prediction.failure_mode_probabilities) {
            weighted_probabilities[mode] += probability * weight;
        }
    }
    
    // Normalize by total weight
    if (total_weight > 0) {
        for (auto& [mode, probability] : weighted_probabilities) {
            probability /= total_weight;
        }
    }
    
    ensemble_prediction.failure_mode_probabilities = weighted_probabilities;
    
    // Find primary failure mode
    auto primary_failure = std::max_element(weighted_probabilities.begin(), weighted_probabilities.end(),
                                          [](const auto& a, const auto& b) {
                                              return a.second < b.second;
                                          });
    
    if (primary_failure != weighted_probabilities.end()) {
        ensemble_prediction.primary_failure_mode = primary_failure->first;
        ensemble_prediction.failure_probability = primary_failure->second;
    }
    
    // Calculate ensemble confidence
    double confidence_sum = 0.0;
    for (const auto& prediction : individual_predictions) {
        confidence_sum += prediction.prediction_confidence;
    }
    ensemble_prediction.prediction_confidence = confidence_sum / individual_predictions.size();
    
    return ensemble_prediction;
}

struct SensorTrendAnalysis {
    double temperature_instability = 0.0;
    double quality_degradation = 0.0;
    double adhesion_decline = 0.0;
    double flow_inconsistency = 0.0;
};

SensorTrendAnalysis FailurePredictionEngine::analyze_sensor_trends_for_prediction(
    const std::vector<communication::PrinterSensorData>& sensor_history) const {
    
    SensorTrendAnalysis analysis;
    
    if (sensor_history.size() < 5) {
        return analysis; // Need at least 5 data points
    }
    
    // Analyze temperature stability
    std::vector<double> temperatures;
    std::vector<double> qualities;
    std::vector<double> adhesions;
    
    for (const auto& data : sensor_history) {
        temperatures.push_back(data.hotend_temperature);
        qualities.push_back(data.surface_roughness);
        adhesions.push_back(data.layer_adhesion_strength);
    }
    
    // Calculate standard deviation for temperature instability
    double temp_mean = std::accumulate(temperatures.begin(), temperatures.end(), 0.0) / temperatures.size();
    double temp_variance = 0.0;
    for (double temp : temperatures) {
        temp_variance += (temp - temp_mean) * (temp - temp_mean);
    }
    temp_variance /= temperatures.size();
    analysis.temperature_instability = std::sqrt(temp_variance);
    
    // Calculate quality degradation trend
    if (qualities.size() >= 10) {
        double recent_avg = 0.0, earlier_avg = 0.0;
        int recent_count = qualities.size() / 3; // Last third
        
        for (int i = qualities.size() - recent_count; i < static_cast<int>(qualities.size()); ++i) {
            recent_avg += qualities[i];
        }
        recent_avg /= recent_count;
        
        for (int i = 0; i < recent_count; ++i) {
            earlier_avg += qualities[i];
        }
        earlier_avg /= recent_count;
        
        analysis.quality_degradation = std::max(0.0, (recent_avg - earlier_avg) / 10.0); // Normalized
    }
    
    // Calculate adhesion decline
    if (adhesions.size() >= 5) {
        double initial_adhesion = adhesions[0];
        double current_adhesion = adhesions.back();
        analysis.adhesion_decline = std::max(0.0, initial_adhesion - current_adhesion);
    }
    
    return analysis;
}

void FailurePredictionEngine::real_time_monitoring_thread(const std::string& print_job_id) {
    utils::log_info("FailurePredictionEngine", "Real-time monitoring thread started for: " + print_job_id);
    
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(config_.sensor_monitoring_interval);
        
        try {
            std::lock_guard<std::mutex> lock(data_mutex_);
            
            auto history_it = sensor_histories_.find(print_job_id);
            if (history_it != sensor_histories_.end() && !history_it->second.empty()) {
                
                // Get recent sensor history
                const auto& sensor_history = history_it->second;
                
                // Analyze trends every prediction_update_interval
                static auto last_prediction_time = std::chrono::steady_clock::now();
                auto now = std::chrono::steady_clock::now();
                
                if (now - last_prediction_time >= config_.prediction_update_interval) {
                    analyze_sensor_trends(print_job_id, sensor_history);
                    last_prediction_time = now;
                }
            }
            
        } catch (const std::exception& e) {
            utils::log_error("FailurePredictionEngine", 
                           "Error in monitoring thread: " + std::string(e.what()));
        }
    }
    
    utils::log_info("FailurePredictionEngine", "Real-time monitoring thread ended for: " + print_job_id);
}

void FailurePredictionEngine::analyze_sensor_trends(const std::string& print_job_id,
                                                   const std::vector<communication::PrinterSensorData>& sensor_history) {
    
    if (sensor_history.size() < 10) return; // Need sufficient data
    
    auto trend_analysis = analyze_sensor_trends_for_prediction(sensor_history);
    
    // Generate warnings based on trends
    std::vector<FailureWarning> new_warnings;
    
    if (trend_analysis.temperature_instability > 5.0) {
        FailureWarning warning;
        warning.warning_id = pimpl_->generate_warning_id();
        warning.warning_timestamp = std::chrono::system_clock::now();
        warning.predicted_failure_mode = FailureMode::LAYER_ADHESION_FAILURE;
        warning.severity = FailureSeverity::QUALITY;
        warning.escalation_probability = trend_analysis.temperature_instability / 15.0;
        warning.level = FailureWarning::WarningLevel::WARNING;
        warning.warning_message = "Temperature instability detected";
        warning.recommended_actions.push_back("Check hotend PID tuning");
        warning.recommended_actions.push_back("Verify thermal settings");
        warning.can_be_auto_corrected = true;
        
        new_warnings.push_back(warning);
    }
    
    if (trend_analysis.quality_degradation > 0.5) {
        FailureWarning warning;
        warning.warning_id = pimpl_->generate_warning_id();
        warning.warning_timestamp = std::chrono::system_clock::now();
        warning.predicted_failure_mode = FailureMode::POOR_SURFACE_FINISH;
        warning.severity = FailureSeverity::COSMETIC;
        warning.escalation_probability = trend_analysis.quality_degradation;
        warning.level = FailureWarning::WarningLevel::NOTICE;
        warning.warning_message = "Surface quality degradation detected";
        warning.can_be_auto_corrected = true;
        
        new_warnings.push_back(warning);
    }
    
    // Store new warnings
    for (const auto& warning : new_warnings) {
        active_warnings_[print_job_id].push_back(warning);
        
        if (warning.level >= FailureWarning::WarningLevel::CRITICAL) {
            trigger_event(FailureEvent::CRITICAL_WARNING_ISSUED, print_job_id, warning.warning_message);
        } else {
            trigger_event(FailureEvent::WARNING_ISSUED, print_job_id, warning.warning_message);
        }
    }
}

std::vector<FailureWarning> FailurePredictionEngine::check_for_immediate_warnings(
    const std::string& print_job_id,
    const communication::PrinterSensorData& sensor_data) {
    
    std::vector<FailureWarning> warnings;
    
    // Temperature-based warnings
    if (sensor_data.hotend_temperature > 260.0) { // High temperature threshold
        FailureWarning warning;
        warning.warning_id = pimpl_->generate_warning_id();
        warning.warning_timestamp = std::chrono::system_clock::now();
        warning.predicted_failure_mode = FailureMode::STRINGING;
        warning.severity = FailureSeverity::QUALITY;
        warning.level = FailureWarning::WarningLevel::WARNING;
        warning.warning_message = "High nozzle temperature detected";
        warning.recommended_actions.push_back("Reduce nozzle temperature");
        warning.can_be_auto_corrected = true;
        
        warnings.push_back(warning);
    }
    
    // Quality-based warnings
    if (sensor_data.layer_adhesion_strength < 0.5) {
        FailureWarning warning;
        warning.warning_id = pimpl_->generate_warning_id();
        warning.warning_timestamp = std::chrono::system_clock::now();
        warning.predicted_failure_mode = FailureMode::LAYER_ADHESION_FAILURE;
        warning.severity = FailureSeverity::STRUCTURAL;
        warning.level = FailureWarning::WarningLevel::CRITICAL;
        warning.warning_message = "Poor layer adhesion detected";
        warning.recommended_actions.push_back("Increase nozzle temperature");
        warning.recommended_actions.push_back("Reduce print speed");
        warning.requires_immediate_action = true;
        
        warnings.push_back(warning);
    }
    
    return warnings;
}

std::unordered_map<std::string, double> FailurePredictionEngine::calculate_recovery_parameters(
    const FailureWarning& warning,
    const communication::PrinterSensorData& current_sensor_data) const {
    
    std::unordered_map<std::string, double> parameters;
    
    switch (warning.predicted_failure_mode) {
        case FailureMode::LAYER_ADHESION_FAILURE:
            parameters["nozzle_temperature"] = 5.0; // Increase by 5°C
            parameters["print_speed_multiplier"] = 0.9; // Reduce speed by 10%
            break;
            
        case FailureMode::STRINGING:
            parameters["nozzle_temperature"] = -5.0; // Decrease by 5°C
            parameters["retraction_distance"] = 2.0; // Increase retraction by 2mm
            break;
            
        case FailureMode::WARPING:
            parameters["bed_temperature"] = 10.0; // Increase bed temp by 10°C
            parameters["fan_speed"] = 0.5; // Reduce fan speed
            break;
            
        default:
            // Conservative adjustments
            parameters["print_speed_multiplier"] = 0.95;
            break;
    }
    
    return parameters;
}

bool FailurePredictionEngine::apply_parameter_adjustments(
    const std::string& print_job_id,
    const std::unordered_map<std::string, double>& adjustments) {
    
    if (!printer_interface_) {
        utils::log_warning("FailurePredictionEngine", "No printer interface available for parameter adjustment");
        return false;
    }
    
    // Apply adjustments via printer interface
    for (const auto& [parameter, adjustment] : adjustments) {
        try {
            if (parameter == "nozzle_temperature") {
                // Get current temperature and adjust
                auto current_data = printer_interface_->get_current_sensor_data(print_job_id);
                double new_temp = current_data.hotend_temperature + adjustment;
                printer_interface_->set_hotend_temperature(print_job_id, new_temp);
                
            } else if (parameter == "bed_temperature") {
                auto current_data = printer_interface_->get_current_sensor_data(print_job_id);
                double new_temp = current_data.bed_temperature + adjustment;
                printer_interface_->set_bed_temperature(print_job_id, new_temp);
                
            } else if (parameter == "print_speed_multiplier") {
                // This would require more complex integration with the printer interface
                utils::log_info("FailurePredictionEngine", 
                               "Speed adjustment requested: " + std::to_string(adjustment));
            }
            
        } catch (const std::exception& e) {
            utils::log_error("FailurePredictionEngine", 
                           "Failed to adjust parameter " + parameter + ": " + e.what());
            return false;
        }
    }
    
    return true;
}

void FailurePredictionEngine::enhance_prediction_with_material_insights(
    FailurePrediction& prediction,
    const geometry::TriangleMesh& mesh,
    const core::MakoSlicingConfig& config,
    const std::string& material_name) const {
    
    // Get material behavior prediction
    auto material_prediction = material_predictor_->predict_material_behavior(
        material_name, mesh, config);
    
    // Enhance failure prediction with material insights
    if (material_prediction.predicted_warping_risk > 0.5) {
        prediction.failure_mode_probabilities[FailureMode::WARPING] = 
            std::max(prediction.failure_mode_probabilities[FailureMode::WARPING], 
                    material_prediction.predicted_warping_risk);
    }
    
    if (material_prediction.predicted_stringing_tendency > 0.5) {
        prediction.failure_mode_probabilities[FailureMode::STRINGING] = 
            std::max(prediction.failure_mode_probabilities[FailureMode::STRINGING], 
                    material_prediction.predicted_stringing_tendency);
    }
    
    // Update primary failure mode if material prediction is stronger
    auto max_material_risk = std::max_element(prediction.failure_mode_probabilities.begin(),
                                             prediction.failure_mode_probabilities.end(),
                                             [](const auto& a, const auto& b) {
                                                 return a.second < b.second;
                                             });
    
    if (max_material_risk != prediction.failure_mode_probabilities.end() &&
        max_material_risk->second > prediction.failure_probability) {
        prediction.primary_failure_mode = max_material_risk->first;
        prediction.failure_probability = max_material_risk->second;
    }
}

std::string FailurePredictionEngine::generate_prediction_id() const {
    return pimpl_->generate_prediction_id();
}

std::string FailurePredictionEngine::generate_warning_id() const {
    return pimpl_->generate_warning_id();
}

void FailurePredictionEngine::trigger_event(FailureEvent event, const std::string& source_id, const std::string& data) {
    auto it = event_callbacks_.find(event);
    if (it != event_callbacks_.end() && it->second) {
        try {
            it->second(event, source_id, data);
        } catch (const std::exception& e) {
            utils::log_error("FailurePredictionEngine", 
                           "Error in event callback: " + std::string(e.what()));
        }
    }
}

void FailurePredictionEngine::integrate_printer_interface(
    std::shared_ptr<communication::RealTimePrinterInterface> printer_interface) {
    printer_interface_ = printer_interface;
    utils::log_info("FailurePredictionEngine", "Integrated printer interface for real-time control");
}

void FailurePredictionEngine::integrate_material_predictor(
    std::shared_ptr<prediction::MaterialPredictor> material_predictor) {
    material_predictor_ = material_predictor;
    utils::log_info("FailurePredictionEngine", "Integrated material predictor for enhanced predictions");
}

void FailurePredictionEngine::register_event_callback(FailureEvent event, EventCallback callback) {
    event_callbacks_[event] = callback;
}

// Utility functions implementation
namespace failure_utils {

std::string failure_mode_to_string(FailureMode mode) {
    switch (mode) {
        case FailureMode::LAYER_ADHESION_FAILURE: return "Layer Adhesion Failure";
        case FailureMode::LAYER_DELAMINATION: return "Layer Delamination";
        case FailureMode::WARPING: return "Warping";
        case FailureMode::STRINGING: return "Stringing";
        case FailureMode::SUPPORT_STRUCTURE_FAILURE: return "Support Structure Failure";
        case FailureMode::HOTEND_CLOGGING: return "Hotend Clogging";
        case FailureMode::POOR_SURFACE_FINISH: return "Poor Surface Finish";
        case FailureMode::DIMENSIONAL_INACCURACY: return "Dimensional Inaccuracy";
        case FailureMode::LAYER_SHIFTING: return "Layer Shifting";
        case FailureMode::FILAMENT_RUNOUT: return "Filament Runout";
        case FailureMode::BRIDGE_COLLAPSE: return "Bridge Collapse";
        case FailureMode::UNDER_EXTRUSION: return "Under Extrusion";
        case FailureMode::OVER_EXTRUSION: return "Over Extrusion";
        case FailureMode::TEMPERATURE_RUNAWAY: return "Temperature Runaway";
        default: return "Unknown Failure";
    }
}

FailureMode string_to_failure_mode(const std::string& mode_str) {
    if (mode_str == "Layer Adhesion Failure") return FailureMode::LAYER_ADHESION_FAILURE;
    if (mode_str == "Warping") return FailureMode::WARPING;
    if (mode_str == "Stringing") return FailureMode::STRINGING;
    if (mode_str == "Support Structure Failure") return FailureMode::SUPPORT_STRUCTURE_FAILURE;
    if (mode_str == "Poor Surface Finish") return FailureMode::POOR_SURFACE_FINISH;
    // Add more mappings as needed
    return FailureMode::UNKNOWN_FAILURE;
}

std::string failure_severity_to_string(FailureSeverity severity) {
    switch (severity) {
        case FailureSeverity::COSMETIC: return "Cosmetic";
        case FailureSeverity::QUALITY: return "Quality";
        case FailureSeverity::FUNCTIONAL: return "Functional";
        case FailureSeverity::STRUCTURAL: return "Structural";
        case FailureSeverity::SAFETY: return "Safety";
        case FailureSeverity::CATASTROPHIC: return "Catastrophic";
        default: return "Unknown";
    }
}

double calculate_overall_risk_score(const FailurePrediction& prediction) {
    double risk_score = prediction.failure_probability;
    
    // Weight by severity
    double severity_multiplier = 1.0;
    switch (prediction.severity) {
        case FailureSeverity::COSMETIC: severity_multiplier = 0.5; break;
        case FailureSeverity::QUALITY: severity_multiplier = 1.0; break;
        case FailureSeverity::FUNCTIONAL: severity_multiplier = 1.5; break;
        case FailureSeverity::STRUCTURAL: severity_multiplier = 2.0; break;
        case FailureSeverity::SAFETY: severity_multiplier = 3.0; break;
        case FailureSeverity::CATASTROPHIC: severity_multiplier = 4.0; break;
    }
    
    risk_score *= severity_multiplier;
    
    // Weight by timing urgency
    switch (prediction.expected_timing) {
        case FailureTiming::IMMEDIATE: risk_score *= 2.0; break;
        case FailureTiming::EARLY: risk_score *= 1.5; break;
        case FailureTiming::MID_PRINT: risk_score *= 1.0; break;
        case FailureTiming::LATE: risk_score *= 0.7; break;
        case FailureTiming::POST_PRINT: risk_score *= 0.3; break;
        case FailureTiming::LONG_TERM: risk_score *= 0.1; break;
    }
    
    return std::min(10.0, risk_score); // Cap at 10.0
}

std::string classify_risk_level(double risk_score) {
    if (risk_score < 1.0) return "Low";
    if (risk_score < 2.5) return "Medium";
    if (risk_score < 5.0) return "High";
    return "Critical";
}

bool detect_anomaly_in_sensor_data(const std::vector<communication::PrinterSensorData>& history,
                                  const std::string& sensor_name,
                                  double threshold_multiplier) {
    if (history.size() < 10) return false;
    
    // Extract sensor values (simplified - would need proper sensor value extraction)
    std::vector<double> values;
    for (const auto& data : history) {
        if (sensor_name == "temperature") {
            values.push_back(data.hotend_temperature);
        } else if (sensor_name == "bed_temperature") {
            values.push_back(data.bed_temperature);
        } else if (sensor_name == "layer_adhesion") {
            values.push_back(data.layer_adhesion_strength);
        }
    }
    
    if (values.empty()) return false;
    
    // Calculate mean and standard deviation
    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    double variance = 0.0;
    for (double value : values) {
        variance += (value - mean) * (value - mean);
    }
    variance /= values.size();
    double std_dev = std::sqrt(variance);
    
    // Check if recent values are anomalous
    double recent_value = values.back();
    return std::abs(recent_value - mean) > threshold_multiplier * std_dev;
}

std::string generate_failure_report(const FailurePrediction& prediction,
                                   const std::vector<communication::PrinterSensorData>& sensor_history) {
    std::stringstream report;
    
    report << "=== FAILURE PREDICTION REPORT ===" << std::endl;
    report << "Prediction ID: " << prediction.prediction_id << std::endl;
    report << "Timestamp: " << std::put_time(std::localtime(&std::chrono::system_clock::to_time_t(
        prediction.prediction_timestamp)), "%Y-%m-%d %H:%M:%S") << std::endl;
    report << std::endl;
    
    report << "PRIMARY FAILURE MODE: " << failure_mode_to_string(prediction.primary_failure_mode) << std::endl;
    report << "Failure Probability: " << std::fixed << std::setprecision(1) 
           << (prediction.failure_probability * 100) << "%" << std::endl;
    report << "Severity: " << failure_severity_to_string(prediction.severity) << std::endl;
    report << "Prediction Confidence: " << std::fixed << std::setprecision(1) 
           << (prediction.prediction_confidence * 100) << "%" << std::endl;
    report << std::endl;
    
    if (!prediction.prevention_strategies.empty()) {
        report << "PREVENTION STRATEGIES:" << std::endl;
        for (const auto& strategy : prediction.prevention_strategies) {
            report << "- " << strategy.strategy_name 
                   << " (Effectiveness: " << std::fixed << std::setprecision(0) 
                   << (strategy.effectiveness * 100) << "%)" << std::endl;
        }
        report << std::endl;
    }
    
    if (!prediction.recovery_plans.empty()) {
        report << "RECOVERY OPTIONS:" << std::endl;
        for (const auto& plan : prediction.recovery_plans) {
            report << "- " << plan.plan_name 
                   << " (Success Rate: " << std::fixed << std::setprecision(0) 
                   << (plan.success_probability * 100) << "%)" << std::endl;
        }
    }
    
    return report.str();
}

} // namespace failure_utils

} // namespace reliability
} // namespace mako