#pragma once
#include "physics_validator.hpp"
#include <unordered_map>
#include <memory>

namespace mako::algorithms {

// Advanced failure prediction engine based on 2024-2025 research
class PhysicsFailurePredictor {
public:
    struct PrintGeometry {
        double total_volume = 0.0;          // cm³
        double surface_area = 0.0;          // cm²
        double max_dimension = 0.0;         // mm
        double aspect_ratio = 1.0;          // length/width
        std::vector<double> overhang_angles; // degrees
        double support_volume_ratio = 0.0;  // support_volume/part_volume
    };
    
    struct EnvironmentalFactors {
        double ambient_temperature = 20.0;   // °C
        double humidity = 50.0;             // %
        double air_circulation = 1.0;       // 0-2 scale
        bool enclosure_present = false;
        double vibration_level = 0.0;       // 0-1 scale
    };
    
    struct PrintHistory {
        int successful_prints = 0;
        int failed_prints = 0;
        std::unordered_map<std::string, double> failure_rates_by_material;
        std::unordered_map<FailureMode, double> failure_mode_frequencies;
    };
    
    struct PredictionResult {
        double overall_success_probability = 0.0;
        std::vector<FailurePrediction> critical_risks;
        std::vector<std::string> recommended_adjustments;
        PrintingConditions optimized_conditions;
        double estimated_print_time = 0.0;      // minutes
        double material_waste_risk = 0.0;       // 0-1 scale
        bool requires_human_intervention = false;
    };

public:
    PhysicsFailurePredictor();
    
    // Main prediction interface
    PredictionResult predict_print_outcome(
        const PrintGeometry& geometry,
        const PrintingConditions& conditions,
        const EnvironmentalFactors& environment = {}
    );
    
    // Specialized failure analysis
    double analyze_warping_probability(
        const PrintGeometry& geometry,
        const PrintingConditions& conditions,
        const EnvironmentalFactors& environment
    );
    
    double analyze_support_failure_risk(
        const PrintGeometry& geometry,
        const PrintingConditions& conditions
    );
    
    double analyze_adhesion_failure_risk(
        const PrintingConditions& conditions,
        const EnvironmentalFactors& environment
    );
    
    // Real-time monitoring integration
    void update_real_time_conditions(
        const ThermalField& measured_thermal,
        double current_layer,
        double total_layers
    );
    
    bool detect_imminent_failure(
        const ThermalField& current_state,
        double time_remaining_minutes
    );
    
    // Learning and adaptation
    void learn_from_print_outcome(
        const PredictionResult& prediction,
        bool actual_success,
        const std::vector<FailureMode>& observed_failures = {}
    );
    
    void update_material_database(
        const std::string& material,
        const MaterialProperties& validated_properties
    );
    
    // Configuration and optimization
    PrintingConditions optimize_for_success_rate(
        const PrintGeometry& geometry,
        const PrintingConditions& initial_conditions,
        double target_success_rate = 0.95
    );
    
    std::vector<std::string> get_preventive_recommendations(
        const PredictionResult& prediction
    );

private:
    // Internal prediction models
    double calculate_thermal_warping_risk(
        const PrintGeometry& geometry,
        const PrintingConditions& conditions,
        const EnvironmentalFactors& environment
    );
    
    double calculate_dimensional_accuracy_risk(
        const PrintGeometry& geometry,
        const PrintingConditions& conditions
    );
    
    double calculate_support_structural_risk(
        const PrintGeometry& geometry,
        const PrintingConditions& conditions
    );
    
    // Physics-informed machine learning models
    double ml_enhanced_failure_prediction(
        const PrintGeometry& geometry,
        const PrintingConditions& conditions,
        const EnvironmentalFactors& environment
    );
    
    // Historical learning system
    void update_failure_statistics(
        const std::string& material,
        FailureMode mode,
        bool occurred
    );
    
    double get_historical_failure_rate(
        const std::string& material,
        FailureMode mode
    ) const;
    
    // Optimization algorithms
    PrintingConditions genetic_algorithm_optimization(
        const PrintGeometry& geometry,
        const PrintingConditions& initial_conditions,
        double target_success_rate
    );

private:
    PrintHistory m_print_history;
    std::unordered_map<std::string, MaterialProperties> m_material_database;
    
    // Real-time monitoring state
    struct MonitoringState {
        ThermalField last_thermal_reading;
        double current_layer = 0.0;
        double total_layers = 0.0;
        bool anomaly_detected = false;
        std::vector<ThermalField> thermal_history;
    } m_monitoring_state;
    
    // ML model parameters (simplified representation)
    struct MLModelWeights {
        double geometry_weight = 0.4;
        double thermal_weight = 0.3;
        double material_weight = 0.2;
        double environmental_weight = 0.1;
        
        // Feature importance weights
        double size_importance = 0.25;
        double complexity_importance = 0.35;
        double temperature_importance = 0.4;
    } m_ml_weights;
    
    // Configuration constants
    static constexpr double MIN_SUCCESS_RATE = 0.7;
    static constexpr double HIGH_RISK_THRESHOLD = 0.3;
    static constexpr double CRITICAL_RISK_THRESHOLD = 0.1;
    static constexpr int MAX_OPTIMIZATION_ITERATIONS = 100;
};

// Utility functions for failure prediction
namespace failure_prediction_utils {
    double calculate_part_complexity_score(const PhysicsFailurePredictor::PrintGeometry& geometry);
    double estimate_thermal_mass(const PhysicsFailurePredictor::PrintGeometry& geometry);
    double calculate_cooling_efficiency(const EnvironmentalFactors& environment);
    
    std::vector<std::string> generate_mitigation_strategies(
        const std::vector<FailurePrediction>& failures
    );
}

} // namespace mako::algorithms