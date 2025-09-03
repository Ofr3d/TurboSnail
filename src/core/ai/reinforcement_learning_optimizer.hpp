#pragma once
#include "neural_physics_trainer.hpp"
#include "../performance/parallel_physics_engine.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <functional>
#include <random>
#include <queue>

namespace mako::core::ai {

// Reinforcement learning system for automatic parameter optimization
class ReinforcementLearningOptimizer {
public:
    // RL algorithm types for different optimization scenarios
    enum class RLAlgorithm {
        PPO,                    // Proximal Policy Optimization (stable, general-purpose)
        SAC,                    // Soft Actor-Critic (continuous actions, sample efficient)
        TD3,                    // Twin Delayed DDPG (continuous control, robust)
        RAINBOW_DQN,            // Rainbow DQN (discrete actions, comprehensive)
        A3C,                    // Asynchronous Actor-Critic (parallel training)
        DDPG,                   // Deep Deterministic Policy Gradient (continuous)
        MULTI_AGENT_MADDPG     // Multi-agent for complex multi-objective optimization
    };
    
    // State representation for 3D printing environment
    struct PrintingEnvironmentState {
        // Current print parameters
        float nozzle_temperature = 210.0f;
        float bed_temperature = 60.0f;
        float print_speed = 50.0f;
        float layer_height = 0.2f;
        float flow_rate = 1.0f;
        float fan_speed = 100.0f;
        
        // Geometry characteristics
        float part_volume = 0.0f;
        float part_complexity_score = 0.0f;
        float surface_area_to_volume_ratio = 0.0f;
        float max_overhang_angle = 0.0f;
        float support_volume_ratio = 0.0f;
        
        // Material properties
        std::string material_type = "PLA";
        float material_flow_characteristics = 1.0f;
        float material_thermal_expansion = 68e-6f;
        
        // Environmental factors
        float ambient_temperature = 20.0f;
        float humidity = 50.0f;
        bool enclosure_present = false;
        
        // Real-time feedback (during printing)
        float current_layer_progress = 0.0f;
        float measured_temperature = 0.0f;
        float measured_flow_rate = 1.0f;
        std::vector<float> thermal_history;        // Last 10 measurements
        std::vector<float> quality_score_history;  // Last 10 layer quality scores
        
        // Physics predictions
        float predicted_warping_risk = 0.0f;
        float predicted_adhesion_score = 1.0f;
        float predicted_support_success = 1.0f;
        
        // Convert to normalized feature vector for RL agent
        std::vector<float> to_feature_vector() const;
        static int get_feature_vector_size();
    };
    
    // Action space for parameter adjustments
    struct ParameterAction {
        // Discrete actions (small adjustments)
        enum DiscreteAction {
            NO_CHANGE,
            INCREASE_NOZZLE_TEMP_SMALL,    // +2°C
            DECREASE_NOZZLE_TEMP_SMALL,    // -2°C
            INCREASE_NOZZLE_TEMP_LARGE,    // +5°C
            DECREASE_NOZZLE_TEMP_LARGE,    // -5°C
            INCREASE_SPEED,                // +5 mm/s
            DECREASE_SPEED,                // -5 mm/s
            INCREASE_FLOW,                 // +0.05
            DECREASE_FLOW,                 // -0.05
            INCREASE_FAN,                  // +10%
            DECREASE_FAN,                  // -10%
            ACTION_COUNT
        };
        
        // Continuous actions (for SAC, TD3, DDPG)
        struct ContinuousAction {
            float temperature_delta = 0.0f;    // [-10, +10] degrees
            float speed_delta = 0.0f;          // [-20, +20] mm/s  
            float flow_delta = 0.0f;           // [-0.2, +0.2] multiplier
            float fan_delta = 0.0f;            // [-50, +50] percent
            float layer_height_delta = 0.0f;   // [-0.05, +0.05] mm
            
            std::vector<float> to_action_vector() const;
            void from_action_vector(const std::vector<float>& action_vec);
            static int get_action_vector_size();
        };
        
        DiscreteAction discrete_action = NO_CHANGE;
        ContinuousAction continuous_action;
        bool use_continuous = true;
    };
    
    // Reward function design for multi-objective optimization
    struct RewardFunction {
        // Primary objectives
        float print_success_weight = 10.0f;          // Success/failure reward
        float quality_score_weight = 5.0f;           // Surface quality, accuracy
        float time_efficiency_weight = 2.0f;         // Print time minimization
        float material_efficiency_weight = 1.5f;     // Material waste reduction
        
        // Secondary objectives
        float energy_efficiency_weight = 1.0f;       // Power consumption
        float dimensional_accuracy_weight = 3.0f;    // ±tolerance achievement
        float surface_finish_weight = 2.5f;          // Ra, Rz surface metrics
        
        // Penalty terms
        float parameter_instability_penalty = -2.0f; // Rapid parameter changes
        float physics_violation_penalty = -5.0f;     // Impossible parameters
        float printer_damage_risk_penalty = -20.0f;  // Hardware protection
        
        // Calculate total reward
        float calculate_reward(
            const PrintingEnvironmentState& state,
            const ParameterAction& action,
            const algorithms::PhysicsFailurePredictor::PredictionResult& prediction,
            bool print_success,
            float quality_score = 1.0f
        ) const;
        
        // Dynamic reward shaping
        void adapt_weights_based_on_user_priority(
            float quality_priority = 0.5f,      // 0=speed, 1=quality
            float cost_sensitivity = 0.3f       // 0=cost insensitive, 1=very cost sensitive
        );
    };
    
    // Training configuration
    struct RLTrainingConfig {
        RLAlgorithm algorithm = RLAlgorithm::SAC;
        
        // Network architecture
        std::vector<int> actor_hidden_sizes = {512, 256, 128};
        std::vector<int> critic_hidden_sizes = {512, 256, 128};
        float learning_rate_actor = 0.0003f;
        float learning_rate_critic = 0.001f;
        
        // Training hyperparameters
        int max_episodes = 10000;
        int max_steps_per_episode = 1000;
        float discount_factor = 0.99f;
        float exploration_noise = 0.1f;
        int replay_buffer_size = 1000000;
        int batch_size = 256;
        int warmup_steps = 10000;
        
        // Advanced techniques
        bool use_prioritized_replay = true;
        bool use_hindsight_experience_replay = false;
        bool use_curriculum_learning = true;
        bool use_population_based_training = false;
        
        // Safety constraints
        bool enable_safe_exploration = true;
        float safety_constraint_violation_cost = -10.0f;
        std::vector<std::pair<float, float>> parameter_bounds; // min, max for each parameter
        
        // Multi-objective optimization
        bool use_pareto_frontier_optimization = true;
        std::vector<float> objective_weights = {0.4f, 0.3f, 0.2f, 0.1f}; // quality, speed, cost, reliability
        
        RewardFunction reward_function;
        std::string model_save_path = "./rl_models/";
        bool enable_tensorboard = true;
        int save_model_every_n_episodes = 1000;
    };
    
    // Training progress and metrics
    struct TrainingMetrics {
        std::vector<float> episode_rewards;
        std::vector<float> episode_lengths;
        std::vector<float> success_rates;           // Moving average success rate
        std::vector<float> average_quality_scores;
        std::vector<float> parameter_stability_scores;
        
        // Multi-objective metrics
        std::vector<std::vector<float>> pareto_frontier_points;
        float hypervolume_indicator = 0.0f;
        
        // Learning progress
        float current_exploration_rate = 1.0f;
        float policy_loss = 0.0f;
        float value_loss = 0.0f;
        float entropy_loss = 0.0f;
        
        int total_episodes = 0;
        int total_timesteps = 0;
        float best_episode_reward = -std::numeric_limits<float>::infinity();
        uint64_t training_time_ms = 0;
        
        bool converged = false;
        std::string convergence_criteria_met;
    };

public:
    explicit ReinforcementLearningOptimizer(const RLTrainingConfig& config = {});
    ~ReinforcementLearningOptimizer();
    
    // Training pipeline
    std::future<TrainingMetrics> train_async();
    TrainingMetrics train_synchronous();
    void pause_training();
    void resume_training();
    void stop_training();
    
    // Real-time parameter optimization during printing
    struct OptimizationResult {
        ParameterAction recommended_action;
        float confidence_score = 0.0f;
        float expected_improvement = 0.0f;
        algorithms::PrintingConditions optimized_parameters;
        std::vector<std::string> reasoning;
        uint64_t inference_time_us = 0;
    };
    
    OptimizationResult optimize_parameters_real_time(
        const PrintingEnvironmentState& current_state
    );
    
    // Batch optimization for pre-print parameter tuning
    struct BatchOptimizationTask {
        algorithms::PhysicsFailurePredictor::PrintGeometry geometry;
        algorithms::PrintingConditions initial_parameters;
        algorithms::PhysicsFailurePredictor::EnvironmentalFactors environment;
        std::vector<float> user_priority_weights; // quality, speed, cost, reliability
    };
    
    std::vector<OptimizationResult> optimize_parameters_batch(
        const std::vector<BatchOptimizationTask>& tasks
    );
    
    // Simulation environment for training
    class PrintingSimulationEnvironment {
    public:
        PrintingSimulationEnvironment(
            std::shared_ptr<performance::ParallelPhysicsEngine> physics_engine
        );
        
        PrintingEnvironmentState reset(const BatchOptimizationTask& task);
        
        struct StepResult {
            PrintingEnvironmentState next_state;
            float reward;
            bool done;
            bool success;
            std::unordered_map<std::string, float> info;
        };
        
        StepResult step(
            const PrintingEnvironmentState& current_state,
            const ParameterAction& action
        );
        
        // Advanced simulation modes
        void enable_realistic_printer_dynamics(bool enable = true);
        void set_failure_injection_rate(float rate = 0.1f);    // Inject random failures for robustness
        void enable_multi_material_simulation(bool enable = true);
        void set_print_time_acceleration(float factor = 100.0f); // Speed up simulation
        
    private:
        std::shared_ptr<performance::ParallelPhysicsEngine> m_physics_engine;
        std::shared_ptr<NeuralPhysicsTrainer> m_physics_predictor;
        
        // Simulation state
        BatchOptimizationTask m_current_task;
        PrintingEnvironmentState m_current_state;
        int m_current_step = 0;
        int m_max_steps_per_episode = 1000;
        
        // Simulation configuration
        bool m_realistic_dynamics_enabled = false;
        float m_failure_injection_rate = 0.0f;
        bool m_multi_material_enabled = false;
        float m_time_acceleration = 1.0f;
        
        std::mt19937 m_rng;
        std::uniform_real_distribution<float> m_uniform_dist;
    };
    
    // Model management and deployment  
    void save_model(const std::string& filepath);
    void load_model(const std::string& filepath);
    void export_model_for_production(const std::string& filepath);
    
    // Continuous learning from real print outcomes
    void update_from_real_print_feedback(
        const PrintingEnvironmentState& initial_state,
        const std::vector<ParameterAction>& actions_taken,
        bool print_success,
        float quality_score,
        const std::vector<algorithms::FailureMode>& observed_failures = {}
    );
    
    // Multi-objective optimization and Pareto analysis
    struct ParetoOptimizationResult {
        std::vector<algorithms::PrintingConditions> pareto_optimal_parameters;
        std::vector<std::vector<float>> objective_values; // [quality, speed, cost, reliability]
        float hypervolume = 0.0f;
        int num_pareto_points = 0;
    };
    
    ParetoOptimizationResult find_pareto_optimal_parameters(
        const BatchOptimizationTask& task,
        int num_optimization_runs = 100
    );
    
    // Advanced features
    void enable_meta_learning(bool enable = true);        // Learn to learn faster on new materials
    void enable_few_shot_adaptation(bool enable = true);  // Adapt quickly to new printer/material combos
    void enable_sim_to_real_transfer(bool enable = true); // Bridge simulation-reality gap
    
    // Performance monitoring
    TrainingMetrics get_training_metrics() const { return m_metrics; }
    void reset_metrics();
    
    // Interpretability and debugging
    struct PolicyExplanation {
        std::vector<std::pair<std::string, float>> feature_importance;
        std::vector<std::string> decision_reasoning;
        std::vector<float> q_values_per_action;
        float policy_confidence = 0.0f;
        std::string recommended_action_explanation;
    };
    
    PolicyExplanation explain_policy_decision(
        const PrintingEnvironmentState& state,
        const OptimizationResult& result
    );

private:
    RLTrainingConfig m_config;
    TrainingMetrics m_metrics;
    
    // RL algorithm implementations (using libraries like PyTorch C++, TensorFlow C++, etc.)
    std::unique_ptr<void> m_actor_network;          // Type-erased actor network
    std::unique_ptr<void> m_critic_network;         // Type-erased critic network  
    std::unique_ptr<void> m_target_networks;        // Type-erased target networks
    std::unique_ptr<void> m_replay_buffer;          // Type-erased experience replay buffer
    std::unique_ptr<void> m_optimizer;              // Type-erased optimizer
    
    // Training environment
    std::unique_ptr<PrintingSimulationEnvironment> m_simulation_env;
    
    // Training state
    std::atomic<bool> m_training_in_progress{false};
    std::atomic<bool> m_training_paused{false};
    std::atomic<bool> m_stop_requested{false};
    std::atomic<int> m_current_episode{0};
    
    // Multi-objective optimization
    class ParetoFrontierTracker {
    public:
        void add_solution(
            const algorithms::PrintingConditions& parameters,
            const std::vector<float>& objectives
        );
        
        std::vector<std::pair<algorithms::PrintingConditions, std::vector<float>>> 
        get_pareto_frontier() const;
        
        float calculate_hypervolume(const std::vector<float>& reference_point) const;
        
        bool is_dominated(
            const std::vector<float>& objectives1,
            const std::vector<float>& objectives2
        ) const;
        
    private:
        std::vector<std::pair<algorithms::PrintingConditions, std::vector<float>>> m_solutions;
        mutable std::mutex m_solutions_mutex;
    };
    
    std::unique_ptr<ParetoFrontierTracker> m_pareto_tracker;
    
    // Advanced learning techniques
    bool m_meta_learning_enabled = false;
    bool m_few_shot_adaptation_enabled = false;
    bool m_sim_to_real_transfer_enabled = false;
    
    // Safety and constraint handling
    bool is_action_safe(
        const PrintingEnvironmentState& state,
        const ParameterAction& action
    ) const;
    
    ParameterAction apply_safety_constraints(
        const PrintingEnvironmentState& state,
        const ParameterAction& proposed_action
    ) const;
    
    // Learning rate scheduling and curriculum
    void update_learning_rates(int episode);
    void update_curriculum_difficulty(float success_rate);
    
    // Experience replay and sampling
    struct Experience {
        PrintingEnvironmentState state;
        ParameterAction action;
        float reward;
        PrintingEnvironmentState next_state;
        bool done;
        float priority = 1.0f;
        uint64_t timestamp = 0;
    };
    
    void store_experience(const Experience& exp);
    std::vector<Experience> sample_experiences(int batch_size);
    void update_experience_priorities(
        const std::vector<int>& indices,
        const std::vector<float>& td_errors
    );
    
    // Network architecture builders
    void build_actor_network();
    void build_critic_network();
    void build_target_networks();
    void soft_update_target_networks(float tau = 0.005f);
    
    // Algorithm-specific implementations
    void train_sac_step(const std::vector<Experience>& batch);
    void train_td3_step(const std::vector<Experience>& batch);
    void train_ppo_step(const std::vector<Experience>& trajectory);
    void train_rainbow_dqn_step(const std::vector<Experience>& batch);
    
    // Performance optimization
    void optimize_for_inference_speed();
    void enable_model_quantization(bool enable = true);
    void enable_tensorrt_optimization(bool enable = true);
    
    std::mt19937 m_rng;
    std::uniform_real_distribution<float> m_uniform_dist;
    std::normal_distribution<float> m_normal_dist;
};

// Utility functions for RL optimization
namespace rl_utils {
    
    // Convert between different parameter representations
    algorithms::PrintingConditions action_to_parameters(
        const ReinforcementLearningOptimizer::ParameterAction& action,
        const algorithms::PrintingConditions& current_params
    );
    
    std::vector<float> normalize_state_features(
        const ReinforcementLearningOptimizer::PrintingEnvironmentState& state
    );
    
    // Multi-objective optimization utilities
    std::vector<float> calculate_objective_values(
        const algorithms::PhysicsFailurePredictor::PredictionResult& prediction,
        float print_time_estimate,
        float material_cost_estimate
    );
    
    bool pareto_dominates(
        const std::vector<float>& objectives1,
        const std::vector<float>& objectives2
    );
    
    // Safety constraint validation
    bool validate_parameter_safety(
        const algorithms::PrintingConditions& params,
        const std::string& material_type
    );
    
    algorithms::PrintingConditions clip_parameters_to_safe_range(
        const algorithms::PrintingConditions& params,
        const std::string& material_type
    );
    
    // Curriculum learning helpers
    std::vector<ReinforcementLearningOptimizer::BatchOptimizationTask>
    generate_curriculum_tasks(
        int difficulty_level,        // 1=easy, 10=very hard
        int num_tasks_per_level,
        const std::vector<std::string>& material_types
    );
    
    float calculate_task_difficulty(
        const algorithms::PhysicsFailurePredictor::PrintGeometry& geometry
    );
}

} // namespace mako::core::ai