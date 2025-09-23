#pragma once

#include "../calibration_system.hpp"
#include <vector>
#include <map>
#include <memory>
#include <string>
#include <fstream>
#include <random>
#include <cmath>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail::calibration {

// Machine learning model types
enum class MLModelType {
    LINEAR_REGRESSION,     // Linear regression for simple relationships
    RANDOM_FOREST,         // Random forest for complex relationships
    NEURAL_NETWORK,        // Neural network for non-linear patterns
    GRADIENT_BOOSTING,     // Gradient boosting for performance
    ENSEMBLE,              // Ensemble of multiple models
    BAYESIAN_OPTIMIZATION  // Bayesian optimization for parameter tuning
};

// Optimization strategy
enum class OptimizationStrategy {
    CONSERVATIVE,          // Safe, minimal changes
    BALANCED,              // Balanced approach
    AGGRESSIVE,            // Maximum optimization
    CUSTOM                 // User-defined strategy
};

// Feature importance data
struct FeatureImportance {
    std::string feature_name;
    double importance_score;
    std::string description;
    bool is_critical;
};

// Optimization confidence interval
struct ConfidenceInterval {
    double lower_bound;
    double upper_bound;
    double confidence_level;
    std::string interpretation;
};

// ML optimization result
struct MLOptimizationResult {
    std::map<std::string, double> optimized_parameters;
    std::map<std::string, ConfidenceInterval> confidence_intervals;
    double expected_improvement;
    double confidence_score;
    std::vector<FeatureImportance> feature_importance;
    std::vector<std::string> recommendations;
    std::string optimization_method;
    std::string model_version;
    bool is_reliable;
    std::vector<std::string> warnings;
};

// Machine learning calibration optimizer
class MLCalibrationOptimizer : public ICalibrationOptimizer {
public:
    MLCalibrationOptimizer(MLModelType model_type = MLModelType::RANDOM_FOREST);
    virtual ~MLCalibrationOptimizer() = default;

    // ICalibrationOptimizer interface implementation
    CalibrationParameters optimize_parameters(const CalibrationParameters& original_params,
                                            const std::vector<CalibrationResult>& historical_data) override;

    std::vector<std::string> get_recommendations(const CalibrationResult& result) override;
    double predict_success_probability(const CalibrationParameters& params) const override;

    bool train_model(const std::vector<CalibrationResult>& training_data) override;
    bool save_model(const std::string& filepath) const override;
    bool load_model(const std::string& filepath) override;

    std::string get_model_version() const override;
    int get_training_sample_count() const override;
    double get_model_accuracy() const override;

    // ML-specific methods
    bool set_model_type(MLModelType type);
    MLModelType get_model_type() const;

    bool set_optimization_strategy(OptimizationStrategy strategy);
    OptimizationStrategy get_optimization_strategy() const;

    // Feature engineering
    std::vector<std::string> extract_features(const CalibrationParameters& params) const;
    std::map<std::string, double> extract_numerical_features(const CalibrationParameters& params) const;

    // Model training and evaluation
    bool evaluate_model(const std::vector<CalibrationResult>& test_data,
                        double& accuracy, double& precision, double& recall) const;
    bool cross_validate_model(const std::vector<CalibrationResult>& data,
                              int folds, double& avg_accuracy) const;

    // Advanced optimization
    MLOptimizationResult detailed_optimization(const CalibrationParameters& params,
                                              const std::vector<CalibrationResult>& historical_data);

    std::vector<MLOptimizationResult> multi_objective_optimization(
        const CalibrationParameters& params,
        const std::vector<CalibrationResult>& historical_data,
        const std::vector<std::string>& objectives);

    // Hyperparameter tuning
    bool tune_hyperparameters(const std::vector<CalibrationResult>& training_data);
    std::map<std::string, double> get_best_hyperparameters() const;

    // Model interpretation
    std::vector<FeatureImportance> get_feature_importance() const;
    std::string generate_model_explanation() const;
    std::map<std::string, std::string> get_model_insights() const;

    // Uncertainty quantification
    std::map<std::string, ConfidenceInterval> get_parameter_uncertainties(
        const CalibrationParameters& params) const;
    double get_prediction_confidence(const CalibrationParameters& params) const;

    // Ensemble methods
    bool add_model_to_ensemble(const std::string& model_path, double weight);
    bool remove_model_from_ensemble(const std::string& model_path);
    std::map<std::string, double> get_ensemble_weights() const;

    // Bayesian optimization
    bool configure_bayesian_optimization(const std::map<std::string, std::pair<double, double>>& parameter_bounds,
                                       int iterations = 100);
    std::map<std::string, double> bayesian_optimize(const std::function<double(const std::map<std::string, double>&)>& objective);

    // Active learning
    bool suggest_next_calibration(const std::vector<CalibrationResult>& existing_data,
                                 CalibrationParameters& suggested_params) const;
    bool update_model_with_new_data(const CalibrationResult& new_result);

    // Model monitoring
    bool detect_model_drift(const std::vector<CalibrationResult>& recent_data) const;
    bool is_retraining_needed(const std::vector<CalibrationResult>& recent_data) const;
    std::string get_model_health_report() const;

private:
    MLModelType model_type_;
    OptimizationStrategy strategy_;
    std::string model_version_;
    int training_samples_;
    double model_accuracy_;
    bool is_trained_;

    // Model data structures
    struct ModelWeights {
        std::map<std::string, double> coefficients;
        double bias;
        std::map<std::string, double> feature_importance;
    };

    ModelWeights weights_;
    std::map<std::string, double> hyperparameters_;
    std::vector<std::pair<std::string, double>> ensemble_models_;

    // Training data
    std::vector<CalibrationResult> training_data_;
    std::vector<std::vector<double>> training_features_;
    std::vector<double> training_targets_;

    // Bayesian optimization
    struct BayesianOptimizationConfig {
        std::map<std::string, std::pair<double, double>> parameter_bounds;
        int max_iterations;
        double exploration_factor;
        std::string acquisition_function;
    } bayes_config_;

    // Random number generation
    mutable std::random_device rd_;
    mutable std::mt19937 gen_;

    // Private methods
    void initialize_model();
    std::vector<double> normalize_features(const std::vector<double>& features) const;
    std::vector<double> denormalize_features(const std::vector<double>& normalized_features) const;

    // Model-specific implementations
    bool train_linear_regression(const std::vector<CalibrationResult>& data);
    bool train_random_forest(const std::vector<CalibrationResult>& data);
    bool train_neural_network(const std::vector<CalibrationResult>& data);
    bool train_gradient_boosting(const std::vector<CalibrationResult>& data);

    // Prediction methods
    double predict_linear_regression(const std::vector<double>& features) const;
    double predict_random_forest(const std::vector<double>& features) const;
    double predict_neural_network(const std::vector<double>& features) const;
    double predict_gradient_boosting(const std::vector<double>& features) const;

    // Optimization algorithms
    std::map<std::string, double> gradient_descent_optimization(
        const CalibrationParameters& params,
        const std::vector<CalibrationResult>& historical_data);

    std::map<std::string, double> genetic_algorithm_optimization(
        const CalibrationParameters& params,
        const std::vector<CalibrationResult>& historical_data);

    std::map<std::string, double> particle_swarm_optimization(
        const CalibrationParameters& params,
        const std::vector<CalibrationResult>& historical_data);

    // Evaluation metrics
    double calculate_accuracy(const std::vector<double>& predictions,
                             const std::vector<double>& actual) const;
    double calculate_precision(const std::vector<double>& predictions,
                              const std::vector<double>& actual) const;
    double calculate_recall(const std::vector<double>& predictions,
                           const std::vector<double>& actual) const;
    double calculate_rmse(const std::vector<double>& predictions,
                         const std::vector<double>& actual) const;

    // Utility methods
    std::vector<double> extract_feature_vector(const CalibrationParameters& params) const;
    double extract_target_value(const CalibrationResult& result) const;
    std::map<std::string, double> apply_constraints(
        const std::map<std::string, double>& parameters,
        const CalibrationParameters& original_params) const;

    bool validate_parameters(const std::map<std::string, double>& parameters) const;
    std::vector<std::string> generate_optimization_recommendations(
        const MLOptimizationResult& result) const;

    // File I/O
    bool save_model_weights(const std::string& filepath) const;
    bool load_model_weights(const std::string& filepath);
    json serialize_model() const;
    bool deserialize_model(const json& j);

    // Bayesian optimization helpers
    double gaussian_process_mean(const std::map<std::string, double>& params) const;
    double gaussian_process_variance(const std::map<std::string, double>& params) const;
    double expected_improvement(const std::map<std::string, double>& params,
                               double current_best) const;
};

// Simplified linear regression optimizer for quick optimization
class SimpleCalibrationOptimizer : public ICalibrationOptimizer {
public:
    SimpleCalibrationOptimizer();
    virtual ~SimpleCalibrationOptimizer() = default;

    // ICalibrationOptimizer interface
    CalibrationParameters optimize_parameters(const CalibrationParameters& original_params,
                                            const std::vector<CalibrationResult>& historical_data) override;

    std::vector<std::string> get_recommendations(const CalibrationResult& result) override;
    double predict_success_probability(const CalibrationParameters& params) const override;

    bool train_model(const std::vector<CalibrationResult>& training_data) override;
    bool save_model(const std::string& filepath) const override;
    bool load_model(const std::string& filepath) override;

    std::string get_model_version() const override;
    int get_training_sample_count() const override;
    double get_model_accuracy() const override;

private:
    std::vector<CalibrationResult> training_data_;
    std::map<std::string, double> parameter_impacts_;
    double avg_success_rate_;
    int sample_count_;
};

// Rule-based optimizer for fallback scenarios
class RuleBasedOptimizer : public ICalibrationOptimizer {
public:
    RuleBasedOptimizer();
    virtual ~RuleBasedOptimizer() = default;

    // ICalibrationOptimizer interface
    CalibrationParameters optimize_parameters(const CalibrationParameters& original_params,
                                            const std::vector<CalibrationResult>& historical_data) override;

    std::vector<std::string> get_recommendations(const CalibrationResult& result) override;
    double predict_success_probability(const CalibrationParameters& params) const override;

    bool train_model(const std::vector<CalibrationResult>& training_data) override;
    bool save_model(const std::string& filepath) const override;
    bool load_model(const std::string& filepath) override;

    std::string get_model_version() const override;
    int get_training_sample_count() const override;
    double get_model_accuracy() const override;

    // Rule management
    bool add_optimization_rule(const std::string& condition,
                               const std::function<void(CalibrationParameters&)>& action);
    bool remove_optimization_rule(const std::string& condition);
    std::vector<std::string> get_available_rules() const;

private:
    struct OptimizationRule {
        std::string condition;
        std::function<void(CalibrationParameters&)> action;
        double priority;
        std::string description;
    };

    std::vector<OptimizationRule> rules_;
    std::map<std::string, double> rule_statistics_;
    int total_applications_;

    bool evaluate_condition(const std::string& condition,
                           const CalibrationParameters& params,
                           const std::vector<CalibrationResult>& historical_data) const;
    void apply_rule_actions(const std::vector<OptimizationRule>& applicable_rules,
                           CalibrationParameters& params);
};

// Factory functions
std::unique_ptr<MLCalibrationOptimizer> create_ml_optimizer(MLModelType type = MLModelType::RANDOM_FOREST);
std::unique_ptr<SimpleCalibrationOptimizer> create_simple_optimizer();
std::unique_ptr<RuleBasedOptimizer> create_rule_based_optimizer();

} // namespace turbo_snail::calibration