#include "predictive_analytics_engine.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <cmath>

namespace turbo_snail::analytics {

PredictiveAnalyticsEngine& PredictiveAnalyticsEngine::instance() {
    static PredictiveAnalyticsEngine instance;
    return instance;
}

PredictionResult PredictiveAnalyticsEngine::predict_print_outcome(
    const std::string& model_file_path,
    const std::unordered_map<std::string, double>& print_settings,
    const std::string& printer_profile,
    const std::string& material_profile,
    const std::unordered_map<std::string, double>& environmental_conditions) {
    
    PredictionResult result;
    
    // Extract features for prediction
    auto model_features = extract_model_features(model_file_path);
    auto settings_features = extract_settings_features(print_settings);
    auto env_features = extract_environmental_features(environmental_conditions);
    
    // Combine all features
    std::vector<double> combined_features;
    combined_features.insert(combined_features.end(), model_features.begin(), model_features.end());
    combined_features.insert(combined_features.end(), settings_features.begin(), settings_features.end());
    combined_features.insert(combined_features.end(), env_features.begin(), env_features.end());
    
    // Predict print time
    double predicted_time_hours = predict_print_time(combined_features);
    result.estimated_print_time = std::chrono::minutes(static_cast<int>(predicted_time_hours * 60));
    result.confidence_interval_minutes = predicted_time_hours * 60 * 0.15; // ±15% confidence
    
    // Predict material usage
    double layer_height = print_settings.count("layer_height") ? print_settings.at("layer_height") : 0.2;
    double infill_density = print_settings.count("infill_density") ? print_settings.at("infill_density") : 20.0;
    
    // Simplified material calculation (would be more complex in reality)
    result.material_usage_grams = (predicted_time_hours * 15.0) * (infill_density / 20.0);
    result.material_cost_estimate = result.material_usage_grams * 0.03; // $0.03 per gram
    
    // Predict quality metrics
    result.predicted_dimensional_accuracy = predict_quality_score(combined_features);
    result.predicted_surface_quality = std::max(0.7, result.predicted_dimensional_accuracy - 0.05);
    result.predicted_strength = std::max(0.8, result.predicted_dimensional_accuracy - 0.03);
    result.predicted_reliability = 1.0 - predict_failure_probability(combined_features);
    
    // Energy consumption estimation
    double hotend_power = 40.0; // Watts
    double bed_power = 200.0; // Watts  
    double motor_power = 100.0; // Watts
    result.energy_consumption_kwh = (hotend_power + bed_power + motor_power) * predicted_time_hours / 1000.0;
    
    // Critical success factors
    if (infill_density < 15.0) {
        result.critical_success_factors.push_back("Adequate infill for structural integrity");
    }
    if (print_settings.count("bed_temperature") && print_settings.at("bed_temperature") < 50.0) {
        result.critical_success_factors.push_back("Proper bed adhesion temperature");
    }
    result.critical_success_factors.push_back("Stable temperature control throughout print");
    result.critical_success_factors.push_back("Proper first layer calibration");
    
    return result;
}

FailurePrediction PredictiveAnalyticsEngine::predict_failure_scenarios(
    const std::string& model_file_path,
    const std::unordered_map<std::string, double>& print_settings,
    const std::string& printer_profile,
    const std::string& material_profile) {
    
    FailurePrediction prediction;
    
    // Extract features for failure prediction
    auto features = extract_settings_features(print_settings);
    
    // Overall failure probability
    prediction.failure_probability = predict_failure_probability(features);
    
    // Time-based failure analysis
    double print_time_hours = predict_print_time(features);
    prediction.earliest_failure_time = std::chrono::minutes(static_cast<int>(print_time_hours * 60 * 0.1)); // 10% into print
    prediction.most_likely_failure_time = std::chrono::minutes(static_cast<int>(print_time_hours * 60 * 0.3)); // 30% into print
    
    // Specific failure mode analysis
    double bed_temp = print_settings.count("bed_temperature") ? print_settings.at("bed_temperature") : 60.0;
    double hotend_temp = print_settings.count("hotend_temperature") ? print_settings.at("hotend_temperature") : 210.0;
    double layer_height = print_settings.count("layer_height") ? print_settings.at("layer_height") : 0.2;
    
    // Bed adhesion failure
    if (bed_temp < 55.0) {
        prediction.failure_mode_probabilities["bed_adhesion_failure"] = 0.25;
    } else {
        prediction.failure_mode_probabilities["bed_adhesion_failure"] = 0.05;
    }
    
    // Temperature issues
    if (hotend_temp > 240.0 || hotend_temp < 180.0) {
        prediction.failure_mode_probabilities["temperature_issues"] = 0.2;
    } else {
        prediction.failure_mode_probabilities["temperature_issues"] = 0.03;
    }
    
    // Layer adhesion problems
    if (layer_height > 0.35) {
        prediction.failure_mode_probabilities["layer_adhesion_failure"] = 0.15;
    } else {
        prediction.failure_mode_probabilities["layer_adhesion_failure"] = 0.02;
    }
    
    // Determine most likely failure mode
    auto max_failure = std::max_element(
        prediction.failure_mode_probabilities.begin(),
        prediction.failure_mode_probabilities.end(),
        [](const auto& a, const auto& b) { return a.second < b.second; }
    );
    
    if (max_failure != prediction.failure_mode_probabilities.end()) {
        prediction.most_likely_failure_mode = max_failure->first;
    }
    
    // Generate failure indicators and prevention measures
    if (prediction.failure_probability > 0.2) {
        prediction.failure_indicators.push_back("Monitor first layer adhesion closely");
        prediction.failure_indicators.push_back("Watch for temperature fluctuations");
        prediction.preventive_measures.push_back("Increase bed temperature by 5°C");
        prediction.preventive_measures.push_back("Reduce print speed for critical areas");
        prediction.requires_continuous_monitoring = true;
    }
    
    return prediction;
}

RealTimePrediction PredictiveAnalyticsEngine::update_predictions(
    const std::unordered_map<std::string, double>& current_sensor_data,
    int current_layer,
    const std::chrono::minutes& elapsed_time) {
    
    RealTimePrediction prediction;
    
    // Analyze current progress vs expected
    double expected_layer_time = 2.5; // minutes per layer (simplified)
    double actual_layer_time = elapsed_time.count() / static_cast<double>(current_layer);
    
    prediction.remaining_time = std::chrono::minutes(
        static_cast<int>((100 - current_layer) * actual_layer_time)
    );
    
    // Update total time estimate
    prediction.revised_total_time = elapsed_time + prediction.remaining_time;
    
    // Analyze sensor data for risk assessment
    prediction.current_failure_risk = 0.05; // Base risk
    
    if (current_sensor_data.count("hotend_temp") && current_sensor_data.count("target_hotend_temp")) {
        double temp_diff = std::abs(current_sensor_data.at("hotend_temp") - current_sensor_data.at("target_hotend_temp"));
        if (temp_diff > 5.0) {
            prediction.current_failure_risk += 0.1;
            prediction.emerging_risks.push_back("Temperature instability detected");
        }
    }
    
    // Determine print phase
    if (current_layer <= 5) {
        prediction.current_print_phase = "initial_layers";
    } else if (current_layer <= 20) {
        prediction.current_print_phase = "base_structure";
    } else {
        prediction.current_print_phase = "main_body";
    }
    
    // Quality trajectory analysis
    if (prediction.current_failure_risk < 0.1) {
        prediction.quality_trajectory = 0.95;
    } else if (prediction.current_failure_risk < 0.2) {
        prediction.quality_trajectory = 0.85;
    } else {
        prediction.quality_trajectory = 0.75;
        prediction.requires_user_intervention = true;
        prediction.mitigation_actions.push_back("Check temperature stability");
        prediction.mitigation_actions.push_back("Verify bed adhesion");
    }
    
    return prediction;
}

OptimizationAnalysis PredictiveAnalyticsEngine::analyze_optimization_opportunities(
    const std::vector<PredictionResult>& recent_prints,
    const std::string& optimization_goal) {
    
    OptimizationAnalysis analysis;
    
    if (recent_prints.empty()) {
        analysis.current_efficiency_score = 0.8; // Default assumption
        return analysis;
    }
    
    // Calculate current efficiency metrics
    double avg_reliability = 0.0;
    double avg_accuracy = 0.0;
    double avg_surface_quality = 0.0;
    
    for (const auto& print : recent_prints) {
        avg_reliability += print.predicted_reliability;
        avg_accuracy += print.predicted_dimensional_accuracy;
        avg_surface_quality += print.predicted_surface_quality;
    }
    
    size_t num_prints = recent_prints.size();
    avg_reliability /= num_prints;
    avg_accuracy /= num_prints;
    avg_surface_quality /= num_prints;
    
    analysis.current_efficiency_score = (avg_reliability + avg_accuracy + avg_surface_quality) / 3.0;
    
    // Identify optimization opportunities based on goal
    if (optimization_goal == "speed") {
        analysis.potential_time_savings_percent = 15.0;
        analysis.parameter_optimization_impact.emplace_back("print_speed", 0.2);
        analysis.parameter_optimization_impact.emplace_back("layer_height", 0.15);
        analysis.quick_wins.push_back("Increase print speed by 20% for non-critical areas");
        analysis.quick_wins.push_back("Use larger layer heights where appropriate");
    } else if (optimization_goal == "quality") {
        analysis.potential_quality_improvement = 12.0;
        analysis.parameter_optimization_impact.emplace_back("layer_height", -0.1);
        analysis.parameter_optimization_impact.emplace_back("infill_density", 0.05);
        analysis.quick_wins.push_back("Reduce layer height for detailed areas");
        analysis.quick_wins.push_back("Increase infill density for structural components");
    } else { // balanced
        analysis.potential_time_savings_percent = 8.0;
        analysis.potential_quality_improvement = 6.0;
        analysis.quick_wins.push_back("Optimize speed/quality balance for each print region");
        analysis.quick_wins.push_back("Use adaptive layer heights");
    }
    
    // Generate workflow improvements
    analysis.workflow_improvements.push_back("Pre-heat bed and nozzle simultaneously");
    analysis.workflow_improvements.push_back("Use print queue optimization for batch jobs");
    analysis.workflow_improvements.push_back("Implement automatic first layer calibration");
    
    return analysis;
}

BusinessAnalytics PredictiveAnalyticsEngine::generate_business_analytics(
    const std::vector<PredictionResult>& print_history,
    const std::unordered_map<std::string, double>& cost_parameters) {
    
    BusinessAnalytics analytics;
    
    if (print_history.empty()) return analytics;
    
    // Calculate financial metrics
    double avg_material_cost = 0.0;
    double avg_energy_cost = 0.0;
    double avg_print_time_hours = 0.0;
    
    double energy_rate_per_kwh = cost_parameters.count("energy_rate") ? cost_parameters.at("energy_rate") : 0.12;
    
    for (const auto& print : print_history) {
        avg_material_cost += print.material_cost_estimate;
        avg_energy_cost += print.energy_consumption_kwh * energy_rate_per_kwh;
        avg_print_time_hours += print.estimated_print_time.count() / 60.0;
    }
    
    size_t num_prints = print_history.size();
    avg_material_cost /= num_prints;
    avg_energy_cost /= num_prints;
    avg_print_time_hours /= num_prints;
    
    analytics.material_cost_per_gram = avg_material_cost / (avg_material_cost / 0.03); // Reverse calculate
    analytics.cost_per_hour = (avg_material_cost + avg_energy_cost) / avg_print_time_hours;
    
    // Assume pricing parameters
    double selling_price_per_hour = cost_parameters.count("hourly_rate") ? cost_parameters.at("hourly_rate") : 25.0;
    analytics.revenue_per_print = selling_price_per_hour * avg_print_time_hours;
    analytics.profit_margin_percent = ((analytics.revenue_per_print - (avg_material_cost + avg_energy_cost)) / analytics.revenue_per_print) * 100.0;
    
    // Capacity analysis
    double hours_per_day = cost_parameters.count("operating_hours") ? cost_parameters.at("operating_hours") : 16.0;
    analytics.prints_per_day_optimal = static_cast<int>(hours_per_day / avg_print_time_hours);
    analytics.prints_per_day_current = static_cast<int>(analytics.prints_per_day_optimal * 0.7); // 70% utilization assumption
    analytics.printer_utilization_percent = 70.0;
    
    // ROI analysis
    double annual_savings = (analytics.revenue_per_print - analytics.cost_per_hour * avg_print_time_hours) * analytics.prints_per_day_current * 250; // 250 working days
    analytics.expected_annual_savings = annual_savings;
    
    // Market insights
    analytics.demand_trend = "stable";
    analytics.popular_print_categories.push_back("Functional parts");
    analytics.popular_print_categories.push_back("Prototypes");
    analytics.popular_print_categories.push_back("Custom tools");
    
    return analytics;
}

void PredictiveAnalyticsEngine::record_actual_outcome(
    const PredictionResult& prediction,
    const std::chrono::minutes& actual_print_time,
    double actual_quality_score,
    bool print_succeeded,
    const std::vector<std::string>& observed_issues) {
    
    // Store prediction vs actual for model improvement
    prediction_history_.push_back(prediction);
    
    // Calculate prediction accuracy
    double time_accuracy = 1.0 - std::abs(prediction.estimated_print_time.count() - actual_print_time.count()) / 
                          static_cast<double>(prediction.estimated_print_time.count());
    time_accuracy = std::max(0.0, time_accuracy);
    
    // Update model performance metrics
    current_model_performance_.prediction_accuracy_percent = 
        (current_model_performance_.prediction_accuracy_percent * 0.95) + (time_accuracy * 100.0 * 0.05);
    current_model_performance_.training_samples++;
    
    utils::Logger::info("Recorded print outcome - Time accuracy: " + std::to_string(time_accuracy * 100.0) + "%");
}

TrendAnalysis PredictiveAnalyticsEngine::analyze_performance_trends(const std::chrono::days& analysis_period) const {
    TrendAnalysis analysis;
    
    // Generate sample trend data (would use actual historical data)
    int days = analysis_period.count();
    analysis.print_time_trend.resize(std::min(days, 30));
    analysis.quality_trend.resize(std::min(days, 30));
    analysis.failure_rate_trend.resize(std::min(days, 30));
    
    // Simulate improving trends
    for (size_t i = 0; i < analysis.print_time_trend.size(); ++i) {
        analysis.print_time_trend[i] = 100.0 - (i * 0.5); // Slightly improving print times
        analysis.quality_trend[i] = 85.0 + (i * 0.2); // Improving quality
        analysis.failure_rate_trend[i] = std::max(1.0, 8.0 - (i * 0.1)); // Decreasing failures
    }
    
    // Calculate trend direction
    if (analysis.quality_trend.size() >= 2) {
        double quality_slope = analysis.quality_trend.back() - analysis.quality_trend.front();
        if (quality_slope > 2.0) {
            analysis.performance_direction = "improving";
            analysis.trend_slope = quality_slope / analysis.quality_trend.size();
        } else if (quality_slope > -2.0) {
            analysis.performance_direction = "stable";
            analysis.trend_slope = 0.0;
        } else {
            analysis.performance_direction = "declining";
            analysis.trend_slope = quality_slope / analysis.quality_trend.size();
        }
    }
    
    analysis.trend_confidence = 0.85;
    analysis.estimated_maintenance_due = std::chrono::days{45};
    
    analysis.improvement_opportunities.push_back("Consistent quality gains over time");
    analysis.improvement_opportunities.push_back("Print time optimization showing results");
    
    return analysis;
}

// Helper methods
std::vector<double> PredictiveAnalyticsEngine::extract_model_features(const std::string& model_file_path) {
    std::vector<double> features;
    
    // Simplified feature extraction (would parse actual model)
    features.push_back(model_file_path.length() > 50 ? 1.0 : 0.5); // Complexity indicator
    features.push_back(model_file_path.find("complex") != std::string::npos ? 0.8 : 0.3);
    features.push_back(0.6); // Default geometry complexity
    
    return features;
}

std::vector<double> PredictiveAnalyticsEngine::extract_settings_features(const std::unordered_map<std::string, double>& settings) {
    std::vector<double> features;
    
    features.push_back(settings.count("layer_height") ? settings.at("layer_height") : 0.2);
    features.push_back(settings.count("infill_density") ? settings.at("infill_density") / 100.0 : 0.2);
    features.push_back(settings.count("print_speed") ? settings.at("print_speed") / 100.0 : 0.5);
    features.push_back(settings.count("hotend_temperature") ? settings.at("hotend_temperature") / 250.0 : 0.84);
    
    return features;
}

double PredictiveAnalyticsEngine::predict_print_time(const std::vector<double>& feature_vector) {
    // Simplified time prediction model
    double base_time = 2.0; // hours
    
    for (size_t i = 0; i < feature_vector.size(); ++i) {
        base_time += feature_vector[i] * (0.5 + i * 0.1);
    }
    
    return std::max(0.5, base_time);
}

double PredictiveAnalyticsEngine::predict_quality_score(const std::vector<double>& feature_vector) {
    double base_quality = 0.85;
    
    // Layer height impact
    if (feature_vector.size() > 0) {
        base_quality += (0.3 - feature_vector[0]) * 0.2; // Thinner layers = better quality
    }
    
    // Infill impact
    if (feature_vector.size() > 1) {
        base_quality += feature_vector[1] * 0.1; // More infill = better quality
    }
    
    return std::min(0.99, std::max(0.5, base_quality));
}

double PredictiveAnalyticsEngine::predict_failure_probability(const std::vector<double>& feature_vector) {
    double base_risk = 0.05;
    
    // Simplified risk model
    for (size_t i = 0; i < feature_vector.size(); ++i) {
        if (feature_vector[i] > 0.8 || feature_vector[i] < 0.2) {
            base_risk += 0.02; // Extreme values increase risk
        }
    }
    
    return std::min(0.5, base_risk);
}

ModelPerformance PredictiveAnalyticsEngine::get_model_performance_metrics() const {
    return current_model_performance_;
}

} // namespace turbo_snail::analytics