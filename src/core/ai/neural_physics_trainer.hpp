#pragma once
#include "../performance/parallel_physics_engine.hpp"
#include "../../algorithms/width_distribution/physics_failure_predictor.hpp"
#include <vector>
#include <memory>
#include <string>
#include <unordered_map>
#include <functional>
#include <random>

namespace mako::core::ai {

// Advanced neural network training framework for physics-informed 3D printing
class NeuralPhysicsTrainer {
public:
    // Neural network architectures for different physics domains
    enum class NetworkArchitecture {
        PHYSICS_INFORMED_CNN,      // Convolutional for spatial thermal patterns
        TRANSFORMER_ATTENTION,     // Attention mechanism for sequence prediction
        GRAPH_NEURAL_NETWORK,      // GNN for mesh topology understanding
        RESIDUAL_PHYSICS_NET,      // ResNet with physics constraints
        HYBRID_CNN_LSTM,          // Combined spatial-temporal modeling
        MULTI_MODAL_FUSION        // Multiple input types (geometry, thermal, material)
    };
    
    // Training data structures
    struct PhysicsTrainingData {
        // Input features
        struct InputFeatures {
            std::vector<float> geometry_features;     // Volume, surface area, complexity
            std::vector<float> material_properties;   // Thermal, mechanical properties
            std::vector<float> printing_parameters;   // Temperature, speed, layer height
            std::vector<float> environmental_data;    // Ambient temp, humidity
            std::vector<float> thermal_field_2d;     // Spatial thermal distribution
            std::vector<float> stress_field_2d;      // Spatial stress distribution
            int num_layers = 0;
            int layer_index = 0;
        };
        
        // Ground truth labels
        struct OutputLabels {
            float warping_probability = 0.0f;
            float adhesion_strength = 0.0f;
            float dimensional_accuracy = 0.0f;
            float support_success_rate = 0.0f;
            float overall_success_probability = 0.0f;
            std::vector<float> failure_mode_probabilities; // 7 failure modes
            std::vector<float> optimal_parameters;          // Optimized print settings
            float print_time_estimate = 0.0f;
        };
        
        InputFeatures inputs;
        OutputLabels labels;
        std::string data_source;     // "simulation", "real_print", "historical"
        float data_quality_score = 1.0f;
        uint64_t timestamp_ms = 0;
    };
    
    // Model configuration and hyperparameters
    struct TrainingConfig {
        NetworkArchitecture architecture = NetworkArchitecture::PHYSICS_INFORMED_CNN;
        int batch_size = 64;
        float learning_rate = 0.001f;
        int num_epochs = 1000;
        float validation_split = 0.2f;
        float test_split = 0.1f;
        
        // Regularization
        float dropout_rate = 0.3f;
        float l2_regularization = 0.0001f;
        bool batch_normalization = true;
        
        // Physics constraints
        bool enforce_physics_constraints = true;
        float physics_loss_weight = 0.3f;
        float conservation_loss_weight = 0.1f;
        
        // Advanced training techniques
        bool use_early_stopping = true;
        int early_stopping_patience = 50;
        bool use_learning_rate_scheduling = true;
        bool use_data_augmentation = true;
        bool use_adversarial_training = false;
        
        // Model architecture specifics
        std::vector<int> hidden_layer_sizes = {512, 256, 128, 64};
        int attention_heads = 8;           // For transformer
        int cnn_filters = 64;              // For CNN layers
        int lstm_units = 128;              // For LSTM components
        float residual_connection_ratio = 0.3f;
        
        std::string model_save_path = "./models/";
        int save_checkpoint_every_n_epochs = 100;
        bool enable_tensorboard_logging = true;
    };
    
    // Training progress and metrics
    struct TrainingMetrics {
        std::vector<float> train_loss_history;
        std::vector<float> validation_loss_history;
        std::vector<float> test_accuracy_history;
        
        // Physics-specific metrics
        std::vector<float> physics_constraint_violation_history;
        std::vector<float> warping_prediction_accuracy_history;
        std::vector<float> failure_mode_precision_history;
        std::vector<float> parameter_optimization_quality_history;
        
        float current_train_loss = 0.0f;
        float current_validation_loss = 0.0f;
        float current_test_accuracy = 0.0f;
        float best_validation_accuracy = 0.0f;
        int epochs_without_improvement = 0;
        
        bool converged = false;
        std::string convergence_reason;
        uint64_t training_time_ms = 0;
        uint64_t inference_time_per_sample_us = 0;
    };

public:
    explicit NeuralPhysicsTrainer(const TrainingConfig& config = {});
    ~NeuralPhysicsTrainer();
    
    // Data management
    void add_training_data(const PhysicsTrainingData& data);
    void add_training_batch(const std::vector<PhysicsTrainingData>& batch);
    void load_training_data_from_file(const std::string& filepath);
    void save_training_data_to_file(const std::string& filepath) const;
    
    // Data preprocessing and augmentation
    void preprocess_data();
    void normalize_features();
    void augment_training_data(int augmentation_factor = 3);
    void balance_failure_mode_classes();
    
    // Model architecture construction
    void build_physics_informed_cnn();
    void build_transformer_attention_model();
    void build_graph_neural_network();
    void build_hybrid_multimodal_model();
    
    // Training pipeline
    std::future<TrainingMetrics> train_async();
    TrainingMetrics train_synchronous();
    void pause_training();
    void resume_training();
    void stop_training();
    
    // Model evaluation and validation
    struct EvaluationResults {
        float overall_accuracy = 0.0f;
        float mean_absolute_error = 0.0f;
        float physics_constraint_satisfaction = 0.0f;
        
        // Per-failure-mode metrics
        std::unordered_map<std::string, float> failure_mode_precision;
        std::unordered_map<std::string, float> failure_mode_recall;
        std::unordered_map<std::string, float> failure_mode_f1_score;
        
        // Regression metrics for continuous outputs
        float warping_prediction_r2 = 0.0f;
        float parameter_optimization_correlation = 0.0f;
        float time_estimation_mae = 0.0f;
        
        std::vector<std::string> validation_details;
    };
    
    EvaluationResults evaluate_model(const std::vector<PhysicsTrainingData>& test_data);
    EvaluationResults cross_validate(int num_folds = 5);
    
    // Real-time inference
    struct PredictionResult {
        algorithms::PhysicsFailurePredictor::PredictionResult physics_prediction;
        algorithms::PrintingConditions optimized_parameters;
        float confidence_score = 0.0f;
        std::vector<float> feature_importance_scores;
        uint64_t inference_time_us = 0;
    };
    
    PredictionResult predict(const PhysicsTrainingData::InputFeatures& inputs);
    std::vector<PredictionResult> predict_batch(
        const std::vector<PhysicsTrainingData::InputFeatures>& inputs_batch
    );
    
    // Model persistence and deployment
    void save_model(const std::string& filepath);
    void load_model(const std::string& filepath);
    void export_model_onnx(const std::string& filepath);
    void export_model_tensorrt(const std::string& filepath);
    
    // Advanced training techniques
    void enable_transfer_learning(const std::string& pretrained_model_path);
    void fine_tune_on_domain_specific_data(
        const std::vector<PhysicsTrainingData>& domain_data,
        int fine_tuning_epochs = 100
    );
    
    // Continuous learning from real prints
    void update_model_with_real_print_outcome(
        const PhysicsTrainingData::InputFeatures& print_inputs,
        bool print_success,
        const std::vector<algorithms::FailureMode>& observed_failures = {}
    );
    
    // Feature engineering and analysis
    struct FeatureAnalysis {
        std::vector<std::pair<std::string, float>> feature_importance_ranking;
        std::vector<std::pair<std::string, std::string>> feature_correlations;
        std::unordered_map<std::string, float> physics_constraint_violations;
        std::vector<std::string> recommended_feature_additions;
    };
    
    FeatureAnalysis analyze_feature_importance();
    std::vector<PhysicsTrainingData::InputFeatures> generate_synthetic_data(
        int num_samples,
        const std::string& generation_strategy = "physics_guided"
    );
    
    // Model interpretability and debugging
    struct ModelInterpretation {
        std::vector<float> layer_activations;
        std::vector<std::pair<std::string, float>> decision_factors;
        std::string failure_mode_reasoning;
        std::vector<float> parameter_sensitivity_analysis;
        std::string confidence_explanation;
    };
    
    ModelInterpretation explain_prediction(
        const PhysicsTrainingData::InputFeatures& inputs,
        const PredictionResult& prediction
    );
    
    // Performance monitoring and optimization
    TrainingMetrics get_training_metrics() const { return m_metrics; }
    void reset_metrics();
    void optimize_inference_performance();
    void benchmark_inference_speed(int num_iterations = 1000);
    
    // Hardware utilization
    void enable_gpu_training(bool enable = true);
    void set_memory_limit(size_t max_memory_mb);
    void enable_mixed_precision_training(bool enable = true);
    void enable_distributed_training(const std::vector<std::string>& gpu_devices = {});

private:
    TrainingConfig m_config;
    TrainingMetrics m_metrics;
    std::vector<PhysicsTrainingData> m_training_data;
    std::vector<PhysicsTrainingData> m_validation_data;
    std::vector<PhysicsTrainingData> m_test_data;
    
    // Neural network implementation (using backend like PyTorch C++, TensorFlow C++, etc.)
    std::unique_ptr<void> m_model_impl;  // Type-erased model implementation
    std::unique_ptr<void> m_optimizer;   // Type-erased optimizer
    std::unique_ptr<void> m_scheduler;   // Type-erased learning rate scheduler
    
    // Training state
    std::atomic<bool> m_training_in_progress{false};
    std::atomic<bool> m_training_paused{false};
    std::atomic<bool> m_stop_requested{false};
    std::atomic<int> m_current_epoch{0};
    
    // Data preprocessing
    struct NormalizationParams {
        std::vector<float> feature_means;
        std::vector<float> feature_stds;
        std::vector<float> label_mins;
        std::vector<float> label_maxs;
        bool initialized = false;
    } m_normalization_params;
    
    // Physics constraints implementation
    class PhysicsConstraintLayer {
    public:
        PhysicsConstraintLayer();
        
        // Enforce conservation laws
        std::vector<float> apply_energy_conservation(const std::vector<float>& outputs);
        std::vector<float> apply_mass_conservation(const std::vector<float>& outputs);
        std::vector<float> apply_momentum_conservation(const std::vector<float>& outputs);
        
        // Apply physical bounds
        std::vector<float> apply_temperature_bounds(const std::vector<float>& temperatures);
        std::vector<float> apply_probability_bounds(const std::vector<float>& probabilities);
        std::vector<float> apply_material_property_bounds(const std::vector<float>& properties);
        
        float calculate_physics_violation_penalty(const std::vector<float>& outputs);
        
    private:
        struct PhysicsConstants {
            float max_temperature = 350.0f;    // Maximum realistic nozzle temperature
            float min_temperature = 150.0f;    // Minimum extrusion temperature
            float max_stress = 100.0f;         // Maximum realistic stress (MPa)
            float gravity = 9.81f;             // Gravitational acceleration
            float stefan_boltzmann = 5.67e-8f; // Stefan-Boltzmann constant
        } m_physics_constants;
    };
    
    std::unique_ptr<PhysicsConstraintLayer> m_physics_constraints;
    
    // Data augmentation techniques
    PhysicsTrainingData apply_geometric_augmentation(const PhysicsTrainingData& data);
    PhysicsTrainingData apply_thermal_noise_augmentation(const PhysicsTrainingData& data);
    PhysicsTrainingData apply_parameter_variation_augmentation(const PhysicsTrainingData& data);
    
    // Training utilities
    void split_data_train_val_test();
    void shuffle_training_data();
    std::vector<std::vector<PhysicsTrainingData>> create_training_batches();
    
    float calculate_loss(
        const std::vector<PhysicsTrainingData::OutputLabels>& predictions,
        const std::vector<PhysicsTrainingData::OutputLabels>& ground_truth
    );
    
    float calculate_physics_loss(
        const std::vector<PhysicsTrainingData::OutputLabels>& predictions
    );
    
    void update_training_metrics(float train_loss, float val_loss, float test_accuracy);
    
    // Model architecture builders
    void add_convolutional_layers(int num_filters, int kernel_size);
    void add_attention_mechanism(int attention_heads, int key_dim);
    void add_residual_connection();
    void add_physics_constraint_layer();
    void add_multi_modal_fusion_layer();
    
    // Hardware optimization
    bool m_gpu_enabled = false;
    std::vector<std::string> m_gpu_devices;
    size_t m_memory_limit_mb = 0;
    bool m_mixed_precision_enabled = false;
    bool m_distributed_training_enabled = false;
    
    // Random number generation for data augmentation
    std::mt19937 m_rng;
    std::uniform_real_distribution<float> m_uniform_dist;
    std::normal_distribution<float> m_normal_dist;
    
    // Performance profiling
    struct ProfilingData {
        uint64_t forward_pass_time_us = 0;
        uint64_t backward_pass_time_us = 0;
        uint64_t data_loading_time_us = 0;
        uint64_t physics_constraint_time_us = 0;
        size_t peak_memory_usage_mb = 0;
        float gpu_utilization_percent = 0.0f;
    } m_profiling_data;
    
    void profile_training_step();
    void optimize_memory_usage();
};

// Utility functions for neural physics training
namespace neural_physics_utils {
    
    // Convert physics simulation data to training format
    std::vector<NeuralPhysicsTrainer::PhysicsTrainingData> 
    convert_simulation_results_to_training_data(
        const std::vector<performance::ParallelPhysicsEngine::ValidationResult>& sim_results
    );
    
    // Generate synthetic training data using physics models
    std::vector<NeuralPhysicsTrainer::PhysicsTrainingData>
    generate_physics_guided_synthetic_data(
        int num_samples,
        const std::vector<std::string>& material_types = {"PLA", "ABS", "PETG"},
        const std::vector<float>& complexity_ranges = {0.1f, 1.0f}
    );
    
    // Data quality assessment
    float assess_training_data_quality(
        const std::vector<NeuralPhysicsTrainer::PhysicsTrainingData>& data
    );
    
    void remove_outliers_and_noise(
        std::vector<NeuralPhysicsTrainer::PhysicsTrainingData>& data,
        float outlier_threshold = 2.5f
    );
    
    // Feature engineering helpers
    std::vector<float> extract_geometric_complexity_features(
        const algorithms::PhysicsFailurePredictor::PrintGeometry& geometry
    );
    
    std::vector<float> extract_thermal_pattern_features(
        const std::vector<algorithms::ThermalField>& thermal_history
    );
    
    std::vector<float> extract_material_interaction_features(
        const algorithms::MaterialProperties& props,
        const algorithms::PrintingConditions& conditions
    );
    
    // Model validation utilities
    bool validate_physics_consistency(
        const NeuralPhysicsTrainer::PredictionResult& prediction
    );
    
    std::vector<std::string> identify_model_weaknesses(
        const NeuralPhysicsTrainer::EvaluationResults& evaluation
    );
}

} // namespace mako::core::ai