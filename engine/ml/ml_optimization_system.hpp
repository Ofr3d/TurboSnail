/**
 * @file ml_optimization_system.hpp
 * @brief Comprehensive machine learning optimization system for 3D printing
 * @author TurboSnail AI Team
 * @version 1.0
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../config/gcode/print_config.hpp"
#include <vector>
#include <memory>
#include <string>
#include <map>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace ml {

/**
 * @brief ML model types supported by the system
 */
enum class ModelType {
    NEURAL_NETWORK,         // Deep neural networks for complex pattern recognition
    RANDOM_FOREST,          // Ensemble method for parameter optimization
    GRADIENT_BOOSTING,      // Boosted trees for prediction tasks
    SUPPORT_VECTOR_MACHINE, // SVM for classification tasks
    REINFORCEMENT_LEARNING, // RL agents for optimization
    TIME_SERIES_FORECASTER, // ARIMA/LSTM for time series prediction
    ANOMALY_DETECTOR,      // Isolation forest/autoencoder for failure prediction
    TRANSFER_LEARNING      // Pre-trained models for new materials/printers
};

/**
 * @brief ML feature extraction for 3D models
 */
struct MLEngineeringFeatures {
    // Geometric features
    double surface_area = 0.0;
    double volume = 0.0;
    double bounding_box_volume = 0.0;
    double aspect_ratio_xy = 0.0;
    double aspect_ratio_xz = 0.0;
    double aspect_ratio_yz = 0.0;

    // Complexity features
    int triangle_count = 0;
    int vertex_count = 0;
    double edge_density = 0.0;
    double curvature_variance = 0.0;
    double hole_count = 0.0;

    // Printability features
    double overhang_ratio = 0.0;
    double support_complexity = 0.0;
    double wall_thickness_variance = 0.0;
    double detail_density = 0.0;
    double bridge_length_max = 0.0;

    // Topological features
    double genus_estimate = 0.0;  // Number of holes/tunnels
    double connectivity_score = 0.0;
    double manifold_score = 1.0;

    // Material and printer compatibility
    double size_score = 0.0;        // Fit in build volume
    double stability_score = 0.0;    // Print stability
    double thermal_stress_score = 0.0; // Warping risk
};

/**
 * @brief Print quality prediction results
 */
struct QualityPrediction {
    double overall_quality_score = 0.0;        // 0-1 quality prediction
    double success_probability = 0.0;          // Probability of successful print
    double estimated_surface_roughness = 0.0; // micrometers
    double dimensional_accuracy = 0.0;         // mm deviation
    double strength_estimate = 0.0;            // MPa estimate
    double print_time_estimate = 0.0;          // hours
    double material_usage = 0.0;               // grams

    // Risk factors
    double warping_risk = 0.0;                 // 0-1 thermal warping probability
    double layer_separation_risk = 0.0;        // 0-1 delamination risk
    string_quality = 0.0;                      // 0-1 stringing probability
    double overhang_failure_risk = 0.0;        // 0-1 overhang failure probability

    // Quality metrics by region
    std::vector<double> regional_quality_scores; // Quality by mesh region
    std::vector<std::string> quality_issues;     // Specific quality problems
};

/**
 * @brief Optimized print parameters from ML
 */
struct OptimizedParameters {
    // Core parameters
    double layer_height = 0.2;                 // mm
    double nozzle_temperature = 200.0;        // °C
    double bed_temperature = 60.0;            // °C
    double print_speed = 50.0;                // mm/s
    double travel_speed = 120.0;              // mm/s

    // Advanced parameters
    double extrusion_multiplier = 1.0;        // Flow rate multiplier
    double retraction_distance = 1.0;         // mm
    double retraction_speed = 25.0;           // mm/s
    double fan_speed = 100.0;                 // %
    double cooling_rate = 2.0;                // mm³/s

    // Support parameters
    double support_density = 15.0;           // %
    double support_angle = 45.0;              // degrees
    double support_pattern_spacing = 2.0;     // mm

    // Quality-specific optimizations
    double perimeter_speed = 35.0;            // mm/s
    double infill_speed = 60.0;               // mm/s
    double top_solid_layers = 4;              // layers
    double bottom_solid_layers = 3;           // layers

    // Confidence scores
    double optimization_confidence = 0.0;     // 0-1 confidence in parameters
    std::map<std::string, double> parameter_confidences; // Confidence per parameter
};

/**
 * @brief Print failure detection and prevention
 */
struct FailurePrediction {
    bool will_fail = false;
    double failure_probability = 0.0;          // 0-1 probability of failure
    std::string failure_type;                  // Type of expected failure
    double expected_failure_layer = 0.0;       // Layer where failure likely occurs
    std::vector<std::string> failure_causes;   // Root causes
    std::vector<std::string> prevention_measures; // How to prevent

    // Risk factors
    double thermal_runaway_risk = 0.0;         // Temperature-related failure
    double mechanical_failure_risk = 0.0;       // Mechanical issues
    double material_degradation_risk = 0.0;     // Material problems
    double software_error_risk = 0.0;          // Software-related issues
};

/**
 * @brief Training data sample for ML models
 */
struct TrainingSample {
    MLEngineeringFeatures features;
    OptimizedParameters parameters;
    QualityPrediction actual_outcome;
    FailurePrediction failure_outcome;
    std::string material_type;
    std::string printer_model;
    double environmental_temp = 20.0;
    double environmental_humidity = 50.0;
    std::chrono::system_clock::time_point timestamp;
};

/**
 * @brief ML model interface
 */
class MLModel {
public:
    virtual ~MLModel() = default;

    virtual void train(const std::vector<TrainingSample>& data) = 0;
    virtual QualityPrediction predict_quality(const MLEngineeringFeatures& features) = 0;
    virtual OptimizedParameters optimize_parameters(const MLEngineeringFeatures& features) = 0;
    virtual FailurePrediction predict_failure(const MLEngineeringFeatures& features, const OptimizedParameters& params) = 0;
    virtual double get_confidence() const = 0;
    virtual void save_model(const std::string& filepath) = 0;
    virtual void load_model(const std::string& filepath) = 0;
    virtual std::string get_model_info() const = 0;
};

/**
 * @brief Neural network implementation using lightweight framework
 */
class NeuralNetworkModel : public MLModel {
public:
    NeuralNetworkModel();
    ~NeuralNetworkModel() override;

    void train(const std::vector<TrainingSample>& data) override;
    QualityPrediction predict_quality(const MLEngineeringFeatures& features) override;
    OptimizedParameters optimize_parameters(const MLEngineeringFeatures& features) override;
    FailurePrediction predict_failure(const MLEngineeringFeatures& features, const OptimizedParameters& params) override;
    double get_confidence() const override;
    void save_model(const std::string& filepath) override;
    void load_model(const std::string& filepath) override;
    std::string get_model_info() const override;

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl;
};

/**
 * @brief Reinforcement learning agent for parameter optimization
 */
class RLAgent : public MLModel {
public:
    RLAgent();
    ~RLAgent() override;

    void train(const std::vector<TrainingSample>& data) override;
    QualityPrediction predict_quality(const MLEngineeringFeatures& features) override;
    OptimizedParameters optimize_parameters(const MLEngineeringFeatures& features) override;
    FailurePrediction predict_failure(const MLEngineeringFeatures& features, const OptimizedParameters& params) override;
    double get_confidence() const override;
    void save_model(const std::string& filepath) override;
    void load_model(const std::string& filepath) override;
    std::string get_model_info() const override;

    // RL-specific methods
    void update_reward(double reward, const MLEngineeringFeatures& features, const OptimizedParameters& action);
    void set_exploration_rate(double rate);
    void set_learning_rate(double rate);

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl;
};

/**
 * @brief Computer vision quality assessment system
 */
class ComputerVisionAnalyzer {
public:
    ComputerVisionAnalyzer();
    ~ComputerVisionAnalyzer();

    struct ImageAnalysisResult {
        double surface_quality_score = 0.0;     // 0-1 surface quality
        double layer_adhesion_score = 0.0;      // 0-1 layer bonding
        double dimensional_accuracy_score = 0.0; // 0-1 dimensional precision
        std::vector<std::string> defects;        // Detected defects
        std::vector<std::pair<int, int>> defect_locations; // Pixel coordinates of defects
    };

    ImageAnalysisResult analyze_print_quality(const std::string& image_path);
    ImageAnalysisResult analyze_layer_quality(const std::string& image_path, int layer_num);
    std::vector<std::string> classify_defects(const std::string& image_path);
    double calculate_surface_roughness(const std::string& image_path);

    // Training methods
    void train_defect_detector(const std::vector<std::string>& training_images,
                               const std::vector<std::vector<std::string>>& defect_labels);
    void train_quality_assessor(const std::vector<std::string>& training_images,
                               const std::vector<double>& quality_scores);

    void save_models(const std::string& directory);
    void load_models(const std::string& directory);

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl;
};

/**
 * @brief Time series analysis for printer performance
 */
class TimeSeriesAnalyzer {
public:
    TimeSeriesAnalyzer();
    ~TimeSeriesAnalyzer();

    struct PerformanceMetrics {
        std::vector<double> temperature_readings;     // Temperature over time
        std::vector<double> vibration_levels;         // Vibration measurements
        std::vector<double> power_consumption;        // Power usage
        std::vector<double> print_speeds;             // Actual print speeds
        std::vector<double> material_flow_rates;       // Extrusion rates
        std::vector<double> layer_times;              // Time per layer
        std::vector<std::chrono::system_clock::time_point> timestamps;
    };

    struct AnomalyDetectionResult {
        bool anomaly_detected = false;
        double anomaly_score = 0.0;
        std::string anomaly_type;
        std::chrono::system_clock::time_point detection_time;
        std::vector<std::string> possible_causes;
        double severity_score = 0.0;
    };

    void add_performance_data(const PerformanceMetrics& metrics);
    AnomalyDetectionResult detect_anomalies();
    std::vector<AnomalyDetectionResult> detect_anomalies_in_window(
        const std::chrono::system_clock::time_point& start,
        const std::chrono::system_clock::time_point& end);

    double predict_print_time_remaining(const PerformanceMetrics& current_metrics);
    double predict_material_usage(const PerformanceMetrics& current_metrics);
    double predict_failure_probability(const PerformanceMetrics& current_metrics);

    // Pattern recognition
    std::vector<std::string> identify_performance_patterns();
    std::vector<std::string> recommend_parameter_adjustments();

    void train_anomaly_detector(const std::vector<PerformanceMetrics>& training_data);
    void save_model(const std::string& filepath);
    void load_model(const std::string& filepath);

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl;
};

/**
 * @brief Transfer learning framework for new materials/printers
 */
class TransferLearningManager {
public:
    TransferLearningManager();
    ~TransferLearningManager();

    struct TransferResult {
        bool transfer_successful = false;
        double transfer_confidence = 0.0;
        std::vector<std::string> transferred_features;
        std::vector<std::string> adaptation_needed;
        double expected_performance = 0.0;
    };

    TransferResult transfer_to_new_material(const std::string& base_material,
                                           const std::string& new_material,
                                           const std::map<std::string, double>& material_properties);

    TransferResult transfer_to_new_printer(const std::string& base_printer,
                                          const std::string& new_printer,
                                          const std::map<std::string, double>& printer_specs);

    void fine_tune_with_few_shot(const std::vector<TrainingSample>& few_shot_data,
                                 const std::string& target_domain);

    void save_transfer_model(const std::string& filepath);
    void load_transfer_model(const std::string& filepath);

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl;
};

/**
 * @brief Main ML optimization system coordinator
 */
class MLOptimizationSystem {
public:
    MLOptimizationSystem();
    ~MLOptimizationSystem();

    // Core optimization pipeline
    MLEngineeringFeatures extract_features(const geometry::Mesh& mesh);
    QualityPrediction predict_print_quality(const geometry::Mesh& mesh);
    OptimizedParameters optimize_print_parameters(const geometry::Mesh& mesh,
                                                  const config::PrintConfig& base_config);
    FailurePrediction predict_print_failure(const geometry::Mesh& mesh,
                                          const OptimizedParameters& params);

    // Real-time optimization
    void update_with_print_feedback(const QualityPrediction& prediction,
                                   const QualityPrediction& actual_result);
    void adapt_parameters_during_print(const TimeSeriesAnalyzer::PerformanceMetrics& metrics);

    // Model management
    void train_all_models(const std::vector<TrainingSample>& training_data);
    void save_all_models(const std::string& directory);
    void load_all_models(const std::string& directory);

    // Computer vision integration
    ComputerVisionAnalyzer& get_vision_analyzer() { return *vision_analyzer_; }
    void analyze_print_images(const std::vector<std::string>& image_paths);

    // Time series integration
    TimeSeriesAnalyzer& get_time_series_analyzer() { return *time_series_analyzer_; }
    void add_printer_performance_data(const TimeSeriesAnalyzer::PerformanceMetrics& metrics);

    // Transfer learning
    TransferLearningManager& get_transfer_manager() { return *transfer_manager_; }
    void setup_for_new_material(const std::string& material_name);
    void setup_for_new_printer(const std::string& printer_name);

    // System status
    bool is_initialized() const { return initialized_; }
    double get_system_confidence() const;
    std::string get_system_status() const;

    // Configuration
    void enable_auto_learning(bool enable) { auto_learning_enabled_ = enable; }
    void set_confidence_threshold(double threshold) { confidence_threshold_ = threshold; }
    void set_max_training_samples(int max_samples) { max_training_samples_ = max_samples; }

private:
    std::unique_ptr<NeuralNetworkModel> neural_network_;
    std::unique_ptr<RLAgent> rl_agent_;
    std::unique_ptr<ComputerVisionAnalyzer> vision_analyzer_;
    std::unique_ptr<TimeSeriesAnalyzer> time_series_analyzer_;
    std::unique_ptr<TransferLearningManager> transfer_manager_;

    bool initialized_ = false;
    bool auto_learning_enabled_ = true;
    double confidence_threshold_ = 0.8;
    int max_training_samples_ = 10000;

    std::vector<TrainingSample> training_buffer_;
    std::unordered_map<std::string, std::unique_ptr<MLModel>> specialized_models_;

    void initialize_system();
    void auto_update_models();
    void validate_system_consistency();
};

// Factory functions
std::unique_ptr<MLModel> create_model(ModelType type);
std::unique_ptr<MLOptimizationSystem> create_ml_optimization_system();

} // namespace ml
} // namespace turbo_snail