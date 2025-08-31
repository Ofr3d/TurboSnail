#pragma once

#include "../../core/geometry/geometry_types.hpp"
#include "../neural/path_predictor.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

namespace mako {
namespace ai {
namespace learning {

// State representation for RL environment
struct PrintState {
    // Current position in toolpath
    geometry::Point2D current_position;
    geometry::Point2D target_position;
    geometry::Vector2D current_direction;
    
    // Current print parameters
    double current_width = 0.4;
    double current_speed = 50.0;
    double current_temperature = 210.0;
    double current_extrusion = 1.0;
    
    // Environmental context
    int layer_number = 0;
    double layer_progress = 0.0;       // 0-1 completion of current layer
    double total_progress = 0.0;       // 0-1 completion of entire print
    int segment_type = 0;              // 0=perimeter, 1=infill, 2=support
    
    // Material and geometry context
    std::string material_type = "PLA";
    double ambient_temperature = 20.0;
    double bed_temperature = 60.0;
    bool has_active_cooling = true;
    
    // Quality metrics from previous actions
    double recent_adhesion_quality = 0.0;
    double recent_surface_quality = 0.0;
    double recent_print_speed = 0.0;
    
    // Risk assessments
    double overhang_risk = 0.0;
    double bridging_risk = 0.0;
    double warping_risk = 0.0;
    double stringing_risk = 0.0;
    
    // Constraints
    double max_width = 1.0;
    double min_width = 0.2;
    double max_speed = 200.0;
    double min_speed = 10.0;
    double max_temperature = 280.0;
    double min_temperature = 180.0;
};

// Action space for RL agent
struct PrintAction {
    // Parameter adjustments (relative changes)
    double width_adjustment = 0.0;      // -0.2 to +0.2 (relative to current)
    double speed_adjustment = 0.0;      // -0.5 to +0.5 (relative to current)  
    double temperature_adjustment = 0.0; // -10 to +10 degrees
    double extrusion_adjustment = 0.0;   // -0.2 to +0.2 (relative to current)
    
    // Special actions
    bool enable_cooling = false;
    bool pause_for_cooling = false;
    bool increase_retraction = false;
    bool enable_z_hop = false;
    
    // Path modifications
    bool slow_down_corners = false;
    bool add_extra_perimeters = false;
    bool increase_infill_overlap = false;
    
    // Validate action is within constraints
    bool is_valid(const PrintState& state) const;
    void clamp_to_constraints(const PrintState& state);
};

// Reward calculation for RL training
struct RewardComponents {
    // Quality rewards
    double adhesion_reward = 0.0;
    double surface_quality_reward = 0.0;
    double dimensional_accuracy_reward = 0.0;
    double strength_reward = 0.0;
    
    // Efficiency rewards  
    double speed_reward = 0.0;
    double material_usage_reward = 0.0;
    double energy_efficiency_reward = 0.0;
    
    // Penalty components
    double failure_penalty = 0.0;
    double waste_penalty = 0.0;
    double constraint_violation_penalty = 0.0;
    
    // Calculate total weighted reward
    double get_total_reward(const std::vector<double>& weights) const;
};

// Experience replay buffer for RL training
struct Experience {
    PrintState state;
    PrintAction action;
    double reward;
    PrintState next_state;
    bool is_terminal;
    
    // Additional metadata
    double importance_weight = 1.0;
    double td_error = 0.0;
    int64_t timestamp;
    std::string episode_id;
};

// Advanced Deep Q-Network (DQN) with improvements
class ReinforcementOptimizer {
public:
    // RL algorithm configuration
    struct RLConfig {
        // Learning parameters
        double learning_rate = 1e-4;
        double discount_factor = 0.99;
        double epsilon_start = 1.0;        // Initial exploration
        double epsilon_end = 0.01;         // Final exploration
        double epsilon_decay = 0.995;      // Exploration decay rate
        
        // Network architecture
        int state_dimension = 32;          // Size of state vector
        int action_dimension = 16;         // Size of action vector (discretized)
        int hidden_layers = 4;
        int hidden_dimension = 512;
        bool use_dueling_network = true;   // Dueling DQN architecture
        bool use_double_dqn = true;        // Double DQN for stable learning
        
        // Experience replay
        int replay_buffer_size = 100000;
        int batch_size = 64;
        int min_experiences = 1000;       // Min experiences before training
        double priority_alpha = 0.6;      // Prioritized experience replay
        double priority_beta = 0.4;       // Importance sampling correction
        
        // Training parameters
        int training_episodes = 1000;
        int max_episode_length = 500;
        int target_update_frequency = 100; // Update target network every N steps
        int evaluation_frequency = 50;     // Evaluate policy every N episodes
        
        // Reward shaping
        std::vector<double> reward_weights = {0.3, 0.2, 0.2, 0.15, 0.1, 0.05}; // Quality, speed, etc.
        double exploration_bonus = 0.01;   // Bonus for exploring new states
        double curriculum_difficulty = 0.5; // Start with easier problems
        
        // Advanced features
        bool use_noisy_networks = false;   // Noisy networks for exploration
        bool use_rainbow_dqn = false;      // Full Rainbow DQN implementation
        bool enable_multi_step_learning = true; // N-step bootstrapping
        int n_step = 3;                    // Steps for n-step learning
    };
    
    // Training result with comprehensive metrics
    struct TrainingResult {
        // Performance evolution
        std::vector<double> episode_rewards;
        std::vector<double> episode_lengths;
        std::vector<double> epsilon_values;
        std::vector<double> loss_values;
        
        // Final performance metrics
        double average_reward = 0.0;
        double best_episode_reward = 0.0;
        double policy_stability = 0.0;     // Variance in recent performance
        double sample_efficiency = 0.0;    // Reward per sample
        
        // Quality improvements achieved
        double adhesion_improvement = 0.0; // % better adhesion vs baseline
        double speed_improvement = 0.0;    // % faster printing vs baseline
        double quality_improvement = 0.0;  // % better surface quality
        
        // Training statistics
        int total_episodes = 0;
        int total_steps = 0;
        double training_time_hours = 0.0;
        bool converged = false;
        
        // Policy analysis
        std::vector<std::string> most_used_actions;
        std::unordered_map<std::string, int> action_frequency;
        double exploration_coverage = 0.0; // % of state space explored
    };
    
    // Constructor and setup
    ReinforcementOptimizer(const RLConfig& config = RLConfig{});
    ~ReinforcementOptimizer();
    
    // Training interface
    TrainingResult train_on_synthetic_data(
        int num_episodes = 1000,
        const std::string& material_type = "PLA");
    
    TrainingResult train_on_real_prints(
        const std::vector<geometry::ToolPath>& training_toolpaths,
        const std::vector<double>& quality_scores);
    
    TrainingResult fine_tune_policy(
        const std::vector<Experience>& expert_demonstrations);
    
    // Policy execution
    PrintAction select_action(const PrintState& state, bool use_exploration = false) const;
    
    std::vector<PrintAction> optimize_toolpath(
        const geometry::ToolPath& toolpath,
        const std::string& material_type = "PLA") const;
    
    // Real-time adaptation during printing
    PrintAction adapt_to_feedback(
        const PrintState& current_state,
        const RewardComponents& recent_performance);
    
    void update_from_print_outcome(
        const std::vector<Experience>& print_episode,
        double final_quality_score);
    
    // Policy evaluation and analysis
    double evaluate_policy(
        const std::vector<geometry::ToolPath>& test_toolpaths,
        int evaluation_episodes = 10) const;
    
    std::vector<PrintAction> generate_policy_rollout(
        const PrintState& initial_state,
        int max_steps = 100) const;
    
    // Advanced features
    void load_expert_demonstrations(const std::vector<Experience>& demonstrations);
    void enable_curriculum_learning(const std::vector<double>& difficulty_levels);
    void set_multi_objective_rewards(const std::vector<std::string>& objectives);
    
    // Model introspection
    std::vector<double> get_state_value_estimates(const std::vector<PrintState>& states) const;
    std::vector<std::vector<double>> get_action_q_values(const std::vector<PrintState>& states) const;
    
    // Policy persistence
    bool save_policy(const std::string& filename) const;
    bool load_policy(const std::string& filename);
    
    // Transfer learning
    bool load_pretrained_policy(const std::string& pretrained_model);
    TrainingResult transfer_to_new_material(const std::string& target_material);
    
private:
    class Impl; // PIMPL for complex RL implementation
    std::unique_ptr<Impl> pimpl_;
    
    RLConfig config_;
    bool is_trained_;
    
    // Internal state management
    std::vector<Experience> experience_buffer_;
    std::vector<PrintState> state_history_;
    double current_epsilon_;
    int training_steps_;
    
    // Environment simulation
    PrintState simulate_print_step(
        const PrintState& state,
        const PrintAction& action,
        const geometry::PathSegment& segment) const;
    
    RewardComponents calculate_reward(
        const PrintState& old_state,
        const PrintAction& action,
        const PrintState& new_state) const;
    
    bool is_terminal_state(const PrintState& state) const;
    
    // State and action encoding
    std::vector<double> encode_state(const PrintState& state) const;
    PrintAction decode_action(const std::vector<double>& action_vector) const;
    std::vector<double> discretize_action(const PrintAction& action) const;
    
    // Network training utilities
    void update_networks(const std::vector<Experience>& batch);
    void update_target_network();
    double calculate_td_error(const Experience& experience) const;
    
    // Exploration strategies
    PrintAction epsilon_greedy_action(const PrintState& state) const;
    PrintAction noisy_network_action(const PrintState& state) const;
    PrintAction ucb_action(const PrintState& state) const;
    
    // Curriculum learning
    PrintState generate_curriculum_state(double difficulty) const;
    double calculate_state_difficulty(const PrintState& state) const;
    void adjust_curriculum_difficulty(double performance);
};

// Specialized RL environments for different optimization tasks
namespace environments {
    
    // Speed optimization environment
    class SpeedOptimizationEnv {
    public:
        PrintState reset();
        std::pair<PrintState, double> step(const PrintAction& action);
        bool is_done() const;
        double get_max_reward() const { return 100.0; }
        
    private:
        geometry::ToolPath current_toolpath_;
        int current_segment_;
        double accumulated_time_;
    };
    
    // Quality optimization environment  
    class QualityOptimizationEnv {
    public:
        PrintState reset();
        std::pair<PrintState, double> step(const PrintAction& action);
        bool is_done() const;
        double get_max_reward() const { return 100.0; }
        
    private:
        std::vector<neural::PathFeature> quality_features_;
        double surface_quality_score_;
        double adhesion_score_;
    };
    
    // Multi-objective optimization environment
    class MultiObjectiveEnv {
    public:
        MultiObjectiveEnv(const std::vector<double>& objective_weights);
        PrintState reset();
        std::pair<PrintState, double> step(const PrintAction& action);
        bool is_done() const;
        RewardComponents get_detailed_reward() const;
        
    private:
        std::vector<double> weights_;
        RewardComponents current_rewards_;
    };
}

// Utility functions for RL training
namespace rl_utils {
    // Data collection and preprocessing
    std::vector<Experience> collect_random_experiences(
        int num_experiences,
        const geometry::ToolPath& toolpath);
    
    std::vector<Experience> simulate_expert_policy(
        const geometry::ToolPath& toolpath,
        const std::string& expert_policy_type = "conservative");
    
    // Reward shaping and engineering
    RewardComponents calculate_shaped_rewards(
        const PrintState& state,
        const PrintAction& action,
        const geometry::PathSegment& segment);
    
    double calculate_potential_function(const PrintState& state);
    
    // State space analysis
    std::vector<PrintState> generate_state_samples(
        int num_samples,
        const std::string& distribution = "uniform");
    
    double calculate_state_space_coverage(
        const std::vector<PrintState>& visited_states);
    
    // Policy visualization and analysis
    void plot_policy_heatmap(
        const ReinforcementOptimizer& optimizer,
        const std::string& output_file);
    
    std::vector<double> analyze_action_preferences(
        const ReinforcementOptimizer& optimizer,
        const std::vector<PrintState>& test_states);
}

} // namespace learning
} // namespace ai
} // namespace mako