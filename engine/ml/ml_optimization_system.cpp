/**
 * @file ml_optimization_system.cpp
 * @brief Implementation of comprehensive ML optimization system for 3D printing
 */

#include "ml_optimization_system.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace ml {

// =============================================================================
// Neural Network Implementation
// =============================================================================

struct NeuralNetworkModel::Impl {
    struct Layer {
        std::vector<std::vector<double>> weights;
        std::vector<double> biases;
        std::vector<double> activations;
        std::vector<double> deltas;
        std::string activation_function;
    };

    std::vector<Layer> layers;
    double learning_rate = 0.001;
    int epochs = 100;
    int batch_size = 32;
    double confidence = 0.0;
    bool trained = false;

    // Network architecture for quality prediction
    void initialize_network() {
        // Input layer: 20 features from MLEngineeringFeatures
        // Hidden layers: 64 -> 32 -> 16 neurons
        // Output layers: Quality (5) + Parameters (12) + Failure (5) = 22 outputs

        layers.resize(5); // Input, Hidden1, Hidden2, Hidden3, Output

        // Initialize weights with Xavier/Glorot initialization
        std::random_device rd;
        std::mt19937 gen(rd());

        auto initialize_weights = [&](int input_size, int output_size) {
            std::vector<std::vector<double>> weights(output_size, std::vector<double>(input_size));
            double scale = std::sqrt(2.0 / (input_size + output_size));
            std::normal_distribution<double> dist(0.0, scale);

            for (int i = 0; i < output_size; ++i) {
                for (int j = 0; j < input_size; ++j) {
                    weights[i][j] = dist(gen);
                }
            }
            return weights;
        };

        // Layer 0: Input (20) -> Hidden1 (64)
        layers[0].weights = initialize_weights(20, 64);
        layers[0].biases.resize(64, 0.0);
        layers[0].activation_function = "relu";

        // Layer 1: Hidden1 (64) -> Hidden2 (32)
        layers[1].weights = initialize_weights(64, 32);
        layers[1].biases.resize(32, 0.0);
        layers[1].activation_function = "relu";

        // Layer 2: Hidden2 (32) -> Hidden3 (16)
        layers[2].weights = initialize_weights(32, 16);
        layers[2].biases.resize(16, 0.0);
        layers[2].activation_function = "relu";

        // Layer 3: Hidden3 (16) -> Output (22)
        layers[3].weights = initialize_weights(16, 22);
        layers[3].biases.resize(22, 0.0);
        layers[3].activation_function = "sigmoid";

        for (auto& layer : layers) {
            layer.activations.resize(layer.biases.size(), 0.0);
            layer.deltas.resize(layer.biases.size(), 0.0);
        }
    }

    std::vector<double> forward_propagation(const std::vector<double>& input) {
        std::vector<double> current = input;

        for (const auto& layer : layers) {
            std::vector<double> next(layer.biases.size(), 0.0);

            // Matrix multiplication
            for (size_t i = 0; i < layer.weights.size(); ++i) {
                double sum = layer.biases[i];
                for (size_t j = 0; j < layer.weights[i].size(); ++j) {
                    sum += layer.weights[i][j] * current[j];
                }
                next[i] = sum;
            }

            // Apply activation function
            for (size_t i = 0; i < next.size(); ++i) {
                if (layer.activation_function == "relu") {
                    next[i] = std::max(0.0, next[i]);
                } else if (layer.activation_function == "sigmoid") {
                    next[i] = 1.0 / (1.0 + std::exp(-next[i]));
                }
            }

            current = next;
        }

        return current;
    }

    double relu(double x) { return std::max(0.0, x); }
    double relu_derivative(double x) { return x > 0 ? 1.0 : 0.0; }
    double sigmoid(double x) { return 1.0 / (1.0 + std::exp(-x)); }
    double sigmoid_derivative(double x) { return x * (1.0 - x); }

    void backward_propagation(const std::vector<double>& input,
                             const std::vector<double>& target,
                             const std::vector<double>& output) {
        // Calculate output layer deltas
        std::vector<std::vector<double>> all_deltas(layers.size());

        // Output layer
        const auto& output_layer = layers.back();
        all_deltas.back().resize(output_layer.biases.size());
        for (size_t i = 0; i < output.size(); ++i) {
            double error = target[i] - output[i];
            all_deltas.back()[i] = error * sigmoid_derivative(output[i]);
        }

        // Hidden layers
        for (int l = static_cast<int>(layers.size()) - 2; l >= 0; --l) {
            const auto& current_layer = layers[l];
            const auto& next_layer = layers[l + 1];
            all_deltas[l].resize(current_layer.biases.size());

            for (size_t i = 0; i < current_layer.biases.size(); ++i) {
                double sum = 0.0;
                for (size_t j = 0; j < next_layer.biases.size(); ++j) {
                    sum += next_layer.weights[j][i] * all_deltas[l + 1][j];
                }
                all_deltas[l][i] = sum * relu_derivative(current_layer.activations[i]);
            }
        }

        // Update weights
        std::vector<double> activations = input;
        for (size_t l = 0; l < layers.size(); ++l) {
            auto& layer = layers[l];
            for (size_t i = 0; i < layer.weights.size(); ++i) {
                for (size_t j = 0; j < layer.weights[i].size(); ++j) {
                    layer.weights[i][j] += learning_rate * all_deltas[l][i] * activations[j];
                }
                layer.biases[i] += learning_rate * all_deltas[l][i];
            }

            if (l < layers.size() - 1) {
                activations = layer.activations;
            }
        }
    }

    std::vector<double> features_to_vector(const MLEngineeringFeatures& features) {
        return {
            features.surface_area,
            features.volume,
            features.bounding_box_volume,
            features.aspect_ratio_xy,
            features.aspect_ratio_xz,
            features.aspect_ratio_yz,
            static_cast<double>(features.triangle_count) / 1000.0,  // Normalize
            static_cast<double>(features.vertex_count) / 1000.0,
            features.edge_density,
            features.curvature_variance,
            static_cast<double>(features.hole_count),
            features.overhang_ratio,
            features.support_complexity,
            features.wall_thickness_variance,
            features.detail_density,
            features.bridge_length_max,
            features.genus_estimate,
            features.connectivity_score,
            features.manifold_score,
            features.size_score,
            features.stability_score,
            features.thermal_stress_score
        };
    }

    std::pair<QualityPrediction, OptimizedParameters> output_to_predictions(const std::vector<double>& output) {
        QualityPrediction quality;
        OptimizedParameters params;

        // Quality prediction (first 5 outputs)
        quality.overall_quality_score = output[0];
        quality.success_probability = output[1];
        quality.estimated_surface_roughness = output[2] * 100.0; // Convert to micrometers
        quality.dimensional_accuracy = output[3] * 0.1; // Convert to mm
        quality.strength_estimate = output[4] * 100.0; // Convert to MPa

        // Risk factors (next 5 outputs)
        quality.warping_risk = output[5];
        quality.layer_separation_risk = output[6];
        quality.string_quality = output[7];
        quality.overhang_failure_risk = output[8];
        quality.print_time_estimate = output[9] * 24.0; // Convert to hours

        // Optimized parameters (remaining outputs)
        params.layer_height = 0.1 + output[10] * 0.4; // 0.1-0.5mm
        params.nozzle_temperature = 180.0 + output[11] * 80.0; // 180-260°C
        params.bed_temperature = 40.0 + output[12] * 60.0; // 40-100°C
        params.print_speed = 20.0 + output[13] * 100.0; // 20-120mm/s
        params.travel_speed = 80.0 + output[14] * 80.0; // 80-160mm/s
        params.extrusion_multiplier = 0.8 + output[15] * 0.4; // 0.8-1.2
        params.retraction_distance = output[16] * 5.0; // 0-5mm
        params.fan_speed = output[17] * 100.0; // 0-100%
        params.support_density = output[18] * 40.0; // 0-40%
        params.support_angle = 30.0 + output[19] * 30.0; // 30-60°
        params.perimeter_speed = 15.0 + output[20] * 50.0; // 15-65mm/s
        params.infill_speed = 30.0 + output[21] * 70.0; // 30-100mm/s

        return {quality, params};
    }
};

NeuralNetworkModel::NeuralNetworkModel() : pimpl(std::make_unique<Impl>()) {
    pimpl->initialize_network();
}

NeuralNetworkModel::~NeuralNetworkModel() = default;

void NeuralNetworkModel::train(const std::vector<TrainingSample>& data) {
    if (data.empty()) {
        LOG_ERROR("Cannot train neural network with empty data");
        return;
    }

    LOG_INFO("Training neural network with " + std::to_string(data.size()) + " samples");

    utils::PerformanceTimer timer;
    timer.start();

    // Prepare training data
    std::vector<std::vector<double>> inputs;
    std::vector<std::vector<double>> targets;

    for (const auto& sample : data) {
        inputs.push_back(pimpl->features_to_vector(sample.features));

        // Create target vector (quality + parameters)
        std::vector<double> target(22, 0.0);
        target[0] = sample.actual_outcome.overall_quality_score;
        target[1] = sample.actual_outcome.success_probability;
        target[2] = sample.actual_outcome.estimated_surface_roughness / 100.0;
        target[3] = sample.actual_outcome.dimensional_accuracy * 10.0;
        target[4] = sample.actual_outcome.strength_estimate / 100.0;
        target[5] = sample.actual_outcome.warping_risk;
        target[6] = sample.actual_outcome.layer_separation_risk;
        target[7] = sample.actual_outcome.string_quality;
        target[8] = sample.actual_outcome.overhang_failure_risk;
        target[9] = sample.actual_outcome.print_time_estimate / 24.0;

        // Parameter targets
        target[10] = (sample.parameters.layer_height - 0.1) / 0.4;
        target[11] = (sample.parameters.nozzle_temperature - 180.0) / 80.0;
        target[12] = (sample.parameters.bed_temperature - 40.0) / 60.0;
        target[13] = (sample.parameters.print_speed - 20.0) / 100.0;
        target[14] = (sample.parameters.travel_speed - 80.0) / 80.0;
        target[15] = (sample.parameters.extrusion_multiplier - 0.8) / 0.4;
        target[16] = sample.parameters.retraction_distance / 5.0;
        target[17] = sample.parameters.fan_speed / 100.0;
        target[18] = sample.parameters.support_density / 40.0;
        target[19] = (sample.parameters.support_angle - 30.0) / 30.0;
        target[20] = (sample.parameters.perimeter_speed - 15.0) / 50.0;
        target[21] = (sample.parameters.infill_speed - 30.0) / 70.0;

        targets.push_back(target);
    }

    // Training loop
    double total_loss = 0.0;
    for (int epoch = 0; epoch < pimpl->epochs; ++epoch) {
        total_loss = 0.0;

        // Shuffle data
        std::vector<int> indices(data.size());
        std::iota(indices.begin(), indices.end(), 0);
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(indices.begin(), indices.end(), g);

        // Mini-batch training
        for (size_t batch_start = 0; batch_start < data.size(); batch_start += pimpl->batch_size) {
            size_t batch_end = std::min(batch_start + pimpl->batch_size, data.size());

            for (size_t i = batch_start; i < batch_end; ++i) {
                int idx = indices[i];
                auto output = pimpl->forward_propagation(inputs[idx]);

                // Calculate loss
                double batch_loss = 0.0;
                for (size_t j = 0; j < output.size(); ++j) {
                    double error = targets[idx][j] - output[j];
                    batch_loss += error * error;
                }
                total_loss += batch_loss;

                // Backpropagation
                pimpl->backward_propagation(inputs[idx], targets[idx], output);
            }
        }

        if (epoch % 10 == 0) {
            double avg_loss = total_loss / data.size();
            LOG_DEBUG("Epoch " + std::to_string(epoch) + ", Loss: " + std::to_string(avg_loss));
        }
    }

    pimpl->trained = true;
    pimpl->confidence = std::max(0.0, 1.0 - (total_loss / data.size()));

    double training_time = timer.elapsed_seconds();
    LOG_INFO("Neural network training completed in " + std::to_string(training_time) + "s, confidence: " + std::to_string(pimpl->confidence));
}

QualityPrediction NeuralNetworkModel::predict_quality(const MLEngineeringFeatures& features) {
    if (!pimpl->trained) {
        LOG_WARNING("Neural network not trained, returning default prediction");
        return QualityPrediction{};
    }

    auto input = pimpl->features_to_vector(features);
    auto output = pimpl->forward_propagation(input);

    auto [quality, params] = pimpl->output_to_predictions(output);
    return quality;
}

OptimizedParameters NeuralNetworkModel::optimize_parameters(const MLEngineeringFeatures& features) {
    if (!pimpl->trained) {
        LOG_WARNING("Neural network not trained, returning default parameters");
        return OptimizedParameters{};
    }

    auto input = pimpl->features_to_vector(features);
    auto output = pimpl->forward_propagation(input);

    auto [quality, params] = pimpl->output_to_predictions(output);
    params.optimization_confidence = pimpl->confidence;

    return params;
}

FailurePrediction NeuralNetworkModel::predict_failure(const MLEngineeringFeatures& features,
                                                     const OptimizedParameters& params) {
    FailurePrediction prediction;

    // Use neural network to predict failure probability
    auto input = pimpl->features_to_vector(features);
    auto output = pimpl->forward_propagation(input);

    prediction.failure_probability = 1.0 - output[1]; // 1 - success probability

    if (prediction.failure_probability > 0.7) {
        prediction.will_fail = true;
        prediction.failure_type = "High risk detected";
        prediction.severity_score = prediction.failure_probability;
    }

    return prediction;
}

double NeuralNetworkModel::get_confidence() const {
    return pimpl->confidence;
}

void NeuralNetworkModel::save_model(const std::string& filepath) {
    std::ofstream file(filepath, std::ios::binary);
    if (!file) {
        LOG_ERROR("Cannot save model to " + filepath);
        return;
    }

    // Save architecture and weights
    size_t num_layers = pimpl->layers.size();
    file.write(reinterpret_cast<const char*>(&num_layers), sizeof(num_layers));

    for (const auto& layer : pimpl->layers) {
        size_t input_size = layer.weights[0].size();
        size_t output_size = layer.weights.size();

        file.write(reinterpret_cast<const char*>(&input_size), sizeof(input_size));
        file.write(reinterpret_cast<const char*>(&output_size), sizeof(output_size));

        // Save weights
        for (const auto& weight_row : layer.weights) {
            file.write(reinterpret_cast<const char*>(weight_row.data()),
                      weight_row.size() * sizeof(double));
        }

        // Save biases
        file.write(reinterpret_cast<const char*>(layer.biases.data()),
                  layer.biases.size() * sizeof(double));
    }

    // Save training state
    file.write(reinterpret_cast<const char*>(&pimpl->trained), sizeof(pimpl->trained));
    file.write(reinterpret_cast<const char*>(&pimpl->confidence), sizeof(pimpl->confidence));

    LOG_INFO("Neural network model saved to " + filepath);
}

void NeuralNetworkModel::load_model(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file) {
        LOG_ERROR("Cannot load model from " + filepath);
        return;
    }

    // Load architecture and weights
    size_t num_layers;
    file.read(reinterpret_cast<char*>(&num_layers), sizeof(num_layers));

    pimpl->layers.resize(num_layers);

    for (auto& layer : pimpl->layers) {
        size_t input_size, output_size;
        file.read(reinterpret_cast<char*>(&input_size), sizeof(input_size));
        file.read(reinterpret_cast<char*>(&output_size), sizeof(output_size));

        // Load weights
        layer.weights.resize(output_size, std::vector<double>(input_size));
        for (auto& weight_row : layer.weights) {
            file.read(reinterpret_cast<char*>(weight_row.data()),
                     weight_row.size() * sizeof(double));
        }

        // Load biases
        layer.biases.resize(output_size);
        file.read(reinterpret_cast<char*>(layer.biases.data()),
                 layer.biases.size() * sizeof(double));

        layer.activations.resize(output_size, 0.0);
        layer.deltas.resize(output_size, 0.0);
    }

    // Load training state
    file.read(reinterpret_cast<char*>(&pimpl->trained), sizeof(pimpl->trained));
    file.read(reinterpret_cast<char*>(&pimpl->confidence), sizeof(pimpl->confidence));

    LOG_INFO("Neural network model loaded from " + filepath);
}

std::string NeuralNetworkModel::get_model_info() const {
    std::stringstream ss;
    ss << "Neural Network Model\n";
    ss << "Layers: " << pimpl->layers.size() << "\n";
    ss << "Trained: " << (pimpl->trained ? "Yes" : "No") << "\n";
    ss << "Confidence: " << pimpl->confidence << "\n";
    ss << "Learning Rate: " << pimpl->learning_rate << "\n";
    ss << "Epochs: " << pimpl->epochs << "\n";
    ss << "Batch Size: " << pimpl->batch_size;
    return ss.str();
}

// =============================================================================
// Reinforcement Learning Agent Implementation
// =============================================================================

struct RLAgent::Impl {
    struct State {
        std::vector<double> features;
        std::string material_type;
        std::string printer_model;
    };

    struct Action {
        OptimizedParameters parameters;
        double exploration_bonus = 0.0;
    };

    struct QValue {
        double value = 0.0;
        int visit_count = 0;
    };

    std::unordered_map<std::string, std::unordered_map<std::string, QValue>> q_table;
    double learning_rate = 0.1;
    double discount_factor = 0.95;
    double exploration_rate = 0.3;
    int total_episodes = 0;
    double cumulative_reward = 0.0;

    std::string state_to_key(const State& state) {
        std::stringstream ss;
        ss << state.material_type << "_" << state.printer_model << "_";

        // Discretize features for Q-table
        for (double feature : state.features) {
            int bucket = static_cast<int>(feature * 10); // Discretize to 0.1 precision
            ss << bucket << "_";
        }

        return ss.str();
    }

    std::string action_to_key(const Action& action) {
        std::stringstream ss;
        ss << static_cast<int>(action.parameters.layer_height * 10) << "_";
        ss << static_cast<int>(action.parameters.nozzle_temperature) << "_";
        ss << static_cast<int>(action.parameters.print_speed);
        return ss.str();
    }

    Action key_to_action(const std::string& action_key) {
        Action action;
        std::istringstream iss(action_key);
        std::string token;

        std::getline(iss, token, '_');
        action.parameters.layer_height = std::stoi(token) / 10.0;

        std::getline(iss, token, '_');
        action.parameters.nozzle_temperature = std::stoi(token);

        std::getline(iss, token, '_');
        action.parameters.print_speed = std::stoi(token);

        // Set reasonable defaults for other parameters
        action.parameters.bed_temperature = 60.0;
        action.parameters.extrusion_multiplier = 1.0;
        action.parameters.fan_speed = 100.0;
        action.parameters.support_density = 15.0;

        return action;
    }
};

RLAgent::RLAgent() : pimpl(std::make_unique<Impl>()) {}

RLAgent::~RLAgent() = default;

void RLAgent::train(const std::vector<TrainingSample>& data) {
    LOG_INFO("Training RL agent with " + std::to_string(data.size()) + " samples");

    utils::PerformanceTimer timer;
    timer.start();

    for (const auto& sample : data) {
        Impl::State state;
        state.features = std::vector<double>{
            sample.features.surface_area,
            sample.features.volume,
            sample.features.overhang_ratio,
            sample.features.support_complexity,
            sample.features.stability_score,
            sample.features.thermal_stress_score
        };
        state.material_type = sample.material_type;
        state.printer_model = sample.printer_model;

        Impl::Action action;
        action.parameters = sample.parameters;

        // Calculate reward based on outcome
        double reward = sample.actual_outcome.overall_quality_score * 100.0;
        reward -= sample.actual_outcome.failure_probability * 50.0;
        reward += sample.actual_outcome.success_probability * 30.0;

        // Update Q-value
        std::string state_key = pimpl->state_to_key(state);
        std::string action_key = pimpl->action_to_key(action);

        auto& q_value = pimpl->q_table[state_key][action_key];

        // Q-learning update: Q(s,a) = Q(s,a) + α[r + γ*max(Q(s',a')) - Q(s,a)]
        double current_q = q_value.value;
        double max_future_q = 0.0;

        // Find maximum Q-value for next state (simplified)
        for (const auto& [next_action_key, next_q_value] : pimpl->q_table[state_key]) {
            max_future_q = std::max(max_future_q, next_q_value.value);
        }

        double new_q = current_q + pimpl->learning_rate *
                      (reward + pimpl->discount_factor * max_future_q - current_q);

        q_value.value = new_q;
        q_value.visit_count++;

        pimpl->cumulative_reward += reward;
        pimpl->total_episodes++;
    }

    double training_time = timer.elapsed_seconds();
    LOG_INFO("RL agent training completed in " + std::to_string(training_time) + "s");
    LOG_INFO("Average reward: " + std::to_string(pimpl->cumulative_reward / pimpl->total_episodes));
}

QualityPrediction RLAgent::predict_quality(const MLEngineeringFeatures& features) {
    // RL agent focuses on parameter optimization, quality prediction is secondary
    QualityPrediction prediction;
    prediction.overall_quality_score = 0.8; // Default optimistic estimate
    prediction.success_probability = 0.85;
    return prediction;
}

OptimizedParameters RLAgent::optimize_parameters(const MLEngineeringFeatures& features) {
    Impl::State state;
    state.features = std::vector<double>{
        features.surface_area,
        features.volume,
        features.overhang_ratio,
        features.support_complexity,
        features.stability_score,
        features.thermal_stress_score
    };
    state.material_type = "PLA";  // Default, should be configured
    state.printer_model = "Generic"; // Default, should be configured

    std::string state_key = pimpl->state_to_key(state);

    // Exploration vs exploitation
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    if (dist(gen) < pimpl->exploration_rate) {
        // Exploration: choose random action
        Impl::Action action;
        action.parameters.layer_height = 0.1 + dist(gen) * 0.4;
        action.parameters.nozzle_temperature = 180.0 + dist(gen) * 80.0;
        action.parameters.print_speed = 20.0 + dist(gen) * 100.0;
        action.parameters.exploration_bonus = 1.0;
        action.parameters.optimization_confidence = 0.5;
        return action.parameters;
    } else {
        // Exploitation: choose best known action
        double best_q_value = -std::numeric_limits<double>::infinity();
        std::string best_action_key;

        for (const auto& [action_key, q_value] : pimpl->q_table[state_key]) {
            if (q_value.value > best_q_value && q_value.visit_count > 0) {
                best_q_value = q_value.value;
                best_action_key = action_key;
            }
        }

        if (!best_action_key.empty()) {
            auto action = pimpl->key_to_action(best_action_key);
            action.parameters.optimization_confidence = std::min(1.0, best_q_value / 100.0);
            return action.parameters;
        }
    }

    // Fallback to default parameters
    OptimizedParameters default_params;
    default_params.optimization_confidence = 0.3;
    return default_params;
}

FailurePrediction RLAgent::predict_failure(const MLEngineeringFeatures& features,
                                          const OptimizedParameters& params) {
    FailurePrediction prediction;

    // Simple failure prediction based on parameter ranges
    if (params.print_speed > 100.0) {
        prediction.failure_probability += 0.3;
        prediction.failure_causes.push_back("High print speed");
    }

    if (params.nozzle_temperature > 250.0) {
        prediction.failure_probability += 0.2;
        prediction.failure_causes.push_back("High temperature");
    }

    if (features.overhang_ratio > 0.5 && params.support_density < 10.0) {
        prediction.failure_probability += 0.4;
        prediction.failure_causes.push_back("Insufficient support for overhangs");
    }

    prediction.will_fail = prediction.failure_probability > 0.6;
    return prediction;
}

double RLAgent::get_confidence() const {
    if (pimpl->total_episodes == 0) return 0.0;
    return std::min(1.0, pimpl->total_episodes / 1000.0);
}

void RLAgent::update_reward(double reward, const MLEngineeringFeatures& features,
                            const OptimizedParameters& action) {
    Impl::State state;
    state.features = std::vector<double>{
        features.surface_area,
        features.volume,
        features.overhang_ratio,
        features.support_complexity,
        features.stability_score,
        features.thermal_stress_score
    };

    Impl::Action rl_action;
    rl_action.parameters = action;

    std::string state_key = pimpl->state_to_key(state);
    std::string action_key = pimpl->action_to_key(rl_action);

    auto& q_value = pimpl->q_table[state_key][action_key];
    q_value.value += pimpl->learning_rate * (reward - q_value.value);
    q_value.visit_count++;

    pimpl->cumulative_reward += reward;
    pimpl->total_episodes++;
}

void RLAgent::set_exploration_rate(double rate) {
    pimpl->exploration_rate = std::max(0.0, std::min(1.0, rate));
}

void RLAgent::set_learning_rate(double rate) {
    pimpl->learning_rate = std::max(0.0, std::min(1.0, rate));
}

void RLAgent::save_model(const std::string& filepath) {
    std::ofstream file(filepath);
    if (!file) {
        LOG_ERROR("Cannot save RL model to " + filepath);
        return;
    }

    // Save Q-table
    for (const auto& [state_key, actions] : pimpl->q_table) {
        for (const auto& [action_key, q_value] : actions) {
            file << state_key << "\t" << action_key << "\t"
                 << q_value.value << "\t" << q_value.visit_count << "\n";
        }
    }

    // Save parameters
    file << "#PARAMS\n";
    file << pimpl->learning_rate << "\n";
    file << pimpl->discount_factor << "\n";
    file << pimpl->exploration_rate << "\n";
    file << pimpl->total_episodes << "\n";
    file << pimpl->cumulative_reward << "\n";

    LOG_INFO("RL agent model saved to " + filepath);
}

void RLAgent::load_model(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file) {
        LOG_ERROR("Cannot load RL model from " + filepath);
        return;
    }

    pimpl->q_table.clear();
    std::string line;

    // Load Q-table
    while (std::getline(file, line) && line != "#PARAMS") {
        std::istringstream iss(line);
        std::string state_key, action_key;
        double value;
        int visit_count;

        if (std::getline(iss, state_key, '\t') &&
            std::getline(iss, action_key, '\t') &&
            iss >> value >> visit_count) {

            pimpl->q_table[state_key][action_key] = {value, visit_count};
        }
    }

    // Load parameters
    file >> pimpl->learning_rate;
    file >> pimpl->discount_factor;
    file >> pimpl->exploration_rate;
    file >> pimpl->total_episodes;
    file >> pimpl->cumulative_reward;

    LOG_INFO("RL agent model loaded from " + filepath);
}

std::string RLAgent::get_model_info() const {
    std::stringstream ss;
    ss << "Reinforcement Learning Agent\n";
    ss << "Total Episodes: " << pimpl->total_episodes << "\n";
    ss << "Cumulative Reward: " << pimpl->cumulative_reward << "\n";
    ss << "Learning Rate: " << pimpl->learning_rate << "\n";
    ss << "Discount Factor: " << pimpl->discount_factor << "\n";
    ss << "Exploration Rate: " << pimpl->exploration_rate << "\n";
    ss << "Q-Table Size: " << pimpl->q_table.size() << " states";
    return ss.str();
}

// =============================================================================
// Factory Functions
// =============================================================================

std::unique_ptr<MLModel> create_model(ModelType type) {
    switch (type) {
        case ModelType::NEURAL_NETWORK:
            return std::make_unique<NeuralNetworkModel>();
        case ModelType::REINFORCEMENT_LEARNING:
            return std::make_unique<RLAgent>();
        default:
            LOG_WARNING("Model type not implemented, using neural network");
            return std::make_unique<NeuralNetworkModel>();
    }
}

} // namespace ml
} // namespace turbo_snail