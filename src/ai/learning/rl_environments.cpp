#include "reinforcement_optimizer.hpp"
#include "../../utils/logging.hpp"
#include <random>
#include <algorithm>
#include <cmath>

namespace mako {
namespace ai {
namespace learning {
namespace environments {

// Speed Optimization Environment Implementation
class SpeedOptimizationEnv::Impl {
public:
    geometry::ToolPath toolpath_;
    int current_segment_;
    double accumulated_time_;
    double baseline_time_;
    PrintState current_state_;
    
    std::random_device rd_;
    std::mt19937 gen_;
    
    Impl() : current_segment_(0), accumulated_time_(0.0), baseline_time_(0.0), gen_(rd_()) {}
};

SpeedOptimizationEnv::SpeedOptimizationEnv() : pimpl_(std::make_unique<Impl>()) {}
SpeedOptimizationEnv::~SpeedOptimizationEnv() = default;

PrintState SpeedOptimizationEnv::reset() {
    // Generate a test toolpath with varying complexity
    pimpl_->toolpath_.segments.clear();
    pimpl_->current_segment_ = 0;
    pimpl_->accumulated_time_ = 0.0;
    
    // Create synthetic toolpath segments
    std::uniform_real_distribution<> pos_dist(0.0, 200.0);
    std::uniform_real_distribution<> length_dist(1.0, 20.0);
    std::uniform_int_distribution<> type_dist(0, 2);
    
    for (int i = 0; i < 100; i++) {
        geometry::PathSegment segment;
        segment.start = {pos_dist(pimpl_->gen_), pos_dist(pimpl_->gen_)};
        segment.end = {segment.start.x + length_dist(pimpl_->gen_), 
                      segment.start.y + length_dist(pimpl_->gen_)};
        segment.segment_type = type_dist(pimpl_->gen_);
        segment.width = 0.4;
        segment.speed = 50.0; // baseline speed
        pimpl_->toolpath_.segments.push_back(segment);
    }
    
    // Calculate baseline time
    pimpl_->baseline_time_ = 0.0;
    for (const auto& seg : pimpl_->toolpath_.segments) {
        double distance = std::sqrt(std::pow(seg.end.x - seg.start.x, 2) + 
                                   std::pow(seg.end.y - seg.start.y, 2));
        pimpl_->baseline_time_ += distance / seg.speed * 60.0; // seconds
    }
    
    // Initialize state
    pimpl_->current_state_ = PrintState{};
    if (!pimpl_->toolpath_.segments.empty()) {
        pimpl_->current_state_.current_position = pimpl_->toolpath_.segments[0].start;
        pimpl_->current_state_.target_position = pimpl_->toolpath_.segments[0].end;
        pimpl_->current_state_.current_speed = 50.0;
        pimpl_->current_state_.current_width = 0.4;
        pimpl_->current_state_.segment_type = pimpl_->toolpath_.segments[0].segment_type;
    }
    
    return pimpl_->current_state_;
}

std::pair<PrintState, double> SpeedOptimizationEnv::step(const PrintAction& action) {
    if (pimpl_->current_segment_ >= static_cast<int>(pimpl_->toolpath_.segments.size())) {
        return {pimpl_->current_state_, 0.0};
    }
    
    auto& segment = pimpl_->toolpath_.segments[pimpl_->current_segment_];
    
    // Apply action to current segment
    double new_speed = pimpl_->current_state_.current_speed * (1.0 + action.speed_adjustment);
    new_speed = std::max(10.0, std::min(200.0, new_speed)); // Clamp to limits
    
    double new_width = pimpl_->current_state_.current_width * (1.0 + action.width_adjustment);
    new_width = std::max(0.2, std::min(1.0, new_width));
    
    // Calculate segment time
    double distance = std::sqrt(std::pow(segment.end.x - segment.start.x, 2) + 
                               std::pow(segment.end.y - segment.start.y, 2));
    double segment_time = distance / new_speed * 60.0; // seconds
    
    // Calculate baseline segment time
    double baseline_segment_time = distance / segment.speed * 60.0;
    
    pimpl_->accumulated_time_ += segment_time;
    
    // Calculate reward based on time savings vs quality risk
    double time_savings = (baseline_segment_time - segment_time) / baseline_segment_time;
    double quality_penalty = 0.0;
    
    // Penalty for extreme speeds
    if (new_speed > 100.0) {
        quality_penalty += (new_speed - 100.0) / 100.0 * 0.3; // Up to 30% penalty
    }
    
    // Penalty for extreme widths
    if (new_width < 0.3 || new_width > 0.7) {
        quality_penalty += 0.2;
    }
    
    // Special considerations for different segment types
    double type_modifier = 1.0;
    if (segment.segment_type == 0) { // Perimeter - quality critical
        type_modifier = 0.5;
        quality_penalty *= 2.0;
    } else if (segment.segment_type == 1) { // Infill - speed priority
        type_modifier = 1.5;
        quality_penalty *= 0.5;
    }
    
    double reward = time_savings * type_modifier - quality_penalty;
    reward = std::max(-1.0, std::min(1.0, reward)); // Clamp to [-1, 1]
    
    // Update state for next segment
    pimpl_->current_segment_++;
    if (pimpl_->current_segment_ < static_cast<int>(pimpl_->toolpath_.segments.size())) {
        pimpl_->current_state_.current_position = pimpl_->toolpath_.segments[pimpl_->current_segment_].start;
        pimpl_->current_state_.target_position = pimpl_->toolpath_.segments[pimpl_->current_segment_].end;
        pimpl_->current_state_.segment_type = pimpl_->toolpath_.segments[pimpl_->current_segment_].segment_type;
    }
    
    pimpl_->current_state_.current_speed = new_speed;
    pimpl_->current_state_.current_width = new_width;
    pimpl_->current_state_.total_progress = static_cast<double>(pimpl_->current_segment_) / 
                                           pimpl_->toolpath_.segments.size();
    
    return {pimpl_->current_state_, reward};
}

bool SpeedOptimizationEnv::is_done() const {
    return pimpl_->current_segment_ >= static_cast<int>(pimpl_->toolpath_.segments.size());
}

// Quality Optimization Environment Implementation
class QualityOptimizationEnv::Impl {
public:
    std::vector<neural::PathFeature> features_;
    double surface_quality_;
    double adhesion_score_;
    int current_step_;
    PrintState current_state_;
    
    std::random_device rd_;
    std::mt19937 gen_;
    
    Impl() : surface_quality_(0.0), adhesion_score_(0.0), current_step_(0), gen_(rd_()) {}
};

QualityOptimizationEnv::QualityOptimizationEnv() : pimpl_(std::make_unique<Impl>()) {}
QualityOptimizationEnv::~QualityOptimizationEnv() = default;

PrintState QualityOptimizationEnv::reset() {
    // Generate challenging quality scenarios
    pimpl_->features_.clear();
    pimpl_->current_step_ = 0;
    pimpl_->surface_quality_ = 0.5; // Start neutral
    pimpl_->adhesion_score_ = 0.5;
    
    std::uniform_real_distribution<> risk_dist(0.0, 1.0);
    std::uniform_real_distribution<> temp_dist(200.0, 250.0);
    
    // Create challenging features
    for (int i = 0; i < 50; i++) {
        neural::PathFeature feature;
        feature.overhang_angle = risk_dist(pimpl_->gen_) * 90.0; // 0-90 degrees
        feature.bridging_distance = risk_dist(pimpl_->gen_) * 20.0; // 0-20mm
        feature.layer_height = 0.1 + risk_dist(pimpl_->gen_) * 0.2; // 0.1-0.3mm
        feature.ambient_temperature = 20.0 + risk_dist(pimpl_->gen_) * 15.0; // 20-35°C
        pimpl_->features_.push_back(feature);
    }
    
    // Initialize state with first feature
    pimpl_->current_state_ = PrintState{};
    if (!pimpl_->features_.empty()) {
        auto& feat = pimpl_->features_[0];
        pimpl_->current_state_.overhang_risk = std::min(1.0, feat.overhang_angle / 45.0);
        pimpl_->current_state_.bridging_risk = std::min(1.0, feat.bridging_distance / 10.0);
        pimpl_->current_state_.current_temperature = temp_dist(pimpl_->gen_);
        pimpl_->current_state_.ambient_temperature = feat.ambient_temperature;
        pimpl_->current_state_.recent_surface_quality = pimpl_->surface_quality_;
        pimpl_->current_state_.recent_adhesion_quality = pimpl_->adhesion_score_;
    }
    
    return pimpl_->current_state_;
}

std::pair<PrintState, double> QualityOptimizationEnv::step(const PrintAction& action) {
    if (pimpl_->current_step_ >= static_cast<int>(pimpl_->features_.size())) {
        return {pimpl_->current_state_, 0.0};
    }
    
    auto& feature = pimpl_->features_[pimpl_->current_step_];
    
    // Apply action
    double new_temp = pimpl_->current_state_.current_temperature + action.temperature_adjustment;
    new_temp = std::max(180.0, std::min(280.0, new_temp));
    
    double new_speed = pimpl_->current_state_.current_speed * (1.0 + action.speed_adjustment);
    new_speed = std::max(10.0, std::min(100.0, new_speed)); // Lower max for quality
    
    double new_width = pimpl_->current_state_.current_width * (1.0 + action.width_adjustment);
    new_width = std::max(0.3, std::min(0.8, new_width)); // Narrower range for quality
    
    // Calculate quality impacts
    double surface_improvement = 0.0;
    double adhesion_improvement = 0.0;
    
    // Temperature effects
    double optimal_temp = 210.0; // PLA optimal
    double temp_deviation = std::abs(new_temp - optimal_temp) / optimal_temp;
    surface_improvement += (1.0 - temp_deviation) * 0.3;
    adhesion_improvement += (1.0 - temp_deviation) * 0.2;
    
    // Speed effects (slower = better quality)
    double speed_quality_factor = std::max(0.0, (80.0 - new_speed) / 80.0);
    surface_improvement += speed_quality_factor * 0.4;
    
    // Width effects for current conditions
    double width_quality_factor = 1.0 - std::abs(new_width - 0.4) / 0.4;
    surface_improvement += width_quality_factor * 0.2;
    adhesion_improvement += width_quality_factor * 0.3;
    
    // Risk-specific adjustments
    if (pimpl_->current_state_.overhang_risk > 0.5) {
        // High overhang risk - cooling helps
        if (action.enable_cooling) {
            surface_improvement += 0.3;
        }
        // Slower speeds help overhangs
        if (new_speed < 30.0) {
            surface_improvement += 0.2;
        }
    }
    
    if (pimpl_->current_state_.bridging_risk > 0.5) {
        // Bridging benefits from higher speed and cooling
        if (action.enable_cooling && new_speed > 40.0) {
            surface_improvement += 0.25;
        }
    }
    
    // Update quality scores
    pimpl_->surface_quality_ = std::max(0.0, std::min(1.0, 
        pimpl_->surface_quality_ + surface_improvement * 0.1 - 0.02)); // Natural degradation
    
    pimpl_->adhesion_score_ = std::max(0.0, std::min(1.0,
        pimpl_->adhesion_score_ + adhesion_improvement * 0.1 - 0.02));
    
    // Calculate reward
    double quality_reward = (pimpl_->surface_quality_ + pimpl_->adhesion_score_) / 2.0;
    double time_penalty = (new_speed < 20.0) ? (20.0 - new_speed) / 20.0 * 0.3 : 0.0;
    double reward = quality_reward - time_penalty;
    
    // Update state
    pimpl_->current_step_++;
    if (pimpl_->current_step_ < static_cast<int>(pimpl_->features_.size())) {
        auto& next_feat = pimpl_->features_[pimpl_->current_step_];
        pimpl_->current_state_.overhang_risk = std::min(1.0, next_feat.overhang_angle / 45.0);
        pimpl_->current_state_.bridging_risk = std::min(1.0, next_feat.bridging_distance / 10.0);
        pimpl_->current_state_.ambient_temperature = next_feat.ambient_temperature;
    }
    
    pimpl_->current_state_.current_temperature = new_temp;
    pimpl_->current_state_.current_speed = new_speed;
    pimpl_->current_state_.current_width = new_width;
    pimpl_->current_state_.recent_surface_quality = pimpl_->surface_quality_;
    pimpl_->current_state_.recent_adhesion_quality = pimpl_->adhesion_score_;
    pimpl_->current_state_.total_progress = static_cast<double>(pimpl_->current_step_) / 
                                           pimpl_->features_.size();
    
    return {pimpl_->current_state_, reward};
}

bool QualityOptimizationEnv::is_done() const {
    return pimpl_->current_step_ >= static_cast<int>(pimpl_->features_.size());
}

// Multi-objective Environment Implementation
class MultiObjectiveEnv::Impl {
public:
    std::vector<double> weights_;
    RewardComponents current_rewards_;
    PrintState current_state_;
    int current_step_;
    int max_steps_;
    
    // Tracking different objectives
    double total_time_;
    double total_quality_;
    double total_material_;
    double total_energy_;
    
    std::random_device rd_;
    std::mt19937 gen_;
    
    Impl(const std::vector<double>& weights) 
        : weights_(weights), current_step_(0), max_steps_(200),
          total_time_(0.0), total_quality_(0.0), total_material_(0.0), total_energy_(0.0),
          gen_(rd_()) {}
};

MultiObjectiveEnv::MultiObjectiveEnv(const std::vector<double>& weights) 
    : pimpl_(std::make_unique<Impl>(weights)) {}

MultiObjectiveEnv::~MultiObjectiveEnv() = default;

PrintState MultiObjectiveEnv::reset() {
    pimpl_->current_step_ = 0;
    pimpl_->total_time_ = 0.0;
    pimpl_->total_quality_ = 0.0;
    pimpl_->total_material_ = 0.0;
    pimpl_->total_energy_ = 0.0;
    
    // Initialize challenging multi-objective scenario
    pimpl_->current_state_ = PrintState{};
    
    std::uniform_real_distribution<> risk_dist(0.0, 1.0);
    std::uniform_real_distribution<> param_dist(0.2, 0.8);
    
    pimpl_->current_state_.current_width = 0.4;
    pimpl_->current_state_.current_speed = 50.0;
    pimpl_->current_state_.current_temperature = 210.0;
    pimpl_->current_state_.current_extrusion = 1.0;
    
    // Random challenging conditions
    pimpl_->current_state_.overhang_risk = risk_dist(pimpl_->gen_);
    pimpl_->current_state_.bridging_risk = risk_dist(pimpl_->gen_);
    pimpl_->current_state_.warping_risk = risk_dist(pimpl_->gen_);
    pimpl_->current_state_.stringing_risk = risk_dist(pimpl_->gen_);
    
    pimpl_->current_state_.segment_type = static_cast<int>(risk_dist(pimpl_->gen_) * 3);
    pimpl_->current_state_.layer_number = 0;
    pimpl_->current_state_.total_progress = 0.0;
    
    return pimpl_->current_state_;
}

std::pair<PrintState, double> MultiObjectiveEnv::step(const PrintAction& action) {
    if (pimpl_->current_step_ >= pimpl_->max_steps_) {
        return {pimpl_->current_state_, 0.0};
    }
    
    // Apply actions with constraints
    double new_width = std::max(0.2, std::min(1.0, 
        pimpl_->current_state_.current_width * (1.0 + action.width_adjustment)));
    double new_speed = std::max(10.0, std::min(200.0,
        pimpl_->current_state_.current_speed * (1.0 + action.speed_adjustment)));
    double new_temp = std::max(180.0, std::min(280.0,
        pimpl_->current_state_.current_temperature + action.temperature_adjustment));
    double new_extrusion = std::max(0.5, std::min(1.5,
        pimpl_->current_state_.current_extrusion * (1.0 + action.extrusion_adjustment)));
    
    // Calculate multi-objective rewards
    RewardComponents rewards;
    
    // Quality objectives
    double base_quality = 0.7;
    
    // Temperature quality impact
    double temp_optimal = 210.0;
    double temp_quality = 1.0 - std::abs(new_temp - temp_optimal) / temp_optimal;
    rewards.surface_quality_reward = base_quality + temp_quality * 0.3;
    
    // Speed vs quality tradeoff
    double speed_quality_factor = std::max(0.0, (100.0 - new_speed) / 100.0);
    rewards.adhesion_reward = base_quality + speed_quality_factor * 0.3;
    
    // Dimensional accuracy
    double width_accuracy = 1.0 - std::abs(new_width - 0.4) / 0.4;
    rewards.dimensional_accuracy_reward = width_accuracy;
    
    // Structural strength (affected by extrusion and width)
    double extrusion_factor = std::min(1.0, new_extrusion);
    double width_factor = std::min(1.0, new_width / 0.4);
    rewards.strength_reward = (extrusion_factor + width_factor) / 2.0;
    
    // Efficiency objectives
    rewards.speed_reward = new_speed / 200.0; // Normalized speed reward
    
    // Material efficiency
    double material_usage = new_width * new_extrusion;
    rewards.material_usage_reward = std::max(0.0, 1.0 - material_usage / 1.0);
    
    // Energy efficiency (lower temp and speed = less energy)
    double energy_usage = (new_temp - 180.0) / 100.0 + new_speed / 200.0;
    rewards.energy_efficiency_reward = std::max(0.0, 1.0 - energy_usage / 2.0);
    
    // Risk penalties
    double total_risk = pimpl_->current_state_.overhang_risk + 
                       pimpl_->current_state_.bridging_risk +
                       pimpl_->current_state_.warping_risk + 
                       pimpl_->current_state_.stringing_risk;
    
    // Risk mitigation bonuses
    if (total_risk > 2.0) { // High risk scenario
        if (action.enable_cooling && new_speed < 50.0) {
            rewards.adhesion_reward += 0.2;
            rewards.surface_quality_reward += 0.1;
        }
        if (action.slow_down_corners && pimpl_->current_state_.segment_type == 0) {
            rewards.dimensional_accuracy_reward += 0.15;
        }
        if (action.enable_z_hop && pimpl_->current_state_.stringing_risk > 0.7) {
            rewards.surface_quality_reward += 0.1;
        }
    }
    
    rewards.failure_penalty = -total_risk * 0.1;
    
    // Constraint violations
    if (new_width < 0.25 || new_width > 0.8 || 
        new_speed < 15.0 || new_speed > 150.0 ||
        new_temp < 190.0 || new_temp > 260.0) {
        rewards.constraint_violation_penalty = -0.5;
    }
    
    // Store rewards for analysis
    pimpl_->current_rewards_ = rewards;
    
    // Update tracking
    pimpl_->total_time_ += 1.0 / new_speed; // Simplified time calculation
    pimpl_->total_quality_ += (rewards.surface_quality_reward + rewards.adhesion_reward) / 2.0;
    pimpl_->total_material_ += material_usage;
    pimpl_->total_energy_ += energy_usage;
    
    // Update state
    pimpl_->current_state_.current_width = new_width;
    pimpl_->current_state_.current_speed = new_speed;
    pimpl_->current_state_.current_temperature = new_temp;
    pimpl_->current_state_.current_extrusion = new_extrusion;
    
    pimpl_->current_state_.recent_surface_quality = rewards.surface_quality_reward;
    pimpl_->current_state_.recent_adhesion_quality = rewards.adhesion_reward;
    pimpl_->current_state_.recent_print_speed = new_speed;
    
    // Update progress and risks for next step
    pimpl_->current_step_++;
    pimpl_->current_state_.total_progress = static_cast<double>(pimpl_->current_step_) / pimpl_->max_steps_;
    
    // Evolve risks (simplified)
    std::uniform_real_distribution<> risk_change(-0.1, 0.1);
    pimpl_->current_state_.overhang_risk = std::max(0.0, std::min(1.0,
        pimpl_->current_state_.overhang_risk + risk_change(pimpl_->gen_)));
    pimpl_->current_state_.bridging_risk = std::max(0.0, std::min(1.0,
        pimpl_->current_state_.bridging_risk + risk_change(pimpl_->gen_)));
    
    // Calculate total weighted reward
    double total_reward = rewards.get_total_reward(pimpl_->weights_);
    
    return {pimpl_->current_state_, total_reward};
}

bool MultiObjectiveEnv::is_done() const {
    return pimpl_->current_step_ >= pimpl_->max_steps_;
}

RewardComponents MultiObjectiveEnv::get_detailed_reward() const {
    return pimpl_->current_rewards_;
}

} // namespace environments
} // namespace learning
} // namespace ai
} // namespace mako