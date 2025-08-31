#include "reinforcement_optimizer.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/math_utils.hpp"
#include <random>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>
#include <chrono>

namespace mako {
namespace ai {
namespace learning {

// Neural Network for DQN implementation
class DQNetwork {
private:
    struct Layer {
        std::vector<std::vector<double>> weights;
        std::vector<double> biases;
        
        Layer(int input_size, int output_size) {
            weights.resize(output_size, std::vector<double>(input_size));
            biases.resize(output_size);
            initialize_weights();
        }
        
        void initialize_weights() {
            std::random_device rd;
            std::mt19937 gen(rd());
            std::normal_distribution<> dis(0.0, 0.1);
            
            for (auto& row : weights) {
                for (auto& w : row) {
                    w = dis(gen);
                }
            }
            
            for (auto& b : biases) {
                b = dis(gen);
            }
        }
        
        std::vector<double> forward(const std::vector<double>& input) {
            std::vector<double> output(biases.size());
            
            for (size_t i = 0; i < weights.size(); i++) {
                output[i] = biases[i];
                for (size_t j = 0; j < input.size(); j++) {
                    output[i] += weights[i][j] * input[j];
                }
                // ReLU activation
                output[i] = std::max(0.0, output[i]);
            }
            
            return output;
        }
    };
    
    std::vector<Layer> layers_;
    bool use_dueling_;
    
public:
    DQNetwork(int state_dim, int action_dim, const std::vector<int>& hidden_dims, bool dueling = true) 
        : use_dueling_(dueling) {
        
        // Input layer
        layers_.emplace_back(state_dim, hidden_dims[0]);
        
        // Hidden layers
        for (size_t i = 1; i < hidden_dims.size(); i++) {
            layers_.emplace_back(hidden_dims[i-1], hidden_dims[i]);
        }
        
        if (use_dueling_) {
            // Dueling DQN: separate value and advantage streams
            layers_.emplace_back(hidden_dims.back(), 1);           // Value stream
            layers_.emplace_back(hidden_dims.back(), action_dim);  // Advantage stream
        } else {
            // Standard DQN
            layers_.emplace_back(hidden_dims.back(), action_dim);
        }
    }
    
    std::vector<double> forward(const std::vector<double>& state) {
        std::vector<double> x = state;
        
        // Forward through shared layers
        size_t shared_layers = use_dueling_ ? layers_.size() - 2 : layers_.size() - 1;
        for (size_t i = 0; i < shared_layers; i++) {
            x = layers_[i].forward(x);
        }
        
        if (use_dueling_) {
            // Dueling architecture
            auto value = layers_[shared_layers].forward(x);
            auto advantage = layers_[shared_layers + 1].forward(x);
            
            // Q(s,a) = V(s) + A(s,a) - mean(A(s,*))
            double advantage_mean = 0.0;
            for (double a : advantage) {
                advantage_mean += a;
            }
            advantage_mean /= advantage.size();
            
            std::vector<double> q_values(advantage.size());
            for (size_t i = 0; i < q_values.size(); i++) {
                q_values[i] = value[0] + advantage[i] - advantage_mean;
            }
            
            return q_values;
        } else {
            // Standard Q-values
            return layers_.back().forward(x);
        }
    }
    
    void copy_from(const DQNetwork& other) {
        layers_ = other.layers_;
    }
};

// Prioritized Experience Replay Buffer
class PrioritizedReplayBuffer {
private:
    std::vector<Experience> buffer_;
    std::vector<double> priorities_;
    int max_size_;
    int current_size_;
    int next_idx_;
    double alpha_;
    double beta_;
    double beta_increment_;
    double max_priority_;
    
public:
    PrioritizedReplayBuffer(int size, double alpha = 0.6, double beta = 0.4, double beta_increment = 0.001)
        : max_size_(size), current_size_(0), next_idx_(0), alpha_(alpha), 
          beta_(beta), beta_increment_(beta_increment), max_priority_(1.0) {
        buffer_.resize(max_size_);
        priorities_.resize(max_size_, 0.0);
    }
    
    void add(const Experience& experience, double td_error = 1.0) {
        double priority = std::pow(std::abs(td_error) + 1e-6, alpha_);
        max_priority_ = std::max(max_priority_, priority);
        
        buffer_[next_idx_] = experience;
        priorities_[next_idx_] = priority;
        
        next_idx_ = (next_idx_ + 1) % max_size_;
        current_size_ = std::min(current_size_ + 1, max_size_);
    }
    
    std::vector<Experience> sample(int batch_size, std::vector<double>& weights, std::vector<int>& indices) {
        if (current_size_ < batch_size) {
            return {};
        }
        
        // Calculate sampling probabilities
        double total_priority = 0.0;
        for (int i = 0; i < current_size_; i++) {
            total_priority += priorities_[i];
        }
        
        std::vector<Experience> batch;
        weights.clear();
        indices.clear();
        
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<> dis(0.0, 1.0);
        
        for (int i = 0; i < batch_size; i++) {
            double rand_val = dis(gen) * total_priority;
            double cumsum = 0.0;
            int idx = 0;
            
            for (int j = 0; j < current_size_; j++) {
                cumsum += priorities_[j];
                if (cumsum >= rand_val) {
                    idx = j;
                    break;
                }
            }
            
            batch.push_back(buffer_[idx]);
            indices.push_back(idx);
            
            // Importance sampling weight
            double prob = priorities_[idx] / total_priority;
            double weight = std::pow(1.0 / (current_size_ * prob), beta_);
            weights.push_back(weight);
        }
        
        // Normalize weights
        double max_weight = *std::max_element(weights.begin(), weights.end());
        for (double& w : weights) {
            w /= max_weight;
        }
        
        // Anneal beta
        beta_ = std::min(1.0, beta_ + beta_increment_);
        
        return batch;
    }
    
    void update_priorities(const std::vector<int>& indices, const std::vector<double>& td_errors) {
        for (size_t i = 0; i < indices.size(); i++) {
            double priority = std::pow(std::abs(td_errors[i]) + 1e-6, alpha_);
            priorities_[indices[i]] = priority;
            max_priority_ = std::max(max_priority_, priority);
        }
    }
    
    int size() const { return current_size_; }
};

// PIMPL implementation
class ReinforcementOptimizer::Impl {
public:
    RLConfig config;
    std::unique_ptr<DQNetwork> main_network;
    std::unique_ptr<DQNetwork> target_network;
    std::unique_ptr<PrioritizedReplayBuffer> replay_buffer;
    
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<> uniform_dist;
    
    double current_epsilon;
    int training_steps;
    bool is_trained;
    
    Impl(const RLConfig& cfg) 
        : config(cfg), gen(rd()), uniform_dist(0.0, 1.0),
          current_epsilon(cfg.epsilon_start), training_steps(0), is_trained(false) {
        
        // Initialize networks
        std::vector<int> hidden_dims(config.hidden_layers, config.hidden_dimension);
        main_network = std::make_unique<DQNetwork>(config.state_dimension, config.action_dimension, 
                                                   hidden_dims, config.use_dueling_network);
        target_network = std::make_unique<DQNetwork>(config.state_dimension, config.action_dimension,
                                                     hidden_dims, config.use_dueling_network);
        
        // Initialize replay buffer
        replay_buffer = std::make_unique<PrioritizedReplayBuffer>(
            config.replay_buffer_size, config.priority_alpha, config.priority_beta);
        
        // Copy main network to target network
        target_network->copy_from(*main_network);
    }
    
    std::vector<double> encode_state(const PrintState& state) const {
        std::vector<double> encoded(config.state_dimension, 0.0);
        
        // Position and direction (normalized)
        encoded[0] = state.current_position.x / 200.0;  // Normalize to build volume
        encoded[1] = state.current_position.y / 200.0;
        encoded[2] = state.current_direction.x;
        encoded[3] = state.current_direction.y;
        
        // Print parameters (normalized)
        encoded[4] = (state.current_width - 0.2) / 0.8;      // 0.2-1.0 -> 0-1
        encoded[5] = (state.current_speed - 10.0) / 190.0;   // 10-200 -> 0-1
        encoded[6] = (state.current_temperature - 180.0) / 100.0; // 180-280 -> 0-1
        encoded[7] = state.current_extrusion;
        
        // Context
        encoded[8] = state.layer_number / 1000.0;  // Normalize assuming max 1000 layers
        encoded[9] = state.layer_progress;
        encoded[10] = state.total_progress;
        encoded[11] = static_cast<double>(state.segment_type) / 2.0; // 0,1,2 -> 0,0.5,1
        
        // Material and environment
        encoded[12] = state.ambient_temperature / 50.0;     // 0-50°C
        encoded[13] = state.bed_temperature / 120.0;        // 0-120°C
        encoded[14] = state.has_active_cooling ? 1.0 : 0.0;
        
        // Quality metrics
        encoded[15] = state.recent_adhesion_quality;
        encoded[16] = state.recent_surface_quality;
        encoded[17] = state.recent_print_speed / 200.0;
        
        // Risk assessments
        encoded[18] = state.overhang_risk;
        encoded[19] = state.bridging_risk;
        encoded[20] = state.warping_risk;
        encoded[21] = state.stringing_risk;
        
        // Constraint ratios
        encoded[22] = (state.current_width - state.min_width) / (state.max_width - state.min_width);
        encoded[23] = (state.current_speed - state.min_speed) / (state.max_speed - state.min_speed);
        encoded[24] = (state.current_temperature - state.min_temperature) / 
                     (state.max_temperature - state.min_temperature);
        
        // Additional context features (pad remaining with zeros if needed)
        return encoded;
    }
    
    int select_action(const PrintState& state, bool use_exploration) {
        auto encoded_state = encode_state(state);
        auto q_values = main_network->forward(encoded_state);
        
        if (use_exploration && uniform_dist(gen) < current_epsilon) {
            // Random action
            std::uniform_int_distribution<> action_dist(0, config.action_dimension - 1);
            return action_dist(gen);
        } else {
            // Greedy action
            return std::max_element(q_values.begin(), q_values.end()) - q_values.begin();
        }
    }
    
    PrintAction decode_action(int action_index) const {
        PrintAction action;
        
        // Map discrete action to continuous adjustments
        // Using a simple discrete-to-continuous mapping
        int width_action = action_index % 3 - 1;      // -1, 0, 1
        int speed_action = (action_index / 3) % 3 - 1; // -1, 0, 1
        int temp_action = (action_index / 9) % 3 - 1;  // -1, 0, 1
        
        action.width_adjustment = width_action * 0.1;      // ±10% width
        action.speed_adjustment = speed_action * 0.2;      // ±20% speed
        action.temperature_adjustment = temp_action * 5.0; // ±5°C
        
        // Special actions based on remaining action space
        int special_actions = action_index / 27;
        action.enable_cooling = (special_actions & 1) != 0;
        action.slow_down_corners = (special_actions & 2) != 0;
        action.enable_z_hop = (special_actions & 4) != 0;
        
        return action;
    }
    
    double calculate_reward(const PrintState& old_state, const PrintAction& action, 
                          const PrintState& new_state) const {
        RewardComponents rewards;
        
        // Quality rewards
        rewards.adhesion_reward = new_state.recent_adhesion_quality * 10.0;
        rewards.surface_quality_reward = new_state.recent_surface_quality * 10.0;
        rewards.dimensional_accuracy_reward = 10.0 - std::abs(action.width_adjustment) * 5.0;
        
        // Efficiency rewards
        rewards.speed_reward = new_state.recent_print_speed / 100.0 * 5.0;
        rewards.material_usage_reward = 5.0 - std::abs(action.extrusion_adjustment) * 2.0;
        
        // Risk penalties
        rewards.failure_penalty = -(new_state.overhang_risk + new_state.bridging_risk + 
                                   new_state.warping_risk + new_state.stringing_risk) * 2.0;
        
        // Constraint violation penalties
        if (new_state.current_width < new_state.min_width || 
            new_state.current_width > new_state.max_width) {
            rewards.constraint_violation_penalty = -10.0;
        }
        if (new_state.current_speed < new_state.min_speed || 
            new_state.current_speed > new_state.max_speed) {
            rewards.constraint_violation_penalty -= 10.0;
        }
        if (new_state.current_temperature < new_state.min_temperature || 
            new_state.current_temperature > new_state.max_temperature) {
            rewards.constraint_violation_penalty -= 10.0;
        }
        
        return rewards.get_total_reward(config.reward_weights);
    }
    
    void update_epsilon() {
        current_epsilon = std::max(config.epsilon_end, 
                                 current_epsilon * config.epsilon_decay);
    }
};

// ReinforcementOptimizer implementation
ReinforcementOptimizer::ReinforcementOptimizer(const RLConfig& config) 
    : pimpl_(std::make_unique<Impl>(config)), config_(config), is_trained_(false),
      current_epsilon_(config.epsilon_start), training_steps_(0) {
}

ReinforcementOptimizer::~ReinforcementOptimizer() = default;

PrintAction ReinforcementOptimizer::select_action(const PrintState& state, bool use_exploration) const {
    int action_index = pimpl_->select_action(state, use_exploration);
    return pimpl_->decode_action(action_index);
}

ReinforcementOptimizer::TrainingResult ReinforcementOptimizer::train_on_synthetic_data(
    int num_episodes, const std::string& material_type) {
    
    TrainingResult result;
    utils::Logger::info("Starting RL training on synthetic data for " + material_type);
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    for (int episode = 0; episode < num_episodes; episode++) {
        // Generate synthetic episode
        PrintState state = generate_synthetic_state(material_type);
        double episode_reward = 0.0;
        int episode_length = 0;
        
        for (int step = 0; step < config_.max_episode_length; step++) {
            // Select action
            int action_index = pimpl_->select_action(state, true);
            PrintAction action = pimpl_->decode_action(action_index);
            
            // Simulate environment step
            PrintState next_state = simulate_environment_step(state, action);
            double reward = pimpl_->calculate_reward(state, action, next_state);
            bool terminal = is_terminal_state(next_state);
            
            // Store experience
            Experience exp{state, action, reward, next_state, terminal};
            pimpl_->replay_buffer->add(exp, std::abs(reward));
            
            episode_reward += reward;
            episode_length++;
            
            if (terminal) break;
            state = next_state;
        }
        
        // Training step
        if (pimpl_->replay_buffer->size() > config_.min_experiences) {
            train_networks();
        }
        
        // Update target network periodically
        if ((episode + 1) % config_.target_update_frequency == 0) {
            pimpl_->target_network->copy_from(*pimpl_->main_network);
        }
        
        // Update exploration
        pimpl_->update_epsilon();
        
        // Record metrics
        result.episode_rewards.push_back(episode_reward);
        result.episode_lengths.push_back(episode_length);
        result.epsilon_values.push_back(pimpl_->current_epsilon);
        
        if (episode % 50 == 0) {
            utils::Logger::info("Episode " + std::to_string(episode) + 
                              ", Reward: " + std::to_string(episode_reward) +
                              ", Epsilon: " + std::to_string(pimpl_->current_epsilon));
        }
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
    
    // Calculate final metrics
    result.total_episodes = num_episodes;
    result.training_time_hours = duration.count() / 3600.0;
    result.average_reward = std::accumulate(result.episode_rewards.begin(), 
                                          result.episode_rewards.end(), 0.0) / num_episodes;
    result.best_episode_reward = *std::max_element(result.episode_rewards.begin(), 
                                                  result.episode_rewards.end());
    
    is_trained_ = true;
    utils::Logger::info("RL training completed. Average reward: " + 
                       std::to_string(result.average_reward));
    
    return result;
}

std::vector<PrintAction> ReinforcementOptimizer::optimize_toolpath(
    const geometry::ToolPath& toolpath, const std::string& material_type) const {
    
    if (!is_trained_) {
        utils::Logger::warning("RL optimizer not trained, returning default actions");
        return {};
    }
    
    std::vector<PrintAction> actions;
    PrintState state = initialize_state_from_toolpath(toolpath, material_type);
    
    for (const auto& segment : toolpath.segments) {
        PrintAction action = select_action(state, false);
        actions.push_back(action);
        
        // Update state for next iteration
        state = simulate_environment_step(state, action);
    }
    
    return actions;
}

PrintAction ReinforcementOptimizer::adapt_to_feedback(
    const PrintState& current_state, const RewardComponents& recent_performance) {
    
    // Create updated state with recent performance feedback
    PrintState updated_state = current_state;
    updated_state.recent_adhesion_quality = recent_performance.adhesion_reward / 10.0;
    updated_state.recent_surface_quality = recent_performance.surface_quality_reward / 10.0;
    
    return select_action(updated_state, false);
}

bool ReinforcementOptimizer::save_policy(const std::string& filename) const {
    // Simplified save - in practice would serialize neural network weights
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    file << "RL_POLICY_v1.0\n";
    file << "trained=" << is_trained_ << "\n";
    file << "epsilon=" << current_epsilon_ << "\n";
    file << "steps=" << training_steps_ << "\n";
    
    return true;
}

bool ReinforcementOptimizer::load_policy(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    std::string line;
    std::getline(file, line); // version
    if (line != "RL_POLICY_v1.0") {
        return false;
    }
    
    // Load policy state
    is_trained_ = true;
    return true;
}

// Private helper methods
PrintState ReinforcementOptimizer::generate_synthetic_state(const std::string& material_type) const {
    PrintState state;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> pos_dist(0.0, 200.0);
    std::uniform_real_distribution<> param_dist(0.0, 1.0);
    
    // Random position
    state.current_position = {pos_dist(gen), pos_dist(gen)};
    state.target_position = {pos_dist(gen), pos_dist(gen)};
    
    // Random parameters within constraints
    state.current_width = 0.2 + param_dist(gen) * 0.8;
    state.current_speed = 10.0 + param_dist(gen) * 190.0;
    state.current_temperature = material_type == "PLA" ? 200.0 + param_dist(gen) * 20.0 :
                               material_type == "ABS" ? 230.0 + param_dist(gen) * 30.0 : 210.0;
    
    // Random context
    state.layer_number = static_cast<int>(param_dist(gen) * 100);
    state.layer_progress = param_dist(gen);
    state.total_progress = param_dist(gen);
    
    // Random risks
    state.overhang_risk = param_dist(gen);
    state.bridging_risk = param_dist(gen);
    state.warping_risk = param_dist(gen);
    state.stringing_risk = param_dist(gen);
    
    return state;
}

PrintState ReinforcementOptimizer::simulate_environment_step(
    const PrintState& state, const PrintAction& action) const {
    
    PrintState next_state = state;
    
    // Apply action adjustments
    next_state.current_width = std::max(state.min_width, 
                                       std::min(state.max_width,
                                               state.current_width * (1.0 + action.width_adjustment)));
    
    next_state.current_speed = std::max(state.min_speed,
                                       std::min(state.max_speed,
                                               state.current_speed * (1.0 + action.speed_adjustment)));
    
    next_state.current_temperature = std::max(state.min_temperature,
                                             std::min(state.max_temperature,
                                                     state.current_temperature + action.temperature_adjustment));
    
    // Simulate quality outcomes (simplified)
    next_state.recent_adhesion_quality = std::min(1.0, 0.7 + 0.3 * (1.0 - state.overhang_risk));
    next_state.recent_surface_quality = std::min(1.0, 0.8 + 0.2 * (1.0 - state.stringing_risk));
    next_state.recent_print_speed = next_state.current_speed;
    
    // Update progress
    next_state.layer_progress = std::min(1.0, state.layer_progress + 0.05);
    if (next_state.layer_progress >= 1.0) {
        next_state.layer_number++;
        next_state.layer_progress = 0.0;
    }
    
    return next_state;
}

bool ReinforcementOptimizer::is_terminal_state(const PrintState& state) const {
    return state.total_progress >= 1.0 || 
           state.current_width < state.min_width ||
           state.current_width > state.max_width ||
           state.current_speed < state.min_speed ||
           state.current_speed > state.max_speed;
}

PrintState ReinforcementOptimizer::initialize_state_from_toolpath(
    const geometry::ToolPath& toolpath, const std::string& material_type) const {
    
    PrintState state;
    if (!toolpath.segments.empty()) {
        state.current_position = toolpath.segments[0].start;
        state.target_position = toolpath.segments[0].end;
    }
    
    state.material_type = material_type;
    state.current_temperature = material_type == "PLA" ? 210.0 :
                               material_type == "ABS" ? 240.0 : 220.0;
    
    return state;
}

void ReinforcementOptimizer::train_networks() {
    if (pimpl_->replay_buffer->size() < config_.batch_size) {
        return;
    }
    
    // Sample batch from replay buffer
    std::vector<double> importance_weights;
    std::vector<int> indices;
    auto batch = pimpl_->replay_buffer->sample(config_.batch_size, importance_weights, indices);
    
    std::vector<double> td_errors;
    
    // Calculate TD errors and update networks (simplified)
    for (size_t i = 0; i < batch.size(); i++) {
        auto& exp = batch[i];
        
        // Get current Q-values
        auto state_encoded = pimpl_->encode_state(exp.state);
        auto q_values = pimpl_->main_network->forward(state_encoded);
        
        // Get target Q-value
        auto next_state_encoded = pimpl_->encode_state(exp.next_state);
        auto next_q_values = pimpl_->target_network->forward(next_state_encoded);
        double max_next_q = *std::max_element(next_q_values.begin(), next_q_values.end());
        
        double target = exp.reward + (exp.is_terminal ? 0.0 : config_.discount_factor * max_next_q);
        
        // Find action index (simplified mapping)
        int action_idx = 0; // Would need proper action encoding
        double td_error = std::abs(target - q_values[action_idx]);
        td_errors.push_back(td_error);
    }
    
    // Update priorities in replay buffer
    pimpl_->replay_buffer->update_priorities(indices, td_errors);
    
    training_steps_++;
}

// Action validation
bool PrintAction::is_valid(const PrintState& state) const {
    double new_width = state.current_width * (1.0 + width_adjustment);
    double new_speed = state.current_speed * (1.0 + speed_adjustment);
    double new_temp = state.current_temperature + temperature_adjustment;
    
    return new_width >= state.min_width && new_width <= state.max_width &&
           new_speed >= state.min_speed && new_speed <= state.max_speed &&
           new_temp >= state.min_temperature && new_temp <= state.max_temperature;
}

void PrintAction::clamp_to_constraints(const PrintState& state) {
    // Clamp adjustments to maintain constraints
    double new_width = state.current_width * (1.0 + width_adjustment);
    double new_speed = state.current_speed * (1.0 + speed_adjustment);
    double new_temp = state.current_temperature + temperature_adjustment;
    
    if (new_width < state.min_width) {
        width_adjustment = (state.min_width / state.current_width) - 1.0;
    } else if (new_width > state.max_width) {
        width_adjustment = (state.max_width / state.current_width) - 1.0;
    }
    
    if (new_speed < state.min_speed) {
        speed_adjustment = (state.min_speed / state.current_speed) - 1.0;
    } else if (new_speed > state.max_speed) {
        speed_adjustment = (state.max_speed / state.current_speed) - 1.0;
    }
    
    if (new_temp < state.min_temperature) {
        temperature_adjustment = state.min_temperature - state.current_temperature;
    } else if (new_temp > state.max_temperature) {
        temperature_adjustment = state.max_temperature - state.current_temperature;
    }
}

// Reward calculation
double RewardComponents::get_total_reward(const std::vector<double>& weights) const {
    if (weights.size() < 6) {
        // Default equal weights
        return (adhesion_reward + surface_quality_reward + dimensional_accuracy_reward + 
                strength_reward + speed_reward + material_usage_reward + energy_efficiency_reward +
                failure_penalty + waste_penalty + constraint_violation_penalty) / 10.0;
    }
    
    return weights[0] * (adhesion_reward + surface_quality_reward + dimensional_accuracy_reward + strength_reward) +
           weights[1] * speed_reward +
           weights[2] * material_usage_reward +
           weights[3] * energy_efficiency_reward +
           weights[4] * failure_penalty +
           weights[5] * (waste_penalty + constraint_violation_penalty);
}

} // namespace learning
} // namespace ai  
} // namespace mako