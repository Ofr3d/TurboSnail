#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"
#include "../config/gcode/print_config.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Calibration-based print optimization system
 *
 * This system integrates calibration results with print configuration optimization
 * to achieve professional-grade print quality automatically.
 */
class PrintOptimizationSystem {
public:
    PrintOptimizationSystem();
    ~PrintOptimizationSystem() = default;

    // System initialization
    bool initialize();
    bool shutdown();
    bool is_initialized() const;

    // Optimization configuration
    void set_optimization_strategy(const std::string& strategy); // "quality", "speed", "material_efficiency", "balanced"
    void set_optimization_targets(const std::map<std::string, double>& targets);
    void set_constraint_limits(const std::map<std::string, std::pair<double, double>>& limits);

    // Core optimization operations
    bool optimize_print_config(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results,
        config::PrintConfig& optimized_config
    );

    bool optimize_for_quality(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results,
        config::PrintConfig& optimized_config
    );

    bool optimize_for_speed(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results,
        config::PrintConfig& optimized_config
    );

    bool optimize_for_material_efficiency(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results,
        config::PrintConfig& optimized_config
    );

    // Multi-objective optimization
    struct OptimizationWeights {
        double quality_weight = 0.4;
        double speed_weight = 0.3;
        double material_efficiency_weight = 0.2;
        double reliability_weight = 0.1;
    };

    bool multi_objective_optimization(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results,
        const OptimizationWeights& weights,
        config::PrintConfig& optimized_config
    );

    // Adaptive optimization
    bool enable_adaptive_optimization(bool enable);
    bool is_adaptive_optimization_enabled() const;
    bool update_optimization_parameters(const std::map<std::string, CalibrationResult>& new_results);

    // Optimization validation
    bool validate_optimization(const config::PrintConfig& optimized_config) const;
    std::vector<std::string> get_optimization_warnings() const;
    double calculate_optimization_confidence(const config::PrintConfig& optimized_config) const;

    // Performance prediction
    struct PredictedPerformance {
        double print_time_minutes;
        double material_usage_grams;
        double quality_score;
        double success_probability;
        std::vector<std::string> risk_factors;
        std::vector<std::string> improvement_areas;
    };

    PredictedPerformance predict_print_performance(
        const config::PrintConfig& config,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @flow Advanced parameter optimization algorithms
 */
class AdvancedParameterOptimizer {
public:
    AdvancedParameterOptimizer();
    ~AdvancedParameterOptimizer() = default;

    // Parameter correlation analysis
    struct ParameterCorrelation {
        std::string parameter1;
        std::string parameter2;
        double correlation_coefficient;
        double correlation_strength;
        std::string correlation_type; // "positive", "negative", "none"
        std::string interpretation;
    };

    std::vector<ParameterCorrelation> analyze_parameter_correlations(
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Sensitivity analysis
    struct SensitivityAnalysis {
        std::string parameter_name;
        double sensitivity_score;
        double impact_on_quality;
        double impact_on_speed;
        double impact_on_material_usage;
        std::string sensitivity_level; // "high", "medium", "low"
    };

    std::vector<SensitivityAnalysis> perform_sensitivity_analysis(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Pareto optimization
    struct ParetoSolution {
        config::PrintConfig config;
        std::map<std::string, double> objectives;
        double pareto_rank;
        double crowding_distance;
        bool is_dominated;
    };

    std::vector<ParetoSolution> find_pareto_optimal_solutions(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results,
        const std::vector<std::string>& objective_names
    ) const;

    // Machine learning optimization
    bool train_optimization_model(
        const std::vector<std::pair<config::PrintConfig, std::map<std::string, double>>>& training_data
    );

    config::PrintConfig ml_optimize_parameters(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Genetic algorithm optimization
    struct GeneticAlgorithmConfig {
        int population_size = 100;
        int max_generations = 50;
        double mutation_rate = 0.1;
        double crossover_rate = 0.8;
        double elite_percentage = 0.1;
        int tournament_size = 5;
    };

    config::PrintConfig genetic_algorithm_optimize(
        const config::PrintConfig& base_config,
        const std::map<std::string, CalibrationResult>& calibration_results,
        const GeneticAlgorithmConfig& ga_config
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Real-time optimization during printing
 */
class RealTimeOptimization {
public:
    RealTimeOptimization();
    ~RealTimeOptimization() = default;

    // Real-time optimization control
    bool enable_real_time_optimization();
    bool disable_real_time_optimization();
    bool is_real_time_optimization_enabled() const;

    // Dynamic parameter adjustment
    struct ParameterAdjustment {
        std::string parameter_name;
        double current_value;
        double recommended_value;
        double adjustment_magnitude;
        std::string adjustment_reason;
        double confidence_level;
        std::chrono::system_clock::time_point adjustment_time;
    };

    ParameterAdjustment calculate_parameter_adjustment(
        const std::map<std::string, double>& current_parameters,
        const std::map<std::string, double>& sensor_readings,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    bool apply_parameter_adjustment(const ParameterAdjustment& adjustment);

    // Predictive maintenance
    struct MaintenancePrediction {
        std::string component_name;
        double degradation_score;
        std::chrono::system_clock::time_point predicted_failure_time;
        std::vector<std::string> warning_signs;
        std::vector<std::string> recommended_actions;
        double urgency_level; // 0.0 to 1.0
    };

    std::vector<MaintenancePrediction> predict_maintenance_needs(
        const std::map<std::string, CalibrationResult>& calibration_results,
        const std::map<std::string, double>& performance_metrics
    ) const;

    // Quality control
    struct QualityAlert {
        std::string alert_type;
        double severity;
        std::string description;
        std::vector<std::string> affected_parameters;
        std::vector<std::string> recommended_actions;
        std::chrono::system_clock::time_point alert_time;
    };

    std::vector<QualityAlert> monitor_print_quality(
        const std::map<std::string, double>& quality_metrics,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Adaptive learning
    bool enable_adaptive_learning(bool enable);
    bool is_adaptive_learning_enabled() const;
    bool update_learning_model(
        const std::map<std::string, double>& input_parameters,
        const std::map<std::string, double>& output_quality,
        double learning_rate = 0.1
    );

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @ Calibration result integration with slicing engine
 */
class SlicingEngineIntegration {
public:
    SlicingEngineIntegration();
    ~SlicingEngineIntegration() = default;

    // Slicing parameter optimization
    bool optimize_slicing_parameters(
        const std::map<std::string, CalibrationResult>& calibration_results,
        std::map<std::string, double>& slicing_parameters
    );

    // Layer-specific optimization
    struct LayerOptimization {
        int layer_start;
        int layer_end;
        std::map<std::string, double> optimized_parameters;
        double expected_quality_improvement;
        std::string optimization_reason;
    };

    std::vector<LayerOptimization> optimize_layer_specific_parameters(
        const std::map<std::string, CalibrationResult>& calibration_results,
        int total_layers
    );

    // Toolpath optimization
    struct ToolpathOptimization {
        std::string optimization_type;
        std::vector<std::vector<double>> optimized_toolpath;
        double quality_improvement;
        double time_saving;
        double material_saving;
    };

    ToolpathOptimization optimize_toolpath_geometry(
        const std::vector<std::vector<double>>& original_toolpath,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Infill optimization
    struct InfillOptimization {
        std::string infill_pattern;
        double infill_density;
        double infill_angle;
        std::vector<std::vector<double>> optimized_infill_pattern;
        double structural_efficiency;
        double material_saving;
    };

    InfillOptimization optimize_infill_parameters(
        const std::map<std::string, CalibrationResult>& calibration_results,
        double required_strength
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Cross-calibration optimization
 */
class CrossCalibrationOptimizer {
public:
    CrossCalibrationOptimizer();
    ~CrossCalibrationOptimizer() = default;

    // Multi-calibration parameter optimization
    bool optimize_cross_calibration_parameters(
        const std::map<std::string, CalibrationResult>& calibration_results,
        std::map<std::string, double>& print_parameters
    );

    // Conflict resolution
    struct ParameterConflict {
        std::string parameter_name;
        std::vector<std::string> conflicting_calibrations;
        std::vector<double> conflicting_values;
        double conflict_severity;
        std::string resolution_strategy;
    };

    std::vector<ParameterConflict> detect_parameter_conflicts(
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    bool resolve_parameter_conflicts(
        const std::vector<ParameterConflict>& conflicts,
        std::map<std::string, double>& resolved_parameters
    );

    // Calibration synergy analysis
    struct SynergyAnalysis {
        std::vector<std::string> calibration_types;
        double synergy_score;
        std::vector<std::string> synergistic_parameters;
        std::vector<std::string> conflicting_parameters;
        double overall_improvement_potential;
    };

    SynergyAnalysis analyze_calibration_synergies(
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Holistic optimization
    struct HolisticOptimization {
        std::map<std::string, double> optimized_parameters;
        double overall_quality_score;
        double expected_improvement;
        std::vector<std::string> optimization_insights;
        std::vector<std::string> implementation_steps;
    };

    HolisticOptimization perform_holistic_optimization(
        const std::map<std::string, CalibrationResult>& calibration_results,
        const std::map<std::string, double>& current_parameters
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Optimization validation and testing
 */
class OptimizationValidator {
public:
    OptimizationValidator();
    ~OptimizationValidator() = default;

    // Validation testing
    bool validate_optimized_configuration(
        const config::PrintConfig& optimized_config,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Performance testing
    struct PerformanceTest {
        std::string test_name;
        std::map<std::string, double> test_parameters;
        std::map<std::string, double> performance_metrics;
        double overall_score;
        std::vector<std::string> test_results;
        std::chrono::system_clock::time_point test_time;
    };

    PerformanceTest run_performance_test(
        const config::PrintConfig& test_config,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Comparative testing
    struct ComparativeTestResult {
        std::string baseline_config_name;
        std::string optimized_config_name;
        std::map<std::string, double> performance_comparison;
        double improvement_percentage;
        std::vector<std::string> advantages;
        std::vector<std::string> disadvantages;
        std::string recommendation;
    };

    ComparativeTestResult run_comparative_test(
        const config::PrintConfig& baseline_config,
        const config::PrintConfig& optimized_config,
        const std::map<std::string, CalibrationResult>& calibration_results
    ) const;

    // Long-term validation
    struct LongTermValidation {
        std::vector<PerformanceTest> test_history;
        double stability_score;
        std::vector<std::string> degradation_indicators;
        std::vector<std::string> maintenance_recommendations;
        std::chrono::system_clock::time_point next_validation_date;
    };

    LongTermValidation validate_long_term_performance(
        const config::PrintConfig& optimized_config,
        const std::map<std::string, CalibrationResult>& calibration_results,
        int validation_period_days = 30
    ) const;

    // Statistical validation
    struct StatisticalValidation {
        double confidence_level;
        std::map<std::string, double> parameter_significance;
        std::map<std::string, double> effect_sizes;
        std::vector<std::string> statistically_significant_improvements;
        bool is_statistically_valid;
    };

    StatisticalValidation perform_statistical_validation(
        const std::vector<PerformanceTest>& test_results,
        double confidence_threshold = 0.95
    ) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace turbo_snail