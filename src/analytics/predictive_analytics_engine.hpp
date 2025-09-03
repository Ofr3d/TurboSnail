#ifndef TURBO_SNAIL_PREDICTIVE_ANALYTICS_ENGINE_HPP
#define TURBO_SNAIL_PREDICTIVE_ANALYTICS_ENGINE_HPP

#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <chrono>
#include <functional>

namespace turbo_snail::analytics {

/**
 * @brief Advanced predictive analytics for print optimization and failure prevention
 * 
 * Features:
 * - Machine learning-based print time and quality prediction
 * - Failure prediction with early warning system
 * - Material usage optimization and waste reduction
 * - Performance trend analysis and capacity planning
 * - Cost analysis and ROI optimization for commercial printing
 * - Real-time adaptation based on environmental conditions
 */
class PredictiveAnalyticsEngine {
public:
    struct PredictionResult {
        // Core predictions
        std::chrono::minutes estimated_print_time{0};
        double confidence_interval_minutes = 0.0;    // ±minutes uncertainty
        double material_usage_grams = 0.0;
        double material_cost_estimate = 0.0;
        
        // Quality predictions
        double predicted_dimensional_accuracy = 0.98; // 0-1
        double predicted_surface_quality = 0.90;     // 0-1
        double predicted_strength = 0.95;            // 0-1
        double predicted_reliability = 0.92;         // 0-1, probability of success
        
        // Advanced metrics
        double energy_consumption_kwh = 0.0;
        double wear_impact_on_printer = 0.0;         // 0-1, how much this print wears the printer
        std::vector<std::string> critical_success_factors; // What must go right
        std::vector<std::string> risk_mitigation_actions;  // What to monitor
    };

    struct FailurePrediction {
        double failure_probability = 0.05;          // 0-1, overall failure chance
        std::chrono::minutes earliest_failure_time{0}; // When failure might start
        std::chrono::minutes most_likely_failure_time{0}; // Peak failure risk time
        
        // Failure mode analysis
        std::unordered_map<std::string, double> failure_mode_probabilities; // Mode -> probability
        std::string most_likely_failure_mode;
        std::vector<std::string> failure_indicators;    // What to watch for
        
        // Prevention strategies
        std::vector<std::string> preventive_measures;   // Actions to reduce risk
        std::unordered_map<std::string, double> parameter_sensitivity; // How sensitive to each param
        bool requires_continuous_monitoring = false;    // Needs active watching
    };

    struct TrendAnalysis {
        // Performance trends over time
        std::vector<double> print_time_trend;          // Historical print times
        std::vector<double> quality_trend;             // Historical quality scores
        std::vector<double> failure_rate_trend;        // Historical failure rates
        std::vector<std::chrono::system_clock::time_point> trend_timestamps;
        
        // Trend indicators
        std::string performance_direction;              // "improving", "stable", "declining"
        double trend_slope = 0.0;                      // Rate of change (positive = improving)
        double trend_confidence = 0.9;                 // 0-1, confidence in trend analysis
        
        // Predictive insights
        std::chrono::days estimated_maintenance_due{30}; // When maintenance might be needed
        std::vector<std::string> trending_issues;       // Issues becoming more common
        std::vector<std::string> improvement_opportunities; // Areas getting better
    };

    static PredictiveAnalyticsEngine& instance();

    // Core prediction capabilities
    PredictionResult predict_print_outcome(
        const std::string& model_file_path,
        const std::unordered_map<std::string, double>& print_settings,
        const std::string& printer_profile,
        const std::string& material_profile,
        const std::unordered_map<std::string, double>& environmental_conditions = {}
    );

    FailurePrediction predict_failure_scenarios(
        const std::string& model_file_path,
        const std::unordered_map<std::string, double>& print_settings,
        const std::string& printer_profile,
        const std::string& material_profile
    );

    // Real-time prediction updates
    struct RealTimePrediction {
        std::chrono::minutes remaining_time{0};
        std::chrono::minutes revised_total_time{0};
        double current_failure_risk = 0.0;            // 0-1, current risk level
        std::string current_print_phase;              // Which part we're printing
        
        // Adaptive predictions
        double quality_trajectory = 0.95;             // Where quality is heading
        std::vector<std::string> emerging_risks;      // New risks detected
        std::vector<std::string> mitigation_actions;  // Actions to take now
        bool requires_user_intervention = false;      // Needs user action
    };

    RealTimePrediction update_predictions(
        const std::unordered_map<std::string, double>& current_sensor_data,
        int current_layer,
        const std::chrono::minutes& elapsed_time
    );

    // Optimization analytics
    struct OptimizationAnalysis {
        // Current state analysis
        double current_efficiency_score = 0.8;        // 0-1, how efficient current settings are
        double potential_time_savings_percent = 0.0;  // % time that could be saved
        double potential_quality_improvement = 0.0;   // % quality that could be gained
        double potential_cost_reduction_percent = 0.0; // % cost that could be reduced
        
        // Specific optimization opportunities
        std::vector<std::pair<std::string, double>> parameter_optimization_impact; // Parameter -> impact
        std::vector<std::string> workflow_improvements;  // Process improvements
        std::vector<std::string> equipment_recommendations; // Hardware suggestions
        
        // Implementation roadmap
        std::vector<std::string> quick_wins;             // Easy improvements
        std::vector<std::string> medium_term_projects;   // More involved changes
        std::vector<std::string> long_term_investments;  // Major upgrades
    };

    OptimizationAnalysis analyze_optimization_opportunities(
        const std::vector<PredictionResult>& recent_prints,
        const std::string& optimization_goal = "balanced" // "speed", "quality", "cost"
    );

    // Business analytics for commercial users
    struct BusinessAnalytics {
        // Financial metrics
        double revenue_per_print = 0.0;
        double profit_margin_percent = 0.0;
        double cost_per_hour = 0.0;
        double material_cost_per_gram = 0.0;
        
        // Capacity analysis
        double printer_utilization_percent = 0.0;     // How much capacity is used
        int prints_per_day_current = 0;
        int prints_per_day_optimal = 0;
        double bottleneck_factor = 1.0;               // What's limiting throughput
        
        // Market insights
        std::string demand_trend;                      // "increasing", "stable", "decreasing"
        std::vector<std::string> popular_print_categories; // What people print most
        std::unordered_map<std::string, double> material_demand_forecast; // Material -> demand
        
        // ROI analysis
        std::chrono::days payback_period{365};         // Time to recover investment
        double expected_annual_savings = 0.0;         // Money saved per year
        std::vector<std::string> investment_priorities; // What to upgrade first
    };

    BusinessAnalytics generate_business_analytics(
        const std::vector<PredictionResult>& print_history,
        const std::unordered_map<std::string, double>& cost_parameters
    );

    // Learning and adaptation
    void record_actual_outcome(
        const PredictionResult& prediction,
        const std::chrono::minutes& actual_print_time,
        double actual_quality_score,
        bool print_succeeded,
        const std::vector<std::string>& observed_issues = {}
    );

    TrendAnalysis analyze_performance_trends(
        const std::chrono::days& analysis_period = std::chrono::days{30}
    ) const;

    // Environmental adaptation
    struct EnvironmentalImpact {
        double temperature_sensitivity = 0.02;        // Quality impact per degree C
        double humidity_sensitivity = 0.01;           // Quality impact per % humidity
        double pressure_sensitivity = 0.001;          // Quality impact per hPa
        
        std::vector<std::string> weather_recommendations; // Adjustments for conditions
        bool requires_environmental_control = false;  // Needs climate control
        double environmental_risk_score = 0.1;        // 0-1, environmental risk
    };

    EnvironmentalImpact analyze_environmental_impact(
        const std::unordered_map<std::string, double>& current_conditions,
        const std::string& material_profile
    );

    // Multi-model analysis
    struct BatchAnalysis {
        int total_models = 0;
        std::chrono::hours total_estimated_time{0};
        double total_material_grams = 0.0;
        double batch_efficiency_score = 0.8;          // 0-1, how well models work together
        
        // Optimization recommendations
        std::vector<int> recommended_print_order;      // Order to print models
        std::vector<std::string> batch_optimization_tips; // How to improve batch
        bool requires_material_changes = false;       // Needs material switching
        int recommended_batch_size = 1;               // Optimal models per batch
    };

    BatchAnalysis analyze_print_batch(
        const std::vector<std::string>& model_file_paths,
        const std::unordered_map<std::string, double>& shared_settings,
        const std::string& printer_profile
    );

    // Advanced machine learning features
    struct ModelPerformance {
        double prediction_accuracy_percent = 90.0;     // How accurate predictions are
        int training_samples = 1000;                   // Number of training examples
        std::chrono::system_clock::time_point last_training_update;
        
        std::vector<std::string> strongest_prediction_areas; // What we predict best
        std::vector<std::string> improvement_needed_areas;   // What needs work
        double confidence_threshold = 0.8;             // Minimum confidence for predictions
    };

    ModelPerformance get_model_performance_metrics() const;
    void retrain_prediction_models(const std::vector<std::pair<PredictionResult, PredictionResult>>& training_data);

    // Configuration and tuning
    void set_prediction_accuracy_target(double target_accuracy); // 0-1
    void set_risk_tolerance(double risk_tolerance);              // 0-1, how conservative
    void enable_advanced_analytics(bool enabled);
    void configure_business_metrics(const std::unordered_map<std::string, double>& business_params);

    // Data export and visualization
    void export_prediction_analysis(const PredictionResult& result, const std::string& file_path) const;
    void export_trend_analysis(const TrendAnalysis& analysis, const std::string& file_path) const;
    void export_business_report(const BusinessAnalytics& analytics, const std::string& file_path) const;
    std::string generate_executive_summary(const BusinessAnalytics& analytics) const;

private:
    PredictiveAnalyticsEngine() = default;
    ~PredictiveAnalyticsEngine() = default;
    PredictiveAnalyticsEngine(const PredictiveAnalyticsEngine&) = delete;
    PredictiveAnalyticsEngine& operator=(const PredictiveAnalyticsEngine&) = delete;

    // Core prediction algorithms
    double predict_print_time(const std::vector<double>& feature_vector);
    double predict_quality_score(const std::vector<double>& feature_vector);
    double predict_failure_probability(const std::vector<double>& feature_vector);
    
    // Feature extraction
    std::vector<double> extract_model_features(const std::string& model_file_path);
    std::vector<double> extract_settings_features(const std::unordered_map<std::string, double>& settings);
    std::vector<double> extract_environmental_features(const std::unordered_map<std::string, double>& conditions);
    
    // Statistical analysis
    double calculate_confidence_interval(const std::vector<double>& historical_data, double confidence_level = 0.95);
    TrendAnalysis detect_trends(const std::vector<double>& time_series_data, const std::vector<std::chrono::system_clock::time_point>& timestamps);
    
    // Machine learning models
    void update_time_prediction_model(const std::vector<std::pair<std::vector<double>, double>>& training_data);
    void update_quality_prediction_model(const std::vector<std::pair<std::vector<double>, double>>& training_data);
    void update_failure_prediction_model(const std::vector<std::pair<std::vector<double>, bool>>& training_data);
    
    // Business intelligence
    double calculate_roi(double investment, double annual_savings, int payback_years);
    double estimate_market_demand(const std::vector<std::string>& recent_print_categories);
    
    // Internal state
    std::vector<PredictionResult> prediction_history_;
    double prediction_accuracy_target_ = 0.9;
    double risk_tolerance_ = 0.5;
    bool advanced_analytics_enabled_ = true;
    std::unordered_map<std::string, double> business_parameters_;
    
    // Cached models and analytics
    ModelPerformance current_model_performance_;
    std::unordered_map<std::string, EnvironmentalImpact> environmental_impact_cache_;
    TrendAnalysis latest_trend_analysis_;
};

} // namespace turbo_snail::analytics

#endif // TURBO_SNAIL_PREDICTIVE_ANALYTICS_ENGINE_HPP