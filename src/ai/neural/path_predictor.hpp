#pragma once

#include "../../core/geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <functional>

namespace mako {
namespace ai {
namespace neural {

// Neural network layer types
enum class LayerType {
    DENSE,          // Fully connected layer
    CONV1D,         // 1D convolution for path sequences
    LSTM,           // Long Short-Term Memory for temporal patterns
    ATTENTION,      // Self-attention mechanism
    DROPOUT         // Regularization layer
};

// Activation functions
enum class ActivationType {
    RELU,           // Rectified Linear Unit
    TANH,           // Hyperbolic tangent
    SIGMOID,        // Sigmoid function
    LEAKY_RELU,     // Leaky ReLU
    SWISH,          // Swish activation
    LINEAR          // Linear (no activation)
};

// Neural network layer configuration
struct LayerConfig {
    LayerType type = LayerType::DENSE;
    ActivationType activation = ActivationType::RELU;
    int input_size = 0;
    int output_size = 0;
    double dropout_rate = 0.0;
    
    // Layer-specific parameters
    int kernel_size = 3;        // For convolution layers
    int lstm_units = 64;        // For LSTM layers
    int attention_heads = 8;    // For attention layers
    bool use_bias = true;
    
    // Regularization
    double l1_regularization = 0.0;
    double l2_regularization = 0.0;
};

// Training configuration
struct TrainingConfig {
    // Optimization parameters
    double learning_rate = 0.001;
    double beta1 = 0.9;         // Adam optimizer momentum
    double beta2 = 0.999;       // Adam optimizer RMS decay
    double epsilon = 1e-8;      // Adam optimizer epsilon
    
    // Training parameters
    int batch_size = 32;
    int max_epochs = 100;
    double validation_split = 0.2;
    int patience = 10;          // Early stopping patience
    
    // Data augmentation
    bool use_data_augmentation = true;
    double noise_level = 0.01;
    double rotation_augmentation = 5.0;  // degrees
    
    // Regularization
    double gradient_clip_norm = 1.0;
    bool use_batch_normalization = true;
};

// Path feature representation for neural networks
struct PathFeature {
    // Geometric features
    geometry::Point2D position;
    geometry::Vector2D direction;
    double curvature = 0.0;
    double distance_to_wall = 0.0;
    double segment_length = 0.0;
    
    // Print parameters
    double width = 0.4;
    double speed = 50.0;
    double extrusion_rate = 1.0;
    double layer_height = 0.2;
    
    // Context features
    int segment_type = 0;       // 0=perimeter, 1=infill, 2=support
    int layer_number = 0;
    double infill_density = 0.2;
    bool is_bridge = false;
    bool is_overhang = false;
    
    // Quality indicators
    double adhesion_risk = 0.0;
    double strength_risk = 0.0;
    double warping_risk = 0.0;
};

// Neural network prediction output
struct PredictionResult {
    // Optimal path parameters
    double predicted_width = 0.4;
    double predicted_speed = 50.0;
    double predicted_extrusion = 1.0;
    double predicted_temperature = 210.0;
    
    // Quality predictions
    double strength_score = 0.0;        // 0-100
    double surface_quality = 0.0;       // 0-100
    double adhesion_quality = 0.0;      // 0-100
    double failure_probability = 0.0;   // 0-1
    
    // Confidence metrics
    double prediction_confidence = 0.0; // 0-1
    double model_uncertainty = 0.0;     // 0-1
    
    // Feature importance (for interpretability)
    std::vector<double> feature_importance;
};

// Training data sample
struct TrainingSample {
    std::vector<PathFeature> input_sequence;
    PredictionResult target_output;
    double sample_weight = 1.0;
    
    // Metadata
    std::string model_name;
    std::string material_type = "PLA";
    double actual_print_quality = 0.0;  // Ground truth if available
};

// Advanced neural path predictor with transformer architecture
class PathPredictor {
public:
    // Model configuration
    struct ModelConfig {
        // Architecture parameters
        int sequence_length = 32;       // Number of path segments to analyze
        int feature_dimension = 20;     // Size of input feature vector
        int hidden_dimension = 256;     // Hidden layer size
        int num_layers = 6;             // Number of transformer layers
        int num_attention_heads = 8;    // Multi-head attention
        
        // Output dimensions
        int output_dimension = 8;       // Number of predicted parameters
        
        // Model type selection
        bool use_transformer = true;    // Use transformer vs LSTM
        bool use_residual_connections = true;
        bool use_layer_normalization = true;
        
        // Advanced features
        bool enable_self_attention = true;
        bool enable_cross_attention = false;  // For multi-modal inputs
        bool enable_positional_encoding = true;
    };
    
    // Training result with comprehensive metrics
    struct TrainingResult {
        // Loss metrics
        std::vector<double> training_loss;
        std::vector<double> validation_loss;
        std::vector<double> test_accuracy;
        
        // Performance metrics
        double final_mse = 0.0;
        double final_mae = 0.0;
        double r2_score = 0.0;
        
        // Training info
        int epochs_completed = 0;
        double training_time_minutes = 0.0;
        bool converged = false;
        
        // Model evaluation
        double prediction_accuracy = 0.0;   // % predictions within tolerance
        double quality_correlation = 0.0;   // Correlation with actual quality
        
        // Interpretability
        std::vector<std::string> most_important_features;
        std::vector<double> feature_importance_scores;
    };
    
    // Constructor and initialization
    PathPredictor(const ModelConfig& config = ModelConfig{});
    ~PathPredictor();
    
    // Model training
    TrainingResult train(
        const std::vector<TrainingSample>& training_data,
        const TrainingConfig& config = TrainingConfig{});
    
    TrainingResult train_with_validation(
        const std::vector<TrainingSample>& training_data,
        const std::vector<TrainingSample>& validation_data,
        const TrainingConfig& config);
    
    // Prediction interface
    PredictionResult predict(const std::vector<PathFeature>& path_sequence) const;
    
    std::vector<PredictionResult> predict_batch(
        const std::vector<std::vector<PathFeature>>& sequences) const;
    
    // Advanced prediction with uncertainty quantification
    PredictionResult predict_with_uncertainty(
        const std::vector<PathFeature>& path_sequence,
        int num_samples = 100) const;
    
    // Model evaluation and validation
    double evaluate(const std::vector<TrainingSample>& test_data) const;
    
    std::vector<double> cross_validate(
        const std::vector<TrainingSample>& data,
        int num_folds = 5) const;
    
    // Feature analysis and interpretability
    std::vector<double> analyze_feature_importance(
        const std::vector<TrainingSample>& data) const;
    
    std::vector<PathFeature> generate_adversarial_examples(
        const std::vector<PathFeature>& base_sequence) const;
    
    // Model persistence
    bool save_model(const std::string& filename) const;
    bool load_model(const std::string& filename);
    
    // Model optimization and compression
    void optimize_for_inference();
    void quantize_weights(int bits = 8);
    void prune_weights(double threshold = 0.01);
    
    // Transfer learning and fine-tuning
    bool load_pretrained_weights(const std::string& pretrained_model);
    TrainingResult fine_tune(
        const std::vector<TrainingSample>& domain_data,
        const TrainingConfig& config);
    
    // Specialized prediction modes
    PredictionResult predict_optimal_parameters(
        const geometry::ToolPath& toolpath,
        const std::string& material_type = "PLA") const;
    
    std::vector<geometry::Point2D> predict_failure_points(
        const geometry::ToolPath& toolpath,
        double threshold = 0.7) const;
    
    double predict_print_quality(
        const geometry::ToolPath& toolpath,
        const std::vector<double>& print_parameters) const;
    
    // Real-time adaptation
    void update_model_online(const TrainingSample& new_sample);
    void reset_online_learning();
    
private:
    class Impl; // PIMPL idiom for complex neural network implementation
    std::unique_ptr<Impl> pimpl_;
    
    ModelConfig config_;
    bool is_trained_;
    
    // Internal helper methods
    std::vector<double> featurize_path_sequence(const std::vector<PathFeature>& sequence) const;
    PredictionResult decode_network_output(const std::vector<double>& raw_output) const;
    std::vector<TrainingSample> augment_training_data(const std::vector<TrainingSample>& data) const;
    
    // Network architecture builders
    void build_transformer_architecture();
    void build_lstm_architecture();
    void build_hybrid_architecture();
    
    // Training utilities
    void apply_regularization();
    bool check_convergence(const std::vector<double>& loss_history) const;
    void update_learning_rate(int epoch, const TrainingConfig& config);
};

// Utility functions for neural network data preparation
namespace data_utils {
    // Convert toolpath to feature sequences
    std::vector<std::vector<PathFeature>> extract_path_features(
        const geometry::ToolPath& toolpath,
        int sequence_length = 32);
    
    // Data preprocessing and normalization
    std::vector<TrainingSample> normalize_training_data(
        const std::vector<TrainingSample>& raw_data);
    
    // Synthetic data generation for pre-training
    std::vector<TrainingSample> generate_synthetic_training_data(
        int num_samples = 10000,
        const std::string& material_type = "PLA");
    
    // Data augmentation strategies
    std::vector<TrainingSample> augment_with_noise(
        const std::vector<TrainingSample>& data,
        double noise_level = 0.01);
    
    std::vector<TrainingSample> augment_with_rotation(
        const std::vector<TrainingSample>& data,
        double max_angle = 5.0);
    
    // Quality metrics calculation
    double calculate_prediction_accuracy(
        const std::vector<PredictionResult>& predictions,
        const std::vector<PredictionResult>& ground_truth,
        double tolerance = 0.1);
    
    double calculate_correlation(
        const std::vector<double>& predicted,
        const std::vector<double>& actual);
}

// Pre-trained model registry
namespace models {
    // Load pre-trained models for different materials and use cases
    std::unique_ptr<PathPredictor> load_pla_model();
    std::unique_ptr<PathPredictor> load_abs_model();
    std::unique_ptr<PathPredictor> load_petg_model();
    
    // Specialized models
    std::unique_ptr<PathPredictor> load_speed_optimizer_model();
    std::unique_ptr<PathPredictor> load_quality_predictor_model();
    std::unique_ptr<PathPredictor> load_failure_detector_model();
    
    // Model ensemble for robust predictions
    class ModelEnsemble {
    public:
        void add_model(std::unique_ptr<PathPredictor> model, double weight = 1.0);
        PredictionResult predict_ensemble(const std::vector<PathFeature>& sequence) const;
        double get_prediction_confidence(const std::vector<PathFeature>& sequence) const;
        
    private:
        std::vector<std::pair<std::unique_ptr<PathPredictor>, double>> models_;
    };
}

} // namespace neural
} // namespace ai
} // namespace mako