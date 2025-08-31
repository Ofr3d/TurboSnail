#include "reinforcement_optimizer.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <iostream>
#include <cassert>
#include <cmath>

namespace mako {
namespace ai {
namespace learning {

// Test suite for Reinforcement Learning implementation
class RLTestSuite {
public:
    static void run_all_tests() {
        utils::Logger::info("Starting RL Test Suite...");
        
        test_state_action_encoding();
        test_reward_calculation();
        test_experience_replay_buffer();
        test_neural_network_forward_pass();
        test_environments();
        test_policy_training();
        test_expert_demonstrations();
        test_state_space_coverage();
        test_real_time_adaptation();
        test_policy_persistence();
        
        utils::Logger::info("✅ All RL tests passed successfully!");
    }
    
private:
    static void test_state_action_encoding() {
        utils::Logger::info("Testing state/action encoding...");
        
        // Create test state
        PrintState state;
        state.current_position = {100.0, 150.0};
        state.current_width = 0.4;
        state.current_speed = 50.0;
        state.current_temperature = 210.0;
        state.overhang_risk = 0.3;
        state.bridging_risk = 0.5;
        state.layer_number = 25;
        state.total_progress = 0.5;
        
        // Test state encoding
        ReinforcementOptimizer optimizer;
        auto encoded = optimizer.pimpl_->encode_state(state);
        
        assert(encoded.size() == 32);
        assert(encoded[0] == 0.5); // x position normalized
        assert(encoded[1] == 0.75); // y position normalized  
        assert(std::abs(encoded[4] - 0.25) < 0.01); // width normalized (0.4-0.2)/0.8 = 0.25
        assert(std::abs(encoded[5] - 0.211) < 0.01); // speed normalized (50-10)/190 ≈ 0.211
        
        // Test action encoding/decoding
        PrintAction action;
        action.width_adjustment = 0.1;
        action.speed_adjustment = -0.2;
        action.temperature_adjustment = 5.0;
        action.enable_cooling = true;
        
        // Validate action
        assert(action.is_valid(state));
        
        // Test constraint clamping
        action.width_adjustment = 2.0; // Extreme value
        action.clamp_to_constraints(state);
        assert(action.width_adjustment < 1.0); // Should be clamped
        
        utils::Logger::info("✅ State/action encoding tests passed");
    }
    
    static void test_reward_calculation() {
        utils::Logger::info("Testing reward calculation...");
        
        PrintState old_state, new_state;
        PrintAction action;
        
        // Set up test scenario
        old_state.recent_adhesion_quality = 0.6;
        old_state.recent_surface_quality = 0.7;
        old_state.overhang_risk = 0.4;
        
        new_state = old_state;
        new_state.recent_adhesion_quality = 0.8; // Improvement
        new_state.recent_surface_quality = 0.9;  // Improvement
        new_state.overhang_risk = 0.3; // Reduced risk
        
        action.width_adjustment = 0.05; // Small adjustment
        action.speed_adjustment = -0.1; // Slower for quality
        
        ReinforcementOptimizer optimizer;
        double reward = optimizer.pimpl_->calculate_reward(old_state, action, new_state);
        
        assert(reward > 0.0); // Should be positive for improvements
        
        // Test constraint violation penalty
        new_state.current_width = 1.5; // Violates max constraint
        double penalty_reward = optimizer.pimpl_->calculate_reward(old_state, action, new_state);
        assert(penalty_reward < reward); // Should be lower due to constraint violation
        
        // Test RewardComponents
        RewardComponents components;
        components.adhesion_reward = 8.0;
        components.surface_quality_reward = 7.0;
        components.speed_reward = 5.0;
        components.failure_penalty = -2.0;
        
        std::vector<double> weights = {0.3, 0.3, 0.2, 0.1, 0.1, 0.0};
        double total = components.get_total_reward(weights);
        
        double expected = 0.3 * (8.0 + 7.0 + 0.0 + 0.0) + 0.3 * 5.0 + 0.2 * 0.0 + 
                         0.1 * 0.0 + 0.1 * (-2.0) + 0.0 * 0.0;
        assert(std::abs(total - expected) < 0.01);
        
        utils::Logger::info("✅ Reward calculation tests passed");
    }
    
    static void test_experience_replay_buffer() {
        utils::Logger::info("Testing experience replay buffer...");
        
        PrioritizedReplayBuffer buffer(100, 0.6, 0.4);
        
        // Add experiences
        for (int i = 0; i < 50; i++) {
            Experience exp;
            exp.state.current_width = 0.3 + i * 0.01;
            exp.reward = i * 0.1;
            exp.is_terminal = (i == 49);
            
            double td_error = std::abs(exp.reward) + 0.1;
            buffer.add(exp, td_error);
        }
        
        assert(buffer.size() == 50);
        
        // Test sampling
        std::vector<double> weights;
        std::vector<int> indices;
        auto batch = buffer.sample(10, weights, indices);
        
        assert(batch.size() == 10);
        assert(weights.size() == 10);
        assert(indices.size() == 10);
        
        // Test priority updates
        std::vector<double> new_td_errors(10, 0.5);
        buffer.update_priorities(indices, new_td_errors);
        
        // Test buffer overflow
        for (int i = 0; i < 60; i++) {
            Experience exp;
            exp.reward = i;
            buffer.add(exp, 1.0);
        }
        
        assert(buffer.size() == 100); // Should not exceed max size
        
        utils::Logger::info("✅ Experience replay buffer tests passed");
    }
    
    static void test_neural_network_forward_pass() {
        utils::Logger::info("Testing neural network forward pass...");
        
        std::vector<int> hidden_dims = {128, 64};
        DQNetwork network(32, 16, hidden_dims, true); // Dueling network
        
        // Test forward pass
        std::vector<double> input(32, 0.5); // All 0.5
        auto output = network.forward(input);
        
        assert(output.size() == 16);
        
        // Test that output values are reasonable (not NaN or infinite)
        for (double val : output) {
            assert(std::isfinite(val));
            assert(val > -100.0 && val < 100.0); // Reasonable range
        }
        
        // Test with different input
        std::fill(input.begin(), input.end(), 0.0);
        auto zero_output = network.forward(input);
        assert(zero_output.size() == 16);
        
        std::fill(input.begin(), input.end(), 1.0);
        auto one_output = network.forward(input);
        assert(one_output.size() == 16);
        
        // Output should be different for different inputs
        bool different = false;
        for (size_t i = 0; i < output.size(); i++) {
            if (std::abs(zero_output[i] - one_output[i]) > 0.01) {
                different = true;
                break;
            }
        }
        assert(different);
        
        // Test standard DQN (non-dueling)
        DQNetwork standard_network(32, 16, hidden_dims, false);
        auto standard_output = standard_network.forward(input);
        assert(standard_output.size() == 16);
        
        utils::Logger::info("✅ Neural network tests passed");
    }
    
    static void test_environments() {
        utils::Logger::info("Testing RL environments...");
        
        // Test Speed Optimization Environment
        environments::SpeedOptimizationEnv speed_env;
        auto initial_state = speed_env.reset();
        assert(!speed_env.is_done());
        
        PrintAction test_action;
        test_action.speed_adjustment = 0.2; // Increase speed
        auto [next_state, reward] = speed_env.step(test_action);
        
        assert(next_state.current_speed > initial_state.current_speed);
        assert(std::isfinite(reward));
        
        // Test Quality Optimization Environment  
        environments::QualityOptimizationEnv quality_env;
        auto quality_state = quality_env.reset();
        assert(!quality_env.is_done());
        
        test_action.enable_cooling = true;
        test_action.speed_adjustment = -0.2; // Slower for quality
        auto [quality_next, quality_reward] = quality_env.step(test_action);
        assert(std::isfinite(quality_reward));
        
        // Test Multi-objective Environment
        std::vector<double> weights = {0.3, 0.25, 0.2, 0.15, 0.1};
        environments::MultiObjectiveEnv multi_env(weights);
        auto multi_state = multi_env.reset();
        assert(!multi_env.is_done());
        
        auto [multi_next, multi_reward] = multi_env.step(test_action);
        auto detailed_rewards = multi_env.get_detailed_reward();
        assert(std::isfinite(multi_reward));
        assert(std::isfinite(detailed_rewards.adhesion_reward));
        
        utils::Logger::info("✅ Environment tests passed");
    }
    
    static void test_policy_training() {
        utils::Logger::info("Testing policy training...");
        
        ReinforcementOptimizer::RLConfig config;
        config.training_episodes = 10; // Small for testing
        config.max_episode_length = 20;
        config.min_experiences = 5;
        config.batch_size = 4;
        config.replay_buffer_size = 100;
        
        ReinforcementOptimizer optimizer(config);
        
        utils::PerformanceTimer timer;
        timer.start();
        
        auto result = optimizer.train_on_synthetic_data(10, "PLA");
        
        timer.stop();
        
        assert(result.total_episodes == 10);
        assert(result.episode_rewards.size() == 10);
        assert(result.training_time_hours > 0.0);
        assert(result.average_reward != 0.0);
        assert(std::isfinite(result.best_episode_reward));
        
        // Test that optimizer is now trained
        PrintState test_state;
        test_state.current_width = 0.4;
        test_state.current_speed = 50.0;
        test_state.current_temperature = 210.0;
        
        auto action = optimizer.select_action(test_state, false);
        assert(action.is_valid(test_state));
        
        utils::Logger::info("Training completed in " + 
                           std::to_string(timer.get_elapsed_seconds()) + " seconds");
        
        utils::Logger::info("✅ Policy training tests passed");
    }
    
    static void test_expert_demonstrations() {
        utils::Logger::info("Testing expert demonstrations...");
        
        // Create test toolpath
        geometry::ToolPath toolpath;
        for (int i = 0; i < 20; i++) {
            geometry::PathSegment segment;
            segment.start = {static_cast<double>(i), static_cast<double>(i * 2)};
            segment.end = {static_cast<double>(i + 1), static_cast<double>((i + 1) * 2)};
            segment.width = 0.4;
            segment.speed = 50.0;
            segment.segment_type = i % 3;
            segment.layer_number = i / 10;
            toolpath.segments.push_back(segment);
        }
        
        // Test conservative expert
        auto conservative_exp = rl_utils::simulate_expert_policy(toolpath, "conservative");
        assert(conservative_exp.size() == 20);
        
        // Verify conservative behavior
        for (const auto& exp : conservative_exp) {
            assert(exp.reward >= 5.0); // Expert should get good rewards
            assert(exp.importance_weight == 1.5); // Expert experiences more important
            
            // Conservative should prefer slower speeds for quality
            if (exp.state.overhang_risk > 0.5 || exp.state.bridging_risk > 0.5) {
                assert(exp.action.speed_adjustment <= 0.0 || exp.action.enable_cooling);
            }
        }
        
        // Test speed-optimized expert
        auto speed_exp = rl_utils::simulate_expert_policy(toolpath, "speed_optimized");
        assert(speed_exp.size() == 20);
        
        // Test balanced expert
        auto balanced_exp = rl_utils::simulate_expert_policy(toolpath, "balanced");
        assert(balanced_exp.size() == 20);
        
        utils::Logger::info("✅ Expert demonstration tests passed");
    }
    
    static void test_state_space_coverage() {
        utils::Logger::info("Testing state space coverage analysis...");
        
        // Generate state samples
        auto uniform_states = rl_utils::generate_state_samples(100, "uniform");
        assert(uniform_states.size() == 100);
        
        auto normal_states = rl_utils::generate_state_samples(100, "normal");
        assert(normal_states.size() == 100);
        
        auto challenging_states = rl_utils::generate_state_samples(100, "challenging");
        assert(challenging_states.size() == 100);
        
        // Test coverage calculation
        double uniform_coverage = rl_utils::calculate_state_space_coverage(uniform_states);
        double normal_coverage = rl_utils::calculate_state_space_coverage(normal_states);
        double challenging_coverage = rl_utils::calculate_state_space_coverage(challenging_states);
        
        assert(uniform_coverage >= 0.0 && uniform_coverage <= 1.0);
        assert(normal_coverage >= 0.0 && normal_coverage <= 1.0);
        assert(challenging_coverage >= 0.0 && challenging_coverage <= 1.0);
        
        // Uniform should have better coverage than normal
        assert(uniform_coverage >= normal_coverage);
        
        // Test with more samples
        auto large_sample = rl_utils::generate_state_samples(1000, "uniform");
        double large_coverage = rl_utils::calculate_state_space_coverage(large_sample);
        assert(large_coverage >= uniform_coverage); // More samples = better coverage
        
        utils::Logger::info("✅ State space coverage tests passed");
    }
    
    static void test_real_time_adaptation() {
        utils::Logger::info("Testing real-time adaptation...");
        
        ReinforcementOptimizer optimizer;
        
        // Simulate training first (minimal)
        optimizer.train_on_synthetic_data(5, "PLA");
        
        // Test adaptation to feedback
        PrintState current_state;
        current_state.current_width = 0.4;
        current_state.current_speed = 50.0;
        current_state.current_temperature = 210.0;
        current_state.overhang_risk = 0.6; // High risk scenario
        
        RewardComponents poor_performance;
        poor_performance.adhesion_reward = 3.0; // Poor
        poor_performance.surface_quality_reward = 4.0; // Poor
        poor_performance.failure_penalty = -5.0; // High penalty
        
        auto adaptive_action = optimizer.adapt_to_feedback(current_state, poor_performance);
        assert(adaptive_action.is_valid(current_state));
        
        // Test with good performance
        RewardComponents good_performance;
        good_performance.adhesion_reward = 9.0; // Good
        good_performance.surface_quality_reward = 8.5; // Good
        good_performance.failure_penalty = 0.0; // No penalty
        
        auto conservative_action = optimizer.adapt_to_feedback(current_state, good_performance);
        assert(conservative_action.is_valid(current_state));
        
        // Test batch update from print outcome
        std::vector<Experience> print_episode;
        for (int i = 0; i < 10; i++) {
            Experience exp;
            exp.state = current_state;
            exp.action = adaptive_action;
            exp.reward = 6.0 + i * 0.1; // Improving over time
            exp.next_state = current_state;
            exp.is_terminal = (i == 9);
            print_episode.push_back(exp);
        }
        
        optimizer.update_from_print_outcome(print_episode, 8.5); // Good final quality
        
        utils::Logger::info("✅ Real-time adaptation tests passed");
    }
    
    static void test_policy_persistence() {
        utils::Logger::info("Testing policy persistence...");
        
        ReinforcementOptimizer optimizer;
        
        // Train a small policy
        optimizer.train_on_synthetic_data(5, "PLA");
        
        // Test save
        std::string filename = "test_policy.rl";
        bool save_success = optimizer.save_policy(filename);
        assert(save_success);
        
        // Test load
        ReinforcementOptimizer loaded_optimizer;
        bool load_success = loaded_optimizer.load_policy(filename);
        assert(load_success);
        
        // Test that loaded optimizer can make decisions
        PrintState test_state;
        test_state.current_width = 0.4;
        test_state.current_speed = 50.0;
        test_state.current_temperature = 210.0;
        
        auto original_action = optimizer.select_action(test_state, false);
        auto loaded_action = loaded_optimizer.select_action(test_state, false);
        
        // Actions should be similar (allowing for some randomness)
        assert(std::abs(original_action.width_adjustment - loaded_action.width_adjustment) < 0.1);
        
        // Clean up
        std::remove(filename.c_str());
        
        utils::Logger::info("✅ Policy persistence tests passed");
    }
};

} // namespace learning
} // namespace ai
} // namespace mako

// Test runner function
int main() {
    try {
        mako::ai::learning::RLTestSuite::run_all_tests();
        std::cout << "🎉 All Reinforcement Learning tests completed successfully!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "❌ Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ Test failed with unknown exception" << std::endl;
        return 1;
    }
}