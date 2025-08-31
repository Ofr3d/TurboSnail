#include "reinforcement_optimizer.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/math_utils.hpp"
#include <random>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <numeric>
#include <cmath>

namespace mako {
namespace ai {
namespace learning {
namespace rl_utils {

// Random experience collection for initial training
std::vector<Experience> collect_random_experiences(
    int num_experiences, const geometry::ToolPath& toolpath) {
    
    std::vector<Experience> experiences;
    experiences.reserve(num_experiences);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> param_dist(-0.5, 0.5);
    std::uniform_real_distribution<> pos_dist(0.0, 200.0);
    std::uniform_real_distribution<> risk_dist(0.0, 1.0);
    std::uniform_int_distribution<> bool_dist(0, 1);
    std::uniform_int_distribution<> type_dist(0, 2);
    
    utils::Logger::info("Collecting " + std::to_string(num_experiences) + 
                       " random experiences for RL training");
    
    for (int i = 0; i < num_experiences; i++) {
        Experience exp;
        
        // Generate random state
        exp.state.current_position = {pos_dist(gen), pos_dist(gen)};
        exp.state.target_position = {pos_dist(gen), pos_dist(gen)};
        exp.state.current_width = 0.2 + risk_dist(gen) * 0.8;
        exp.state.current_speed = 10.0 + risk_dist(gen) * 190.0;
        exp.state.current_temperature = 180.0 + risk_dist(gen) * 100.0;
        exp.state.current_extrusion = 0.5 + risk_dist(gen) * 1.0;
        
        exp.state.layer_number = static_cast<int>(risk_dist(gen) * 500);
        exp.state.layer_progress = risk_dist(gen);
        exp.state.total_progress = risk_dist(gen);
        exp.state.segment_type = type_dist(gen);
        
        exp.state.material_type = (i % 3 == 0) ? "PLA" : (i % 3 == 1) ? "ABS" : "PETG";
        exp.state.ambient_temperature = 15.0 + risk_dist(gen) * 20.0;
        exp.state.bed_temperature = 40.0 + risk_dist(gen) * 80.0;
        exp.state.has_active_cooling = bool_dist(gen);
        
        exp.state.recent_adhesion_quality = risk_dist(gen);
        exp.state.recent_surface_quality = risk_dist(gen);
        exp.state.recent_print_speed = exp.state.current_speed;
        
        exp.state.overhang_risk = risk_dist(gen);
        exp.state.bridging_risk = risk_dist(gen);
        exp.state.warping_risk = risk_dist(gen);
        exp.state.stringing_risk = risk_dist(gen);
        
        // Set realistic constraints
        exp.state.min_width = 0.2;
        exp.state.max_width = 1.0;
        exp.state.min_speed = 10.0;
        exp.state.max_speed = 200.0;
        exp.state.min_temperature = 180.0;
        exp.state.max_temperature = 280.0;
        
        // Generate random action
        exp.action.width_adjustment = param_dist(gen) * 0.4; // ±20%
        exp.action.speed_adjustment = param_dist(gen) * 1.0; // ±50%
        exp.action.temperature_adjustment = param_dist(gen) * 20.0; // ±10°C
        exp.action.extrusion_adjustment = param_dist(gen) * 0.4; // ±20%
        
        exp.action.enable_cooling = bool_dist(gen);
        exp.action.pause_for_cooling = bool_dist(gen) && (risk_dist(gen) > 0.8);
        exp.action.increase_retraction = bool_dist(gen) && (exp.state.stringing_risk > 0.6);
        exp.action.enable_z_hop = bool_dist(gen) && (exp.state.stringing_risk > 0.7);
        exp.action.slow_down_corners = bool_dist(gen) && (exp.state.segment_type == 0);
        exp.action.add_extra_perimeters = bool_dist(gen) && (risk_dist(gen) > 0.9);
        exp.action.increase_infill_overlap = bool_dist(gen) && (exp.state.segment_type == 1);
        
        // Ensure action is valid
        exp.action.clamp_to_constraints(exp.state);
        
        // Generate next state (simulate action effects)
        exp.next_state = exp.state;
        exp.next_state.current_width *= (1.0 + exp.action.width_adjustment);
        exp.next_state.current_speed *= (1.0 + exp.action.speed_adjustment);
        exp.next_state.current_temperature += exp.action.temperature_adjustment;
        exp.next_state.current_extrusion *= (1.0 + exp.action.extrusion_adjustment);
        
        // Clamp to constraints
        exp.next_state.current_width = std::max(exp.state.min_width, 
                                               std::min(exp.state.max_width, exp.next_state.current_width));
        exp.next_state.current_speed = std::max(exp.state.min_speed,
                                               std::min(exp.state.max_speed, exp.next_state.current_speed));
        exp.next_state.current_temperature = std::max(exp.state.min_temperature,
                                                     std::min(exp.state.max_temperature, exp.next_state.current_temperature));
        
        // Update quality metrics based on action
        double quality_change = 0.0;
        
        // Temperature effects
        double optimal_temp = (exp.state.material_type == "PLA") ? 210.0 : 
                             (exp.state.material_type == "ABS") ? 240.0 : 220.0;
        double temp_deviation = std::abs(exp.next_state.current_temperature - optimal_temp) / optimal_temp;
        quality_change += (1.0 - temp_deviation) * 0.2 - 0.1; // Penalty for deviation
        
        // Speed effects
        if (exp.next_state.current_speed < 30.0 && exp.state.overhang_risk > 0.5) {
            quality_change += 0.1; // Slow speed helps overhangs
        }
        if (exp.next_state.current_speed > 100.0) {
            quality_change -= 0.15; // Fast speed hurts quality
        }
        
        // Cooling effects
        if (exp.action.enable_cooling && (exp.state.overhang_risk > 0.4 || exp.state.bridging_risk > 0.4)) {
            quality_change += 0.1;
        }
        
        exp.next_state.recent_adhesion_quality = std::max(0.0, std::min(1.0, 
            exp.state.recent_adhesion_quality + quality_change));
        exp.next_state.recent_surface_quality = std::max(0.0, std::min(1.0,
            exp.state.recent_surface_quality + quality_change * 0.8));
        
        // Progress update
        exp.next_state.total_progress = std::min(1.0, exp.state.total_progress + 0.01);
        exp.is_terminal = (exp.next_state.total_progress >= 1.0) || (risk_dist(gen) < 0.05);
        
        // Calculate reward
        RewardComponents reward_comp;
        reward_comp.adhesion_reward = exp.next_state.recent_adhesion_quality * 10.0;
        reward_comp.surface_quality_reward = exp.next_state.recent_surface_quality * 10.0;
        reward_comp.speed_reward = (exp.next_state.current_speed / 200.0) * 5.0;
        reward_comp.material_usage_reward = (2.0 - exp.next_state.current_width - exp.next_state.current_extrusion) * 2.5;
        reward_comp.dimensional_accuracy_reward = 10.0 - std::abs(exp.action.width_adjustment) * 10.0;
        
        // Risk penalties
        double total_risk = exp.next_state.overhang_risk + exp.next_state.bridging_risk + 
                           exp.next_state.warping_risk + exp.next_state.stringing_risk;
        reward_comp.failure_penalty = -total_risk * 2.0;
        
        // Constraint violations
        if (!exp.action.is_valid(exp.state)) {
            reward_comp.constraint_violation_penalty = -5.0;
        }
        
        std::vector<double> weights = {0.3, 0.25, 0.15, 0.1, 0.1, 0.1}; // Balanced weights
        exp.reward = reward_comp.get_total_reward(weights);
        
        // Add noise to reward
        std::normal_distribution<> noise_dist(0.0, 0.5);
        exp.reward += noise_dist(gen);
        exp.reward = std::max(-10.0, std::min(10.0, exp.reward)); // Clamp reward
        
        // Metadata
        exp.importance_weight = 1.0;
        exp.td_error = std::abs(exp.reward);
        exp.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        exp.episode_id = "random_" + std::to_string(i / 100); // Group by episodes
        
        experiences.push_back(exp);
    }
    
    utils::Logger::info("Successfully collected " + std::to_string(experiences.size()) + 
                       " random experiences");
    return experiences;
}

// Expert policy simulation
std::vector<Experience> simulate_expert_policy(
    const geometry::ToolPath& toolpath, const std::string& expert_policy_type) {
    
    std::vector<Experience> experiences;
    
    utils::Logger::info("Simulating expert policy: " + expert_policy_type);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> noise_dist(0.0, 0.05); // Small noise for realism
    
    for (size_t i = 0; i < toolpath.segments.size(); i++) {
        const auto& segment = toolpath.segments[i];
        
        Experience exp;
        
        // Set state based on current segment
        exp.state.current_position = segment.start;
        exp.state.target_position = segment.end;
        exp.state.current_width = segment.width;
        exp.state.current_speed = segment.speed;
        exp.state.segment_type = segment.segment_type;
        exp.state.layer_number = segment.layer_number;
        exp.state.total_progress = static_cast<double>(i) / toolpath.segments.size();
        
        // Set reasonable defaults
        exp.state.current_temperature = 210.0; // PLA default
        exp.state.current_extrusion = 1.0;
        exp.state.material_type = "PLA";
        exp.state.ambient_temperature = 22.0;
        exp.state.bed_temperature = 60.0;
        exp.state.has_active_cooling = true;
        
        // Estimate risks based on geometry
        double distance = std::sqrt(std::pow(segment.end.x - segment.start.x, 2) + 
                                   std::pow(segment.end.y - segment.start.y, 2));
        exp.state.bridging_risk = std::min(1.0, distance / 10.0); // Risk increases with distance
        exp.state.overhang_risk = (segment.segment_type == 0) ? 0.3 : 0.1; // Perimeters more risky
        exp.state.warping_risk = (exp.state.layer_number < 5) ? 0.4 : 0.1; // First layers risky
        exp.state.stringing_risk = (segment.segment_type == 2) ? 0.5 : 0.2; // Support more risky
        
        // Set quality metrics
        exp.state.recent_adhesion_quality = 0.8 + noise_dist(gen);
        exp.state.recent_surface_quality = 0.75 + noise_dist(gen);
        exp.state.recent_print_speed = segment.speed;
        
        // Expert action based on policy type
        if (expert_policy_type == "conservative") {
            // Conservative: prioritize quality over speed
            exp.action.width_adjustment = (segment.width < 0.35) ? 0.1 : 0.0; // Slightly wider if thin
            exp.action.speed_adjustment = (segment.speed > 80) ? -0.2 : 0.0; // Slower if fast
            exp.action.temperature_adjustment = (exp.state.overhang_risk > 0.5) ? -5.0 : 0.0; // Lower temp for overhangs
            exp.action.extrusion_adjustment = (exp.state.bridging_risk > 0.4) ? 0.1 : 0.0; // More extrusion for bridges
            
            // Enable features for quality
            exp.action.enable_cooling = exp.state.overhang_risk > 0.3 || exp.state.bridging_risk > 0.4;
            exp.action.slow_down_corners = segment.segment_type == 0; // Slow down perimeters
            exp.action.enable_z_hop = exp.state.stringing_risk > 0.6;
            
        } else if (expert_policy_type == "speed_optimized") {
            // Speed-focused: maintain quality while maximizing speed
            exp.action.width_adjustment = (segment.width > 0.5) ? -0.1 : 0.05; // Optimize width
            exp.action.speed_adjustment = (segment.speed < 60) ? 0.3 : 0.1; // Increase speed
            exp.action.temperature_adjustment = 5.0; // Slightly higher temp for flow
            exp.action.extrusion_adjustment = -0.05; // Slightly less extrusion for speed
            
            // Minimal special actions
            exp.action.enable_cooling = exp.state.overhang_risk > 0.7; // Only for high risk
            exp.action.slow_down_corners = false; // Don't slow down
            exp.action.enable_z_hop = exp.state.stringing_risk > 0.8; // Only for very high risk
            
        } else { // "balanced"
            // Balanced approach
            exp.action.width_adjustment = (segment.width < 0.3 || segment.width > 0.6) ? 
                                         ((0.4 - segment.width) * 0.5) : 0.0;
            exp.action.speed_adjustment = (segment.speed > 100) ? -0.1 : 
                                         (segment.speed < 30) ? 0.2 : 0.0;
            exp.action.temperature_adjustment = (exp.state.overhang_risk > 0.5) ? -3.0 : 
                                               (exp.state.bridging_risk > 0.5) ? 2.0 : 0.0;
            exp.action.extrusion_adjustment = (exp.state.bridging_risk > 0.5) ? 0.1 : 0.0;
            
            // Moderate special actions
            exp.action.enable_cooling = exp.state.overhang_risk > 0.4 || exp.state.bridging_risk > 0.5;
            exp.action.slow_down_corners = segment.segment_type == 0 && exp.state.overhang_risk > 0.3;
            exp.action.enable_z_hop = exp.state.stringing_risk > 0.7;
        }
        
        // Add small amount of noise to expert actions
        exp.action.width_adjustment += noise_dist(gen) * 0.5;
        exp.action.speed_adjustment += noise_dist(gen) * 0.5;
        exp.action.temperature_adjustment += noise_dist(gen) * 2.0;
        
        // Ensure action is valid
        exp.action.clamp_to_constraints(exp.state);
        
        // Simulate next state
        exp.next_state = exp.state;
        exp.next_state.current_width *= (1.0 + exp.action.width_adjustment);
        exp.next_state.current_speed *= (1.0 + exp.action.speed_adjustment);
        exp.next_state.current_temperature += exp.action.temperature_adjustment;
        exp.next_state.current_extrusion *= (1.0 + exp.action.extrusion_adjustment);
        
        // Apply constraints
        exp.next_state.current_width = std::max(0.2, std::min(1.0, exp.next_state.current_width));
        exp.next_state.current_speed = std::max(10.0, std::min(200.0, exp.next_state.current_speed));
        exp.next_state.current_temperature = std::max(180.0, std::min(280.0, exp.next_state.current_temperature));
        
        // Update quality (expert should achieve good results)
        double quality_improvement = 0.1;
        if (expert_policy_type == "conservative") quality_improvement = 0.15;
        if (expert_policy_type == "speed_optimized") quality_improvement = 0.05;
        
        exp.next_state.recent_adhesion_quality = std::min(1.0, 
            exp.state.recent_adhesion_quality + quality_improvement + noise_dist(gen) * 0.1);
        exp.next_state.recent_surface_quality = std::min(1.0,
            exp.state.recent_surface_quality + quality_improvement + noise_dist(gen) * 0.1);
        
        exp.next_state.total_progress = static_cast<double>(i + 1) / toolpath.segments.size();
        exp.is_terminal = (i == toolpath.segments.size() - 1);
        
        // Expert gets good rewards
        RewardComponents reward_comp;
        reward_comp.adhesion_reward = exp.next_state.recent_adhesion_quality * 10.0;
        reward_comp.surface_quality_reward = exp.next_state.recent_surface_quality * 10.0;
        reward_comp.speed_reward = (exp.next_state.current_speed / 200.0) * 5.0;
        reward_comp.material_usage_reward = std::max(0.0, 5.0 - exp.next_state.current_width - exp.next_state.current_extrusion);
        reward_comp.dimensional_accuracy_reward = 8.0; // Expert maintains good accuracy
        reward_comp.failure_penalty = 0.0; // Expert avoids failures
        reward_comp.constraint_violation_penalty = 0.0; // Expert follows constraints
        
        std::vector<double> weights = {0.3, 0.25, 0.15, 0.1, 0.1, 0.1};
        exp.reward = reward_comp.get_total_reward(weights);
        
        // Expert gets consistently good rewards with some variation
        exp.reward += noise_dist(gen) * 0.5;
        exp.reward = std::max(5.0, std::min(10.0, exp.reward)); // Expert reward range
        
        // Metadata
        exp.importance_weight = 1.5; // Expert experiences are more important
        exp.td_error = 0.1; // Low error for expert
        exp.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        exp.episode_id = expert_policy_type + "_" + std::to_string(i / 50);
        
        experiences.push_back(exp);
    }
    
    utils::Logger::info("Generated " + std::to_string(experiences.size()) + 
                       " expert experiences with policy: " + expert_policy_type);
    return experiences;
}

// Reward shaping utilities
RewardComponents calculate_shaped_rewards(
    const PrintState& state, const PrintAction& action, const geometry::PathSegment& segment) {
    
    RewardComponents rewards;
    
    // Potential-based reward shaping for better learning
    double current_potential = calculate_potential_function(state);
    
    // Quality rewards with shaping
    rewards.adhesion_reward = state.recent_adhesion_quality * 8.0 + current_potential * 0.1;
    rewards.surface_quality_reward = state.recent_surface_quality * 8.0 + current_potential * 0.1;
    
    // Dimensional accuracy with geometric considerations
    double segment_difficulty = std::sqrt(std::pow(segment.end.x - segment.start.x, 2) + 
                                         std::pow(segment.end.y - segment.start.y, 2)) / 20.0;
    rewards.dimensional_accuracy_reward = 8.0 - std::abs(action.width_adjustment) * 10.0 - segment_difficulty;
    
    // Strength considerations
    double strength_factor = (state.current_width / 0.4) * (state.current_extrusion / 1.0);
    rewards.strength_reward = std::min(10.0, strength_factor * 5.0);
    
    // Speed efficiency with quality balance
    double speed_efficiency = state.current_speed / 100.0; // Normalized to reasonable speed
    double quality_penalty = (state.current_speed > 80.0) ? (state.current_speed - 80.0) / 120.0 * 3.0 : 0.0;
    rewards.speed_reward = speed_efficiency * 6.0 - quality_penalty;
    
    // Material efficiency
    double material_usage = state.current_width * state.current_extrusion;
    rewards.material_usage_reward = std::max(0.0, 8.0 - material_usage * 4.0);
    
    // Energy efficiency (temperature and speed considerations)
    double energy_factor = ((state.current_temperature - 180.0) / 100.0 + state.current_speed / 200.0) / 2.0;
    rewards.energy_efficiency_reward = std::max(0.0, 5.0 - energy_factor * 5.0);
    
    // Risk-based penalties with shaping
    double total_risk = state.overhang_risk + state.bridging_risk + state.warping_risk + state.stringing_risk;
    rewards.failure_penalty = -total_risk * 2.5 - (total_risk > 2.0 ? (total_risk - 2.0) * 3.0 : 0.0);
    
    // Waste penalty for excessive adjustments
    double adjustment_magnitude = std::abs(action.width_adjustment) + std::abs(action.speed_adjustment) + 
                                 std::abs(action.temperature_adjustment) / 10.0;
    rewards.waste_penalty = -adjustment_magnitude * 1.5;
    
    // Constraint violation penalty
    if (!action.is_valid(state)) {
        rewards.constraint_violation_penalty = -8.0;
    }
    
    return rewards;
}

double calculate_potential_function(const PrintState& state) {
    // Potential function for reward shaping - higher for better states
    double quality_potential = (state.recent_adhesion_quality + state.recent_surface_quality) / 2.0;
    double risk_potential = 1.0 - (state.overhang_risk + state.bridging_risk + 
                                  state.warping_risk + state.stringing_risk) / 4.0;
    double progress_potential = state.total_progress;
    
    return (quality_potential + risk_potential + progress_potential) / 3.0;
}

// State space sampling and analysis
std::vector<PrintState> generate_state_samples(int num_samples, const std::string& distribution) {
    std::vector<PrintState> states;
    states.reserve(num_samples);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    
    for (int i = 0; i < num_samples; i++) {
        PrintState state;
        
        if (distribution == "uniform") {
            std::uniform_real_distribution<> pos_dist(0.0, 200.0);
            std::uniform_real_distribution<> param_dist(0.0, 1.0);
            std::uniform_int_distribution<> type_dist(0, 2);
            
            state.current_position = {pos_dist(gen), pos_dist(gen)};
            state.target_position = {pos_dist(gen), pos_dist(gen)};
            state.current_width = 0.2 + param_dist(gen) * 0.8;
            state.current_speed = 10.0 + param_dist(gen) * 190.0;
            state.current_temperature = 180.0 + param_dist(gen) * 100.0;
            state.segment_type = type_dist(gen);
            state.overhang_risk = param_dist(gen);
            state.bridging_risk = param_dist(gen);
            state.warping_risk = param_dist(gen);
            state.stringing_risk = param_dist(gen);
            
        } else if (distribution == "normal") {
            std::normal_distribution<> pos_dist(100.0, 30.0); // Centered in build area
            std::normal_distribution<> width_dist(0.4, 0.1);
            std::normal_distribution<> speed_dist(50.0, 20.0);
            std::normal_distribution<> temp_dist(210.0, 15.0);
            std::normal_distribution<> risk_dist(0.3, 0.2);
            std::uniform_int_distribution<> type_dist(0, 2);
            
            state.current_position = {std::max(0.0, std::min(200.0, pos_dist(gen))), 
                                     std::max(0.0, std::min(200.0, pos_dist(gen)))};
            state.target_position = {std::max(0.0, std::min(200.0, pos_dist(gen))),
                                    std::max(0.0, std::min(200.0, pos_dist(gen)))};
            state.current_width = std::max(0.2, std::min(1.0, width_dist(gen)));
            state.current_speed = std::max(10.0, std::min(200.0, speed_dist(gen)));
            state.current_temperature = std::max(180.0, std::min(280.0, temp_dist(gen)));
            state.segment_type = type_dist(gen);
            state.overhang_risk = std::max(0.0, std::min(1.0, risk_dist(gen)));
            state.bridging_risk = std::max(0.0, std::min(1.0, risk_dist(gen)));
            state.warping_risk = std::max(0.0, std::min(1.0, risk_dist(gen)));
            state.stringing_risk = std::max(0.0, std::min(1.0, risk_dist(gen)));
            
        } else { // "challenging" distribution
            std::uniform_real_distribution<> param_dist(0.0, 1.0);
            std::uniform_int_distribution<> type_dist(0, 2);
            
            // Bias towards more challenging scenarios
            state.current_position = {param_dist(gen) * 200.0, param_dist(gen) * 200.0};
            state.target_position = {param_dist(gen) * 200.0, param_dist(gen) * 200.0};
            
            // Bias towards extreme parameters
            double width_bias = (param_dist(gen) < 0.3) ? param_dist(gen) * 0.5 : 0.5 + param_dist(gen) * 0.5;
            state.current_width = 0.2 + width_bias * 0.8;
            
            double speed_bias = (param_dist(gen) < 0.4) ? param_dist(gen) * 0.3 : 0.7 + param_dist(gen) * 0.3;
            state.current_speed = 10.0 + speed_bias * 190.0;
            
            state.current_temperature = 180.0 + param_dist(gen) * 100.0;
            state.segment_type = type_dist(gen);
            
            // Higher risk scenarios
            state.overhang_risk = 0.3 + param_dist(gen) * 0.7; // Biased towards high risk
            state.bridging_risk = 0.2 + param_dist(gen) * 0.8;
            state.warping_risk = param_dist(gen) * 0.6;
            state.stringing_risk = param_dist(gen) * 0.8;
        }
        
        // Set common properties
        state.current_extrusion = 1.0;
        state.layer_number = i % 500;
        state.layer_progress = (i % 20) / 20.0;
        state.total_progress = static_cast<double>(i) / num_samples;
        state.material_type = (i % 3 == 0) ? "PLA" : (i % 3 == 1) ? "ABS" : "PETG";
        state.ambient_temperature = 20.0 + (i % 15);
        state.bed_temperature = 50.0 + (i % 40);
        state.has_active_cooling = (i % 2 == 0);
        
        state.recent_adhesion_quality = 0.5 + (i % 5) * 0.1;
        state.recent_surface_quality = 0.5 + (i % 5) * 0.1;
        state.recent_print_speed = state.current_speed;
        
        // Set reasonable constraints
        state.min_width = 0.2;
        state.max_width = 1.0;
        state.min_speed = 10.0;
        state.max_speed = 200.0;
        state.min_temperature = 180.0;
        state.max_temperature = 280.0;
        
        states.push_back(state);
    }
    
    return states;
}

double calculate_state_space_coverage(const std::vector<PrintState>& visited_states) {
    if (visited_states.empty()) return 0.0;
    
    // Simple grid-based coverage estimation
    const int grid_size = 10; // 10x10x10x... grid
    std::set<std::string> visited_cells;
    
    for (const auto& state : visited_states) {
        // Discretize state into grid cells
        int width_cell = static_cast<int>((state.current_width - 0.2) / 0.8 * grid_size);
        int speed_cell = static_cast<int>((state.current_speed - 10.0) / 190.0 * grid_size);
        int temp_cell = static_cast<int>((state.current_temperature - 180.0) / 100.0 * grid_size);
        int risk_cell = static_cast<int>((state.overhang_risk + state.bridging_risk + 
                                        state.warping_risk + state.stringing_risk) / 4.0 * grid_size);
        
        // Clamp to valid range
        width_cell = std::max(0, std::min(grid_size - 1, width_cell));
        speed_cell = std::max(0, std::min(grid_size - 1, speed_cell));
        temp_cell = std::max(0, std::min(grid_size - 1, temp_cell));
        risk_cell = std::max(0, std::min(grid_size - 1, risk_cell));
        
        std::string cell_key = std::to_string(width_cell) + "," + std::to_string(speed_cell) + 
                              "," + std::to_string(temp_cell) + "," + std::to_string(risk_cell);
        visited_cells.insert(cell_key);
    }
    
    double total_cells = std::pow(grid_size, 4); // 4D grid
    double coverage = static_cast<double>(visited_cells.size()) / total_cells;
    
    return std::min(1.0, coverage);
}

// Policy visualization and analysis utilities
void plot_policy_heatmap(const ReinforcementOptimizer& optimizer, const std::string& output_file) {
    // Generate data for heatmap
    const int resolution = 50;
    std::vector<std::vector<double>> action_values(resolution, std::vector<double>(resolution, 0.0));
    
    // Sample states across width and speed dimensions
    for (int i = 0; i < resolution; i++) {
        for (int j = 0; j < resolution; j++) {
            PrintState state;
            state.current_width = 0.2 + (static_cast<double>(i) / resolution) * 0.8;
            state.current_speed = 10.0 + (static_cast<double>(j) / resolution) * 190.0;
            state.current_temperature = 210.0; // Fixed
            state.overhang_risk = 0.5; // Fixed
            state.bridging_risk = 0.3;
            state.warping_risk = 0.2;
            state.stringing_risk = 0.4;
            state.segment_type = 0; // Perimeter
            
            // Get policy action
            PrintAction action = optimizer.select_action(state, false);
            
            // Use speed adjustment as the value to visualize
            action_values[i][j] = action.speed_adjustment;
        }
    }
    
    // Write to CSV file for external visualization
    std::ofstream file(output_file);
    if (file.is_open()) {
        file << "width,speed,speed_adjustment\n";
        for (int i = 0; i < resolution; i++) {
            for (int j = 0; j < resolution; j++) {
                double width = 0.2 + (static_cast<double>(i) / resolution) * 0.8;
                double speed = 10.0 + (static_cast<double>(j) / resolution) * 190.0;
                file << width << "," << speed << "," << action_values[i][j] << "\n";
            }
        }
        file.close();
        utils::Logger::info("Policy heatmap saved to: " + output_file);
    }
}

std::vector<double> analyze_action_preferences(
    const ReinforcementOptimizer& optimizer, const std::vector<PrintState>& test_states) {
    
    std::vector<double> preferences(8, 0.0); // 8 different action metrics
    
    for (const auto& state : test_states) {
        PrintAction action = optimizer.select_action(state, false);
        
        preferences[0] += action.width_adjustment; // Average width adjustment
        preferences[1] += action.speed_adjustment; // Average speed adjustment
        preferences[2] += action.temperature_adjustment; // Average temp adjustment
        preferences[3] += action.extrusion_adjustment; // Average extrusion adjustment
        preferences[4] += action.enable_cooling ? 1.0 : 0.0; // Cooling frequency
        preferences[5] += action.slow_down_corners ? 1.0 : 0.0; // Corner slowdown frequency
        preferences[6] += action.enable_z_hop ? 1.0 : 0.0; // Z-hop frequency
        preferences[7] += action.increase_retraction ? 1.0 : 0.0; // Retraction frequency
    }
    
    // Normalize by number of states
    double num_states = static_cast<double>(test_states.size());
    for (auto& pref : preferences) {
        pref /= num_states;
    }
    
    return preferences;
}

} // namespace rl_utils
} // namespace learning
} // namespace ai
} // namespace mako