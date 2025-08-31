#include "path_predictor.hpp"
#include "../../core/utils/performance_timer.hpp"
#include "../../core/utils/math_utils.hpp"
#include <random>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>
#include <thread>
#include <future>

namespace mako {
namespace ai {
namespace neural {

// PIMPL implementation for complex neural network
class PathPredictor::Impl {
public:
    // Neural network layers (simplified implementation)
    struct Layer {
        std::vector<std::vector<double>> weights;
        std::vector<double> biases;
        ActivationType activation;
        LayerType type;
        
        // Forward pass
        std::vector<double> forward(const std::vector<double>& input) const {
            std::vector<double> output(biases.size());
            
            // Matrix multiplication: output = input * weights + biases
            for (size_t i = 0; i < output.size(); ++i) {
                output[i] = biases[i];
                for (size_t j = 0; j < input.size() && j < weights.size(); ++j) {
                    output[i] += input[j] * weights[j][i];
                }
                
                // Apply activation function
                output[i] = apply_activation(output[i], activation);
            }
            
            return output;
        }
        
    private:
        double apply_activation(double x, ActivationType activation) const {
            switch (activation) {
                case ActivationType::RELU:
                    return std::max(0.0, x);
                case ActivationType::TANH:
                    return std::tanh(x);
                case ActivationType::SIGMOID:
                    return 1.0 / (1.0 + std::exp(-x));
                case ActivationType::LEAKY_RELU:
                    return x > 0.0 ? x : 0.01 * x;
                case ActivationType::SWISH:
                    return x / (1.0 + std::exp(-x));
                case ActivationType::LINEAR:
                default:
                    return x;
            }
        }
    };
    
    // Network architecture
    std::vector<Layer> layers;
    ModelConfig config;
    
    // Training state
    std::vector<double> feature_means;
    std::vector<double> feature_stds;
    bool is_normalized = false;
    
    // Statistics
    mutable std::vector<double> prediction_times;
    mutable int prediction_count = 0;
    
    // Initialize network architecture
    void initialize_network(const ModelConfig& cfg) {
        config = cfg;
        layers.clear();
        
        if (cfg.use_transformer) {
            build_transformer_network();
        } else {
            build_feedforward_network();
        }
    }
    
    void build_transformer_network() {
        // Simplified transformer architecture
        int input_dim = config.feature_dimension;
        int hidden_dim = config.hidden_dimension;
        int output_dim = config.output_dimension;
        
        // Multi-head self-attention (simplified as dense layer)
        for (int i = 0; i < config.num_layers; ++i) {
            Layer attention_layer;
            attention_layer.type = LayerType::DENSE;
            attention_layer.activation = ActivationType::RELU;
            
            int layer_input = (i == 0) ? input_dim * config.sequence_length : hidden_dim;
            initialize_layer_weights(attention_layer, layer_input, hidden_dim);
            layers.push_back(attention_layer);
            
            // Feed-forward layer
            Layer ff_layer;
            ff_layer.type = LayerType::DENSE;
            ff_layer.activation = ActivationType::RELU;
            initialize_layer_weights(ff_layer, hidden_dim, hidden_dim);
            layers.push_back(ff_layer);
        }
        
        // Output layer
        Layer output_layer;
        output_layer.type = LayerType::DENSE;
        output_layer.activation = ActivationType::LINEAR;
        initialize_layer_weights(output_layer, hidden_dim, output_dim);
        layers.push_back(output_layer);
    }
    
    void build_feedforward_network() {
        // Standard feedforward architecture
        int input_dim = config.feature_dimension * config.sequence_length;
        int hidden_dim = config.hidden_dimension;
        int output_dim = config.output_dimension;
        
        // Input layer
        Layer input_layer;
        input_layer.type = LayerType::DENSE;
        input_layer.activation = ActivationType::RELU;
        initialize_layer_weights(input_layer, input_dim, hidden_dim);
        layers.push_back(input_layer);
        
        // Hidden layers
        for (int i = 0; i < config.num_layers - 1; ++i) {
            Layer hidden_layer;
            hidden_layer.type = LayerType::DENSE;
            hidden_layer.activation = ActivationType::RELU;
            initialize_layer_weights(hidden_layer, hidden_dim, hidden_dim);
            layers.push_back(hidden_layer);
        }
        
        // Output layer
        Layer output_layer;
        output_layer.type = LayerType::DENSE;
        output_layer.activation = ActivationType::LINEAR;
        initialize_layer_weights(output_layer, hidden_dim, output_dim);
        layers.push_back(output_layer);
    }
    
    void initialize_layer_weights(Layer& layer, int input_size, int output_size) {
        std::random_device rd;
        std::mt19937 gen(rd());
        
        // Xavier initialization
        double std_dev = std::sqrt(2.0 / (input_size + output_size));
        std::normal_distribution<double> dist(0.0, std_dev);
        
        layer.weights.resize(input_size);
        for (auto& weight_row : layer.weights) {
            weight_row.resize(output_size);
            for (double& weight : weight_row) {
                weight = dist(gen);
            }
        }
        
        layer.biases.resize(output_size);
        std::fill(layer.biases.begin(), layer.biases.end(), 0.0);
    }
    
    // Forward pass through network
    std::vector<double> forward_pass(const std::vector<double>& input) const {
        auto current_output = input;
        
        for (const auto& layer : layers) {
            current_output = layer.forward(current_output);
        }
        
        return current_output;
    }
    
    // Training implementation (simplified gradient descent)
    void train_network(const std::vector<TrainingSample>& data, const TrainingConfig& config) {
        // This is a simplified training implementation
        // In practice, you'd implement proper backpropagation with Adam optimizer
        
        normalize_training_data(data);
        
        for (int epoch = 0; epoch < config.max_epochs; ++epoch) {
            double total_loss = 0.0;
            
            for (const auto& sample : data) {
                auto input_vector = featurize_sample(sample);
                auto prediction = forward_pass(input_vector);
                auto target = encode_target(sample.target_output);
                
                // Calculate loss (MSE)
                double sample_loss = 0.0;
                for (size_t i = 0; i < prediction.size() && i < target.size(); ++i) {
                    double error = prediction[i] - target[i];
                    sample_loss += error * error;
                }
                total_loss += sample_loss;
                
                // Simplified weight update (in practice, use proper gradients)
                apply_weight_updates(input_vector, prediction, target, config.learning_rate);
            }
            
            if (epoch % 10 == 0) {
                // Print progress (in practice, use proper logging)
                double avg_loss = total_loss / data.size();
                // std::cout << "Epoch " << epoch << ", Loss: " << avg_loss << std::endl;
            }
        }
    }
    
    void normalize_training_data(const std::vector<TrainingSample>& data) {
        if (data.empty()) return;
        
        // Calculate feature statistics
        auto sample_features = featurize_sample(data[0]);
        feature_means.assign(sample_features.size(), 0.0);
        feature_stds.assign(sample_features.size(), 0.0);
        
        // Calculate means
        for (const auto& sample : data) {
            auto features = featurize_sample(sample);
            for (size_t i = 0; i < features.size(); ++i) {
                feature_means[i] += features[i];
            }
        }
        
        for (double& mean : feature_means) {
            mean /= data.size();
        }
        
        // Calculate standard deviations
        for (const auto& sample : data) {
            auto features = featurize_sample(sample);
            for (size_t i = 0; i < features.size(); ++i) {
                double diff = features[i] - feature_means[i];
                feature_stds[i] += diff * diff;
            }
        }
        
        for (double& std : feature_stds) {
            std = std::sqrt(std / data.size());
            if (std < 1e-8) std = 1.0; // Prevent division by zero
        }
        
        is_normalized = true;
    }
    
    std::vector<double> normalize_features(const std::vector<double>& features) const {
        if (!is_normalized) return features;
        
        std::vector<double> normalized(features.size());
        for (size_t i = 0; i < features.size(); ++i) {
            normalized[i] = (features[i] - feature_means[i]) / feature_stds[i];
        }
        
        return normalized;
    }
    
    std::vector<double> featurize_sample(const TrainingSample& sample) const {
        std::vector<double> features;
        features.reserve(config.sequence_length * config.feature_dimension);
        
        // Pad or truncate sequence to fixed length
        int actual_length = std::min(static_cast<int>(sample.input_sequence.size()), config.sequence_length);
        
        for (int i = 0; i < config.sequence_length; ++i) {
            if (i < actual_length) {
                auto path_features = extract_path_features(sample.input_sequence[i]);
                features.insert(features.end(), path_features.begin(), path_features.end());
            } else {
                // Padding with zeros
                features.insert(features.end(), config.feature_dimension, 0.0);
            }
        }
        
        return features;
    }
    
    std::vector<double> extract_path_features(const PathFeature& path) const {
        return {
            path.position.x, path.position.y,
            path.direction.x, path.direction.y,
            path.curvature,
            path.distance_to_wall,
            path.segment_length,
            path.width,
            path.speed,
            path.extrusion_rate,
            path.layer_height,
            static_cast<double>(path.segment_type),
            static_cast<double>(path.layer_number),
            path.infill_density,
            path.is_bridge ? 1.0 : 0.0,
            path.is_overhang ? 1.0 : 0.0,
            path.adhesion_risk,
            path.strength_risk,
            path.warping_risk,
            1.0  // Bias term
        };
    }
    
    std::vector<double> encode_target(const PredictionResult& target) const {
        return {
            target.predicted_width,
            target.predicted_speed,
            target.predicted_extrusion,
            target.predicted_temperature,
            target.strength_score / 100.0,          // Normalize to 0-1
            target.surface_quality / 100.0,         // Normalize to 0-1
            target.adhesion_quality / 100.0,        // Normalize to 0-1
            target.failure_probability
        };
    }
    
    void apply_weight_updates(const std::vector<double>& input, 
                            const std::vector<double>& prediction,
                            const std::vector<double>& target,
                            double learning_rate) {
        // Simplified weight update (not proper backpropagation)
        // In practice, implement proper gradient computation
        
        for (auto& layer : layers) {
            for (auto& weight_row : layer.weights) {
                for (double& weight : weight_row) {
                    // Simple random walk for demonstration
                    std::random_device rd;
                    std::mt19937 gen(rd());
                    std::normal_distribution<double> noise(0.0, learning_rate * 0.1);
                    weight += noise(gen);
                }
            }
        }
    }
};

// PathPredictor implementation
PathPredictor::PathPredictor(const ModelConfig& config) 
    : pimpl_(std::make_unique<Impl>()), config_(config), is_trained_(false) {
    pimpl_->initialize_network(config);
}

PathPredictor::~PathPredictor() = default;

PathPredictor::TrainingResult PathPredictor::train(
    const std::vector<TrainingSample>& training_data,
    const TrainingConfig& config) {
    
    utils::PerformanceTimer timer;
    TrainingResult result;
    
    if (training_data.empty()) {
        result.converged = false;
        return result;
    }
    
    // Train the network
    pimpl_->train_network(training_data, config);
    
    // Evaluate training performance
    result.training_time_minutes = timer.elapsed_ms() / (1000.0 * 60.0);
    result.epochs_completed = config.max_epochs;
    result.converged = true;
    is_trained_ = true;
    
    // Calculate final metrics
    double total_error = 0.0;
    for (const auto& sample : training_data) {
        auto prediction = predict(sample.input_sequence);
        
        // Calculate error (simplified)
        double sample_error = 
            std::abs(prediction.predicted_width - sample.target_output.predicted_width) +
            std::abs(prediction.predicted_speed - sample.target_output.predicted_speed) +
            std::abs(prediction.strength_score - sample.target_output.strength_score);
        
        total_error += sample_error;
    }
    
    result.final_mae = total_error / training_data.size();
    result.prediction_accuracy = std::max(0.0, 100.0 - result.final_mae * 10.0);
    
    return result;
}

PredictionResult PathPredictor::predict(const std::vector<PathFeature>& path_sequence) const {
    if (!is_trained_) {
        PredictionResult empty_result;
        return empty_result;
    }
    
    utils::PerformanceTimer timer;
    
    // Create training sample format for feature extraction
    TrainingSample temp_sample;
    temp_sample.input_sequence = path_sequence;
    
    auto input_features = pimpl_->featurize_sample(temp_sample);
    auto normalized_features = pimpl_->normalize_features(input_features);
    auto raw_output = pimpl_->forward_pass(normalized_features);
    
    // Decode network output
    PredictionResult result;
    if (raw_output.size() >= 8) {
        result.predicted_width = std::clamp(raw_output[0], 0.2, 1.0);
        result.predicted_speed = std::clamp(raw_output[1], 10.0, 200.0);
        result.predicted_extrusion = std::clamp(raw_output[2], 0.5, 2.0);
        result.predicted_temperature = std::clamp(raw_output[3], 180.0, 280.0);
        result.strength_score = std::clamp(raw_output[4] * 100.0, 0.0, 100.0);
        result.surface_quality = std::clamp(raw_output[5] * 100.0, 0.0, 100.0);
        result.adhesion_quality = std::clamp(raw_output[6] * 100.0, 0.0, 100.0);
        result.failure_probability = std::clamp(raw_output[7], 0.0, 1.0);
    }
    
    // Calculate prediction confidence (simplified)
    double variance = 0.0;
    double mean_output = std::accumulate(raw_output.begin(), raw_output.end(), 0.0) / raw_output.size();
    for (double val : raw_output) {
        variance += (val - mean_output) * (val - mean_output);
    }
    variance /= raw_output.size();
    
    result.prediction_confidence = 1.0 / (1.0 + variance); // Higher confidence for lower variance
    result.model_uncertainty = variance;
    
    // Track prediction performance
    pimpl_->prediction_times.push_back(timer.elapsed_ms());
    pimpl_->prediction_count++;
    
    return result;
}

std::vector<PredictionResult> PathPredictor::predict_batch(
    const std::vector<std::vector<PathFeature>>& sequences) const {
    
    std::vector<PredictionResult> results;
    results.reserve(sequences.size());
    
    // Parallel batch processing
    const int num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<PredictionResult>> futures;
    
    for (const auto& sequence : sequences) {
        futures.push_back(std::async(std::launch::async, [this, &sequence]() {
            return predict(sequence);
        }));
    }
    
    for (auto& future : futures) {
        results.push_back(future.get());
    }
    
    return results;
}

double PathPredictor::evaluate(const std::vector<TrainingSample>& test_data) const {
    if (!is_trained_ || test_data.empty()) {
        return 0.0;
    }
    
    double total_accuracy = 0.0;
    
    for (const auto& sample : test_data) {
        auto prediction = predict(sample.input_sequence);
        
        // Calculate accuracy based on multiple metrics
        double width_accuracy = 1.0 - std::abs(prediction.predicted_width - sample.target_output.predicted_width) / sample.target_output.predicted_width;
        double speed_accuracy = 1.0 - std::abs(prediction.predicted_speed - sample.target_output.predicted_speed) / sample.target_output.predicted_speed;
        double quality_accuracy = 1.0 - std::abs(prediction.strength_score - sample.target_output.strength_score) / 100.0;
        
        double sample_accuracy = (width_accuracy + speed_accuracy + quality_accuracy) / 3.0;
        total_accuracy += std::max(0.0, sample_accuracy);
    }
    
    return total_accuracy / test_data.size();
}

PredictionResult PathPredictor::predict_optimal_parameters(
    const geometry::ToolPath& toolpath,
    const std::string& material_type) const {
    
    // Convert toolpath to feature sequence
    auto features = data_utils::extract_path_features(toolpath, config_.sequence_length);
    
    PredictionResult best_result;
    double best_score = -1.0;
    
    // Try different subsequences and find the best prediction
    for (const auto& feature_sequence : features) {
        auto result = predict(feature_sequence);
        
        // Score based on predicted quality metrics
        double composite_score = 
            result.strength_score * 0.4 + 
            result.surface_quality * 0.3 + 
            result.adhesion_quality * 0.3;
        
        if (composite_score > best_score) {
            best_score = composite_score;
            best_result = result;
        }
    }
    
    // Apply material-specific adjustments
    if (material_type == "ABS") {
        best_result.predicted_temperature += 20.0;  // Higher temp for ABS
        best_result.predicted_speed *= 0.9;         // Slightly slower for ABS
    } else if (material_type == "PETG") {
        best_result.predicted_temperature += 10.0;  // Medium temp boost for PETG
        best_result.predicted_speed *= 0.8;         // Slower for PETG
    }
    
    return best_result;
}

bool PathPredictor::save_model(const std::string& filename) const {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    // Save model configuration
    file.write(reinterpret_cast<const char*>(&config_), sizeof(config_));
    file.write(reinterpret_cast<const char*>(&is_trained_), sizeof(is_trained_));
    
    // Save normalization parameters
    size_t means_size = pimpl_->feature_means.size();
    file.write(reinterpret_cast<const char*>(&means_size), sizeof(means_size));
    file.write(reinterpret_cast<const char*>(pimpl_->feature_means.data()), means_size * sizeof(double));
    
    size_t stds_size = pimpl_->feature_stds.size();
    file.write(reinterpret_cast<const char*>(&stds_size), sizeof(stds_size));
    file.write(reinterpret_cast<const char*>(pimpl_->feature_stds.data()), stds_size * sizeof(double));
    
    // Save network weights (simplified)
    size_t num_layers = pimpl_->layers.size();
    file.write(reinterpret_cast<const char*>(&num_layers), sizeof(num_layers));
    
    for (const auto& layer : pimpl_->layers) {
        size_t weights_rows = layer.weights.size();
        size_t weights_cols = weights_rows > 0 ? layer.weights[0].size() : 0;
        
        file.write(reinterpret_cast<const char*>(&weights_rows), sizeof(weights_rows));
        file.write(reinterpret_cast<const char*>(&weights_cols), sizeof(weights_cols));
        
        for (const auto& weight_row : layer.weights) {
            file.write(reinterpret_cast<const char*>(weight_row.data()), weight_row.size() * sizeof(double));
        }
        
        size_t biases_size = layer.biases.size();
        file.write(reinterpret_cast<const char*>(&biases_size), sizeof(biases_size));
        file.write(reinterpret_cast<const char*>(layer.biases.data()), biases_size * sizeof(double));
    }
    
    return true;
}

bool PathPredictor::load_model(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    // Load model configuration
    file.read(reinterpret_cast<char*>(&config_), sizeof(config_));
    file.read(reinterpret_cast<char*>(&is_trained_), sizeof(is_trained_));
    
    // Load normalization parameters
    size_t means_size;
    file.read(reinterpret_cast<char*>(&means_size), sizeof(means_size));
    pimpl_->feature_means.resize(means_size);
    file.read(reinterpret_cast<char*>(pimpl_->feature_means.data()), means_size * sizeof(double));
    
    size_t stds_size;
    file.read(reinterpret_cast<char*>(&stds_size), sizeof(stds_size));
    pimpl_->feature_stds.resize(stds_size);
    file.read(reinterpret_cast<char*>(pimpl_->feature_stds.data()), stds_size * sizeof(double));
    
    pimpl_->is_normalized = true;
    
    // Load network weights
    size_t num_layers;
    file.read(reinterpret_cast<char*>(&num_layers), sizeof(num_layers));
    
    pimpl_->layers.clear();
    pimpl_->layers.resize(num_layers);
    
    for (auto& layer : pimpl_->layers) {
        size_t weights_rows, weights_cols;
        file.read(reinterpret_cast<char*>(&weights_rows), sizeof(weights_rows));
        file.read(reinterpret_cast<char*>(&weights_cols), sizeof(weights_cols));
        
        layer.weights.resize(weights_rows);
        for (auto& weight_row : layer.weights) {
            weight_row.resize(weights_cols);
            file.read(reinterpret_cast<char*>(weight_row.data()), weight_row.size() * sizeof(double));
        }
        
        size_t biases_size;
        file.read(reinterpret_cast<char*>(&biases_size), sizeof(biases_size));
        layer.biases.resize(biases_size);
        file.read(reinterpret_cast<char*>(layer.biases.data()), biases_size * sizeof(double));
    }
    
    return true;
}

// Data utility functions implementation
namespace data_utils {
    std::vector<std::vector<PathFeature>> extract_path_features(
        const geometry::ToolPath& toolpath,
        int sequence_length) {
        
        std::vector<std::vector<PathFeature>> feature_sequences;
        
        if (toolpath.segments.size() < static_cast<size_t>(sequence_length)) {
            return feature_sequences; // Not enough segments
        }
        
        // Sliding window approach
        for (size_t i = 0; i <= toolpath.segments.size() - sequence_length; ++i) {
            std::vector<PathFeature> sequence;
            sequence.reserve(sequence_length);
            
            for (int j = 0; j < sequence_length; ++j) {
                const auto& segment = toolpath.segments[i + j];
                
                PathFeature feature;
                feature.position = segment.start_point;
                feature.direction = {segment.end_point.x - segment.start_point.x,
                                   segment.end_point.y - segment.start_point.y};
                
                // Normalize direction
                double length = std::sqrt(feature.direction.x * feature.direction.x + 
                                        feature.direction.y * feature.direction.y);
                if (length > 0) {
                    feature.direction.x /= length;
                    feature.direction.y /= length;
                }
                
                feature.segment_length = length;
                feature.width = segment.width;
                feature.speed = segment.speed;
                feature.extrusion_rate = segment.extrusion_rate;
                feature.layer_height = 0.2; // Default
                
                // Calculate curvature (simplified)
                if (i + j > 0) {
                    const auto& prev_segment = toolpath.segments[i + j - 1];
                    geometry::Vector2D prev_dir = {prev_segment.end_point.x - prev_segment.start_point.x,
                                                 prev_segment.end_point.y - prev_segment.start_point.y};
                    double prev_length = std::sqrt(prev_dir.x * prev_dir.x + prev_dir.y * prev_dir.y);
                    if (prev_length > 0) {
                        prev_dir.x /= prev_length;
                        prev_dir.y /= prev_length;
                        
                        // Dot product for angle
                        double dot = feature.direction.x * prev_dir.x + feature.direction.y * prev_dir.y;
                        feature.curvature = 1.0 - std::abs(dot); // 0 = straight, 1 = 90° turn
                    }
                }
                
                sequence.push_back(feature);
            }
            
            feature_sequences.push_back(sequence);
        }
        
        return feature_sequences;
    }
    
    std::vector<TrainingSample> generate_synthetic_training_data(
        int num_samples,
        const std::string& material_type) {
        
        std::vector<TrainingSample> synthetic_data;
        synthetic_data.reserve(num_samples);
        
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<double> pos_dist(-100.0, 100.0);
        std::uniform_real_distribution<double> dir_dist(-1.0, 1.0);
        std::uniform_real_distribution<double> param_dist(0.0, 1.0);
        
        for (int i = 0; i < num_samples; ++i) {
            TrainingSample sample;
            sample.material_type = material_type;
            
            // Generate random path sequence
            int sequence_length = 16 + (gen() % 17); // 16-32 segments
            sample.input_sequence.reserve(sequence_length);
            
            for (int j = 0; j < sequence_length; ++j) {
                PathFeature feature;
                feature.position = {pos_dist(gen), pos_dist(gen)};
                feature.direction = {dir_dist(gen), dir_dist(gen)};
                
                // Normalize direction
                double length = std::sqrt(feature.direction.x * feature.direction.x + 
                                        feature.direction.y * feature.direction.y);
                if (length > 0) {
                    feature.direction.x /= length;
                    feature.direction.y /= length;
                }
                
                feature.curvature = param_dist(gen);
                feature.distance_to_wall = param_dist(gen) * 10.0;
                feature.segment_length = 0.5 + param_dist(gen) * 2.0;
                feature.width = 0.2 + param_dist(gen) * 0.6;
                feature.speed = 20.0 + param_dist(gen) * 80.0;
                feature.extrusion_rate = 0.8 + param_dist(gen) * 0.4;
                feature.layer_height = 0.1 + param_dist(gen) * 0.3;
                
                sample.input_sequence.push_back(feature);
            }
            
            // Generate target output based on input features
            double avg_width = 0.0, avg_speed = 0.0, avg_curvature = 0.0;
            for (const auto& feature : sample.input_sequence) {
                avg_width += feature.width;
                avg_speed += feature.speed;
                avg_curvature += feature.curvature;
            }
            avg_width /= sequence_length;
            avg_speed /= sequence_length;
            avg_curvature /= sequence_length;
            
            // Synthetic relationships (these would be learned from real data)
            sample.target_output.predicted_width = avg_width * (1.0 + param_dist(gen) * 0.2);
            sample.target_output.predicted_speed = avg_speed * (1.0 + (param_dist(gen) - 0.5) * 0.3);
            sample.target_output.predicted_extrusion = 0.9 + param_dist(gen) * 0.2;
            
            // Material-specific temperatures
            if (material_type == "PLA") {
                sample.target_output.predicted_temperature = 200.0 + param_dist(gen) * 20.0;
            } else if (material_type == "ABS") {
                sample.target_output.predicted_temperature = 230.0 + param_dist(gen) * 30.0;
            } else {
                sample.target_output.predicted_temperature = 220.0 + param_dist(gen) * 25.0;
            }
            
            // Quality scores based on synthetic relationships
            sample.target_output.strength_score = 70.0 + (1.0 - avg_curvature) * 25.0;
            sample.target_output.surface_quality = 60.0 + (100.0 - avg_speed) * 0.3;
            sample.target_output.adhesion_quality = 50.0 + avg_width * 50.0;
            sample.target_output.failure_probability = avg_curvature * 0.5 + param_dist(gen) * 0.3;
            
            synthetic_data.push_back(sample);
        }
        
        return synthetic_data;
    }
    
    double calculate_prediction_accuracy(
        const std::vector<PredictionResult>& predictions,
        const std::vector<PredictionResult>& ground_truth,
        double tolerance) {
        
        if (predictions.size() != ground_truth.size() || predictions.empty()) {
            return 0.0;
        }
        
        double total_accuracy = 0.0;
        
        for (size_t i = 0; i < predictions.size(); ++i) {
            const auto& pred = predictions[i];
            const auto& truth = ground_truth[i];
            
            // Calculate relative errors
            double width_error = std::abs(pred.predicted_width - truth.predicted_width) / truth.predicted_width;
            double speed_error = std::abs(pred.predicted_speed - truth.predicted_speed) / truth.predicted_speed;
            double temp_error = std::abs(pred.predicted_temperature - truth.predicted_temperature) / truth.predicted_temperature;
            
            // Count as accurate if all errors are within tolerance
            bool is_accurate = (width_error < tolerance) && (speed_error < tolerance) && (temp_error < tolerance);
            total_accuracy += is_accurate ? 1.0 : 0.0;
        }
        
        return total_accuracy / predictions.size();
    }
}

} // namespace neural
} // namespace ai
} // namespace mako