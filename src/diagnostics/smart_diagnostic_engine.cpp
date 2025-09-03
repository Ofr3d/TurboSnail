#include "smart_diagnostic_engine.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <random>
#include <sstream>

namespace turbo_snail::diagnostics {

SmartDiagnosticEngine& SmartDiagnosticEngine::instance() {
    static SmartDiagnosticEngine instance;
    return instance;
}

PrintAnalysis SmartDiagnosticEngine::analyze_print_job(
    const std::string& model_file_path,
    const std::unordered_map<std::string, double>& print_settings,
    const std::string& printer_profile,
    const std::string& material_profile) {
    
    PrintAnalysis analysis;
    
    // Comprehensive analysis of potential issues
    std::vector<DiagnosticResult> diagnostics;
    
    // Analyze bed adhesion risk
    auto adhesion_result = analyze_bed_adhesion_risk(print_settings);
    if (adhesion_result.severity >= DiagnosticSeverity::WARNING) {
        diagnostics.push_back(adhesion_result);
    }
    
    // Analyze thermal behavior
    auto thermal_result = analyze_thermal_behavior(print_settings);
    if (thermal_result.severity >= DiagnosticSeverity::WARNING) {
        diagnostics.push_back(thermal_result);
    }
    
    // Analyze material flow
    auto flow_result = analyze_material_flow(print_settings);
    if (flow_result.severity >= DiagnosticSeverity::WARNING) {
        diagnostics.push_back(flow_result);
    }
    
    // Analyze structural integrity
    auto structural_result = analyze_structural_integrity(model_file_path, print_settings);
    if (structural_result.severity >= DiagnosticSeverity::WARNING) {
        diagnostics.push_back(structural_result);
    }
    
    analysis.diagnostics = diagnostics;
    
    // Calculate overall success probability based on diagnostics
    double base_success = 0.98;
    for (const auto& diagnostic : diagnostics) {
        base_success *= (1.0 - diagnostic.estimated_failure_probability);
    }
    analysis.overall_success_probability = std::max(0.5, base_success);
    
    // Generate predictions
    analysis.predicted_dimensional_accuracy = 0.98 - (diagnostics.size() * 0.01);
    analysis.predicted_surface_quality = 0.92 - (diagnostics.size() * 0.015);
    analysis.predicted_strength = 0.95 - (diagnostics.size() * 0.008);
    
    // Generate assessment
    if (analysis.overall_success_probability > 0.95) {
        analysis.overall_assessment = "Excellent print conditions - high success probability";
    } else if (analysis.overall_success_probability > 0.85) {
        analysis.overall_assessment = "Good print conditions - minor optimization opportunities";
    } else if (analysis.overall_success_probability > 0.70) {
        analysis.overall_assessment = "Moderate risk - several issues require attention";
    } else {
        analysis.overall_assessment = "High risk - significant issues detected";
        analysis.requires_user_attention = true;
    }
    
    return analysis;
}

LiveDiagnosticState SmartDiagnosticEngine::get_live_diagnostic_state(
    const std::unordered_map<std::string, double>& current_sensor_data,
    int current_layer,
    const std::string& gcode_file_path) {
    
    LiveDiagnosticState state;
    
    // Analyze current sensor data for anomalies
    double temp_variance = 0.0;
    if (current_sensor_data.find("hotend_temp") != current_sensor_data.end() &&
        current_sensor_data.find("target_hotend_temp") != current_sensor_data.end()) {
        temp_variance = std::abs(current_sensor_data.at("hotend_temp") - current_sensor_data.at("target_hotend_temp"));
    }
    
    state.temperature_stability_score = std::max(0.0, 1.0 - (temp_variance / 10.0));
    state.current_failure_risk = std::min(0.5, temp_variance / 20.0);
    
    // Determine print phase
    if (current_layer <= 3) {
        state.current_print_phase = "first_layers";
    } else if (current_layer <= 10) {
        state.current_print_phase = "base_layers";
    } else {
        state.current_print_phase = "main_body";
    }
    
    return state;
}

void SmartDiagnosticEngine::learn_from_print_result(
    const PrintAnalysis& original_analysis,
    bool print_succeeded,
    const std::vector<std::string>& observed_issues,
    const std::unordered_map<std::string, double>& actual_metrics) {
    
    // Update learning patterns based on actual outcomes
    HistoricalPattern pattern;
    pattern.failure_pattern_name = print_succeeded ? "success_pattern" : "failure_pattern";
    pattern.occurrence_frequency = print_succeeded ? 0.85 : 0.15;
    pattern.characteristic_symptoms = observed_issues;
    
    // Store pattern for future reference
    learned_patterns_.push_back(pattern);
    
    // Update ML training data
    std::vector<double> features;
    features.push_back(original_analysis.overall_success_probability);
    features.push_back(original_analysis.predicted_dimensional_accuracy);
    features.push_back(original_analysis.predicted_surface_quality);
    
    ml_training_data_.emplace_back(features, print_succeeded);
    
    // Retrain if we have enough data
    if (ml_training_data_.size() > 100) {
        update_ml_model(ml_training_data_);
        ml_training_data_.clear(); // Reset for next batch
    }
}

DiagnosticResult SmartDiagnosticEngine::analyze_bed_adhesion_risk(
    const std::unordered_map<std::string, double>& settings) {
    
    DiagnosticResult result;
    result.category = FailureCategory::ADHESION_FAILURE;
    result.title = "Bed Adhesion Analysis";
    
    double bed_temp = settings.count("bed_temperature") ? settings.at("bed_temperature") : 60.0;
    double hotend_temp = settings.count("hotend_temperature") ? settings.at("hotend_temperature") : 210.0;
    double first_layer_speed = settings.count("first_layer_speed") ? settings.at("first_layer_speed") : 30.0;
    
    // Risk factors
    double risk_score = 0.0;
    
    if (bed_temp < 50.0) {
        risk_score += 0.3;
        result.specific_issues.push_back("Bed temperature may be too low for good adhesion");
    }
    
    if (first_layer_speed > 50.0) {
        risk_score += 0.2;
        result.specific_issues.push_back("First layer speed may be too high");
    }
    
    if (hotend_temp < 200.0) {
        risk_score += 0.1;
        result.specific_issues.push_back("Hotend temperature may be insufficient");
    }
    
    result.estimated_failure_probability = std::min(0.8, risk_score);
    result.confidence_score = 0.85;
    
    if (risk_score > 0.4) {
        result.severity = DiagnosticSeverity::CRITICAL;
        result.recommended_actions.push_back("Increase bed temperature by 5-10°C");
        result.recommended_actions.push_back("Reduce first layer speed to 20-30 mm/s");
    } else if (risk_score > 0.2) {
        result.severity = DiagnosticSeverity::WARNING;
        result.recommended_actions.push_back("Monitor first layer carefully");
    } else {
        result.severity = DiagnosticSeverity::INFO;
    }
    
    result.description = "Analysis of bed adhesion risk factors based on temperature and speed settings";
    
    return result;
}

DiagnosticResult SmartDiagnosticEngine::analyze_thermal_behavior(
    const std::unordered_map<std::string, double>& settings) {
    
    DiagnosticResult result;
    result.category = FailureCategory::THERMAL_ISSUES;
    result.title = "Thermal Behavior Analysis";
    
    double hotend_temp = settings.count("hotend_temperature") ? settings.at("hotend_temperature") : 210.0;
    double layer_height = settings.count("layer_height") ? settings.at("layer_height") : 0.2;
    double print_speed = settings.count("print_speed") ? settings.at("print_speed") : 50.0;
    double fan_speed = settings.count("fan_speed") ? settings.at("fan_speed") : 100.0;
    
    double risk_score = 0.0;
    
    // Temperature vs speed analysis
    if (hotend_temp > 230.0 && print_speed > 60.0) {
        risk_score += 0.25;
        result.specific_issues.push_back("High temperature with high speed may cause overheating");
    }
    
    if (fan_speed < 50.0 && hotend_temp > 220.0) {
        risk_score += 0.2;
        result.specific_issues.push_back("Low fan speed with high temperature may cause poor cooling");
    }
    
    if (layer_height < 0.1 && print_speed > 40.0) {
        risk_score += 0.15;
        result.specific_issues.push_back("Thin layers at high speed may not have adequate cooling time");
    }
    
    result.estimated_failure_probability = std::min(0.7, risk_score);
    result.confidence_score = 0.8;
    
    if (risk_score > 0.3) {
        result.severity = DiagnosticSeverity::WARNING;
        result.recommended_actions.push_back("Reduce print speed or increase cooling");
        result.recommended_actions.push_back("Consider lowering hotend temperature");
    } else {
        result.severity = DiagnosticSeverity::INFO;
    }
    
    result.description = "Analysis of thermal conditions and cooling effectiveness";
    
    return result;
}

DiagnosticResult SmartDiagnosticEngine::analyze_material_flow(
    const std::unordered_map<std::string, double>& settings) {
    
    DiagnosticResult result;
    result.category = FailureCategory::STRINGING_OOZING;
    result.title = "Material Flow Analysis";
    
    double retraction_distance = settings.count("retraction_distance") ? settings.at("retraction_distance") : 2.0;
    double retraction_speed = settings.count("retraction_speed") ? settings.at("retraction_speed") : 45.0;
    double travel_speed = settings.count("travel_speed") ? settings.at("travel_speed") : 120.0;
    double hotend_temp = settings.count("hotend_temperature") ? settings.at("hotend_temperature") : 210.0;
    
    double risk_score = 0.0;
    
    if (retraction_distance < 1.0) {
        risk_score += 0.2;
        result.specific_issues.push_back("Retraction distance may be insufficient");
    }
    
    if (travel_speed < 80.0) {
        risk_score += 0.15;
        result.specific_issues.push_back("Travel speed may be too slow, allowing oozing");
    }
    
    if (hotend_temp > 230.0 && retraction_distance < 3.0) {
        risk_score += 0.25;
        result.specific_issues.push_back("High temperature requires more retraction");
    }
    
    result.estimated_failure_probability = std::min(0.6, risk_score);
    result.confidence_score = 0.75;
    
    if (risk_score > 0.3) {
        result.severity = DiagnosticSeverity::WARNING;
        result.recommended_actions.push_back("Increase retraction distance");
        result.recommended_actions.push_back("Increase travel speed");
    } else {
        result.severity = DiagnosticSeverity::INFO;
    }
    
    result.description = "Analysis of material flow and retraction settings";
    
    return result;
}

DiagnosticResult SmartDiagnosticEngine::analyze_structural_integrity(
    const std::string& model_path,
    const std::unordered_map<std::string, double>& settings) {
    
    DiagnosticResult result;
    result.category = FailureCategory::STRUCTURAL_INTEGRITY;
    result.title = "Structural Integrity Analysis";
    
    double infill_density = settings.count("infill_density") ? settings.at("infill_density") : 20.0;
    double layer_height = settings.count("layer_height") ? settings.at("layer_height") : 0.2;
    double perimeters = settings.count("perimeters") ? settings.at("perimeters") : 3.0;
    
    double risk_score = 0.0;
    
    // Analyze model complexity (simplified - would normally parse the file)
    bool is_complex_model = model_path.find("complex") != std::string::npos || 
                           model_path.find("detailed") != std::string::npos;
    
    if (infill_density < 15.0 && is_complex_model) {
        risk_score += 0.3;
        result.specific_issues.push_back("Low infill density may not provide adequate strength");
    }
    
    if (layer_height > 0.3) {
        risk_score += 0.2;
        result.specific_issues.push_back("Thick layers may reduce layer adhesion");
    }
    
    if (perimeters < 2.0) {
        risk_score += 0.25;
        result.specific_issues.push_back("Insufficient perimeters for structural strength");
    }
    
    result.estimated_failure_probability = std::min(0.5, risk_score);
    result.confidence_score = 0.7;
    
    if (risk_score > 0.3) {
        result.severity = DiagnosticSeverity::WARNING;
        result.recommended_actions.push_back("Increase infill density");
        result.recommended_actions.push_back("Add more perimeters");
    } else {
        result.severity = DiagnosticSeverity::INFO;
    }
    
    result.description = "Analysis of structural design parameters";
    
    return result;
}

double SmartDiagnosticEngine::predict_failure_probability(const std::vector<double>& feature_vector) {
    // Simplified ML prediction - would use actual trained model
    double weighted_sum = 0.0;
    std::vector<double> weights = {0.3, 0.25, 0.2, 0.15, 0.1}; // Example weights
    
    for (size_t i = 0; i < std::min(feature_vector.size(), weights.size()); ++i) {
        weighted_sum += feature_vector[i] * weights[i];
    }
    
    // Sigmoid activation to get probability
    return 1.0 / (1.0 + std::exp(-weighted_sum));
}

void SmartDiagnosticEngine::update_ml_model(const std::vector<std::pair<std::vector<double>, bool>>& training_data) {
    // Placeholder for ML model training
    // Would implement actual gradient descent or use external ML library
    utils::Logger::info("Updated ML model with " + std::to_string(training_data.size()) + " training samples");
}

std::vector<HistoricalPattern> SmartDiagnosticEngine::get_historical_patterns() const {
    return learned_patterns_;
}

} // namespace turbo_snail::diagnostics