/**
 * @file real_time_adaptation_system.cpp
 * @brief Implementation of Real-time Adaptation System for AI Toolpath Optimization
 */

#include "real_time_adaptation_system.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <chrono>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace ai {

RealTimeAdaptationSystem::RealTimeAdaptationSystem(const RealTimeAdaptationParams& adaptation_params)
    : params_(adaptation_params), is_running_(false) {

    utils::Logger::instance().info("⚡ Real-time Adaptation System initialized with mode: " +
                                  std::to_string(static_cast<int>(adaptation_params.adaptation_mode)));

    // Reserve memory for monitoring history
    monitoring_history_.reserve(params_.history_window);
}

RealTimeAdaptationSystem::~RealTimeAdaptationSystem() {
    stop_adaptation();
    utils::Logger::instance().info("⚡ Real-time Adaptation System shutdown complete");
}

bool RealTimeAdaptationSystem::initialize(std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
                                          std::shared_ptr<SmartCornerOptimizer> corner_optimizer) {

    if (!ai_optimizer || !corner_optimizer) {
        utils::Logger::instance().error("🚫 Invalid optimizer references provided");
        return false;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    ai_optimizer_ = ai_optimizer;
    corner_optimizer_ = corner_optimizer;

    // Initialize current data with reasonable defaults
    current_data_.current_quality_score = 0.8;
    current_data_.average_quality_score = 0.8;
    current_data_.current_print_speed = 60.0;
    current_data_.target_print_speed = 60.0;
    current_data_.stability_score = 1.0;
    current_data_.adaptation_active = false;
    current_data_.adaptation_confidence = 0.8;

    stats_.session_start = std::chrono::system_clock::now();
    stats_.model_accuracy = 0.8;
    stats_.prediction_confidence = 0.8;

    is_initialized_ = true;

    auto end_time = std::chrono::high_resolution_clock::now();
    double initialization_time = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("✅ Real-time Adaptation System initialized successfully (" +
                                  std::to_string(initialization_time * 1000) + "ms)");

    return true;
}

bool RealTimeAdaptationSystem::start_adaptation() {
    if (!is_initialized_) {
        utils::Logger::instance().error("🚫 System not initialized");
        return false;
    }

    if (is_running_) {
        utils::Logger::instance().warning("⚠️ Adaptation already running");
        return true;
    }

    utils::Logger::instance().info("🚀 Starting real-time adaptation system");

    is_running_ = true;
    current_data_.adaptation_active = true;

    // Start adaptation threads
    adaptation_thread_ = std::make_unique<std::thread>(&RealTimeAdaptationSystem::adaptation_loop, this);
    monitoring_thread_ = std::make_unique<std::thread>(&RealTimeAdaptationSystem::monitoring_loop, this);
    analysis_thread_ = std::make_unique<std::thread>(&RealTimeAdaptationSystem::analysis_loop, this);

    utils::Logger::instance().info("✅ Real-time adaptation system started successfully");
    return true;
}

void RealTimeAdaptationSystem::stop_adaptation() {
    if (!is_running_) {
        return;
    }

    utils::Logger::instance().info("🛑 Stopping real-time adaptation system");

    is_running_ = false;
    current_data_.adaptation_active = false;

    // Signal threads to stop
    data_condition_.notify_all();

    // Wait for threads to finish
    if (adaptation_thread_ && adaptation_thread_->joinable()) {
        adaptation_thread_->join();
    }
    if (monitoring_thread_ && monitoring_thread_->joinable()) {
        monitoring_thread_->join();
    }
    if (analysis_thread_ && analysis_thread_->joinable()) {
        analysis_thread_->join();
    }

    utils::Logger::instance().info("✅ Real-time adaptation system stopped");
}

bool RealTimeAdaptationSystem::is_adapting() const {
    return is_running_;
}

void RealTimeAdaptationSystem::update_monitoring_data(const RealTimeMonitoringData& monitoring_data) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    // Update current data
    current_data_ = monitoring_data;
    current_data_.last_update = std::chrono::system_clock::now();

    // Add to monitoring history
    monitoring_history_.push_back(current_data_);

    // Limit history size
    if (monitoring_history_.size() > params_.history_window) {
        monitoring_history_.erase(monitoring_history_.begin());
    }

    // Notify waiting threads
    data_condition_.notify_one();
}

void RealTimeAdaptationSystem::process_defect_detection(const std::string& defect_type, double severity,
                                                        const geometry::Point2D& location) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    // Add defect to current data
    current_data_.detected_defects.push_back(defect_type);
    current_data_.defect_severities.push_back(severity);

    // Update overall defect risk
    if (!current_data_.defect_severities.empty()) {
        current_data_.overall_defect_risk = *std::max_element(current_data_.defect_severities.begin(),
                                                             current_data_.defect_severities.end());
    }

    // Trigger immediate analysis for severe defects
    if (severity > 0.7 && params_.defect_sensitivity > 0.5) {
        data_condition_.notify_one();
    }

    utils::Logger::instance().warning("⚠️ Defect detected: " + defect_type + " (severity: " +
                                      std::to_string(severity) + ") at location (" +
                                      std::to_string(location.x) + ", " + std::to_string(location.y) + ")");
}

void RealTimeAdaptationSystem::adaptation_loop() {
    utils::Logger::instance().info("🔄 Adaptation loop started");

    while (is_running_) {
        auto next_adaptation = std::chrono::system_clock::now() + params_.adaptation_interval;

        // Wait for next adaptation cycle or data condition
        {
            std::unique_lock<std::mutex> lock(data_mutex_);
            data_condition_.wait_until(lock, next_adaptation, [this] { return !is_running_; });
        }

        if (!is_running_) break;

        auto start_time = std::chrono::high_resolution_clock::now();

        // Analyze current situation and decide on adaptations
        std::vector<AdaptationAction> actions = analyze_and_decide_adaptations();

        // Apply adaptations
        {
            std::lock_guard<std::mutex> lock(action_mutex_);
            current_actions_ = actions;
        }

        // Execute adaptations
        for (const auto& action : actions) {
            if (action.requires_immediate_action) {
                execute_adaptation_action(action);
            } else {
                // Schedule normal adaptations
                schedule_adaptation_action(action);
            }
        }

        // Update statistics
        stats_.total_adaptations_made += actions.size();
        if (!actions.empty()) {
            stats_.last_adaptation = std::chrono::system_clock::now();
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        stats_.adaptation_latency = std::chrono::duration<double, std::milli>(end_time - start_time).count();

        // Sleep until next adaptation cycle
        std::this_thread::sleep_until(next_adaptation);
    }

    utils::Logger::instance().info("🔄 Adaptation loop stopped");
}

void RealTimeAdaptationSystem::monitoring_loop() {
    utils::Logger::instance().info("📊 Monitoring loop started");

    while (is_running_) {
        auto next_monitoring = std::chrono::system_clock::now() + params_.monitoring_interval;

        // Perform monitoring tasks
        {
            std::lock_guard<std::mutex> lock(data_mutex_);

            // Update calculated metrics
            current_data_.average_quality_score = calculate_quality_trend();
            current_data_.overall_defect_risk = calculate_defect_risk_score();

            // Check for emergency situations
            if (is_emergency_situation()) {
                handle_emergency_situation();
            }
        }

        // Sleep until next monitoring cycle
        std::this_thread::sleep_until(next_monitoring);
    }

    utils::Logger::instance().info("📊 Monitoring loop stopped");
}

void RealTimeAdaptationSystem::analysis_loop() {
    utils::Logger::instance().info("🧠 Analysis loop started");

    while (is_running_) {
        auto next_analysis = std::chrono::system_clock::now() + params_.analysis_interval;

        // Perform analysis tasks
        if (params_.enable_online_learning && monitoring_history_.size() > 10) {
            learn_from_pattern(monitoring_history_);
        }

        if (params_.enable_predictive_adaptation) {
            // Update predictions
            std::lock_guard<std::mutex> lock(data_mutex_);
            current_data_.predicted_quality_score = predict_next_layer_quality();
            current_data_.target_print_speed = predict_optimal_speed();
        }

        // Sleep until next analysis cycle
        std::this_thread::sleep_until(next_analysis);
    }

    utils::Logger::instance().info("🧠 Analysis loop stopped");
}

std::vector<AdaptationAction> RealTimeAdaptationSystem::analyze_and_decide_adaptations() {
    std::vector<AdaptationAction> actions;
    std::lock_guard<std::mutex> lock(data_mutex_);

    // Check if adaptation is enabled
    if (!params_.enable_automatic_adaptation) {
        return actions;
    }

    // Quality-based adaptations
    if (current_data_.current_quality_score < params_.min_quality_threshold) {
        actions.push_back(create_quality_correction_adaptation());
    }

    // Speed optimization adaptations
    if (params_.adaptation_mode == AdaptationMode::AGGRESSIVE ||
        params_.adaptation_mode == AdaptationMode::ULTIMATE) {
        actions.push_back(create_speed_adaptation());
    }

    // Defect-based adaptations
    if (current_data_.overall_defect_risk > 0.5) {
        if (current_data_.overall_defect_risk > 0.8) {
            actions.push_back(AdaptationAction(
                AdaptationAction::Type::EMERGENCY_STOP,
                0.0, 0.9, "High defect risk detected - emergency stop required"));
        } else {
            actions.push_back(create_flow_rate_adaptation());
            actions.push_back(create_temperature_adaptation());
        }
    }

    // Predictive adaptations
    if (params_.enable_predictive_adaptation) {
        double predicted_quality = predict_next_layer_quality();
        if (predicted_quality < params_.min_quality_threshold) {
            actions.push_back(create_cooling_adaptation());
        }
    }

    // Filter and validate actions
    actions.erase(std::remove_if(actions.begin(), actions.end(),
                               [this](const AdaptationAction& action) {
                                   return !validate_adaptation_action(action);
                               }), actions.end());

    // Apply safety limits
    for (auto& action : actions) {
        apply_safety_limits(action);
    }

    return actions;
}

AdaptationAction RealTimeAdaptationSystem::create_speed_adaptation() {
    double current_speed = current_data_.current_print_speed;
    double target_speed = predict_optimal_speed();

    // Calculate speed adjustment based on mode
    double speed_factor = 1.0;
    switch (params_.adaptation_mode) {
        case AdaptationMode::CONSERVATIVE:
            speed_factor = 1.05;  // 5% increase
            break;
        case AdaptationMode::BALANCED:
            speed_factor = 1.1;   // 10% increase
            break;
        case AdaptationMode::AGGRESSIVE:
            speed_factor = 1.2;   // 20% increase
            break;
        case AdaptationMode::ULTIMATE:
            speed_factor = 1.3;   // 30% increase
            break;
        default:
            speed_factor = 1.0;
            break;
    }

    // Apply quality-based adjustment
    double quality_adjustment = current_data_.current_quality_score * params_.quality_sensitivity;
    speed_factor = 1.0 + (speed_factor - 1.0) * quality_adjustment;

    double new_speed = current_speed * speed_factor;
    new_speed = std::clamp(new_speed, 20.0, 200.0); // Safe speed limits

    double confidence = calculate_adaptation_confidence(
        AdaptationAction(AdaptationAction::Type::SPEED_ADJUSTMENT, new_speed, 0.8, "Speed optimization"));

    return AdaptationAction(AdaptationAction::Type::SPEED_ADJUSTMENT, new_speed, confidence,
                           "Speed optimization based on current quality and predicted performance");
}

AdaptationAction RealTimeAdaptationSystem::create_temperature_adaptation() {
    double current_temp = current_data_.nozzle_temperature;
    double target_temp = current_temp;

    // Adjust temperature based on defects and quality
    if (current_data_.overall_defect_risk > 0.6) {
        // Increase temperature to improve flow
        target_temp += 5.0;
    } else if (current_data_.current_quality_score > 0.9 && current_data_.overall_defect_risk < 0.2) {
        // Can reduce temperature for efficiency
        target_temp -= 3.0;
    }

    target_temp = std::clamp(target_temp, 180.0, 280.0); // Safe temperature limits

    double confidence = std::min(0.9, current_data_.adaptation_confidence);

    return AdaptationAction(AdaptationAction::Type::TEMPERATURE_ADJUSTMENT, target_temp, confidence,
                           "Temperature adjustment based on defect risk and quality metrics");
}

AdaptationAction RealTimeAdaptationSystem::create_flow_rate_adaptation() {
    double current_flow = current_data_.material_flow_rate;
    double target_flow = current_flow;

    // Adjust flow rate based on quality and defects
    if (current_data_.current_quality_score < 0.7) {
        // Reduce flow rate to prevent overextrusion
        target_flow *= 0.95;
    } else if (current_data_.current_quality_score > 0.9 && current_data_.overall_defect_risk < 0.3) {
        // Can increase flow rate for efficiency
        target_flow *= 1.02;
    }

    target_flow = std::clamp(target_flow, 80.0, 120.0); // Safe flow limits

    double confidence = std::min(0.8, current_data_.adaptation_confidence);

    return AdaptationAction(AdaptationAction::Type::FLOW_RATE_ADJUSTMENT, target_flow, confidence,
                           "Flow rate adjustment based on quality metrics");
}

AdaptationAction RealTimeAdaptationSystem::create_cooling_adaptation() {
    // For cooling adaptation, we'd return a fan speed percentage
    double fan_speed = 100.0; // Default full cooling

    // Adjust cooling based on predicted quality and layer height
    if (current_data_.predicted_quality_score > 0.8) {
        fan_speed = 80.0; // Reduce cooling if quality is good
    } else if (current_data_.predicted_quality_score < 0.6) {
        fan_speed = 100.0; // Maximum cooling for poor quality prediction
    }

    double confidence = std::min(0.7, current_data_.adaptation_confidence);

    return AdaptationAction(AdaptationAction::Type::COOLING_ADJUSTMENT, fan_speed, confidence,
                           "Cooling adjustment based on predicted quality");
}

AdaptationAction RealTimeAdaptationSystem::create_quality_correction_adaptation() {
    // Create a comprehensive quality correction action
    double quality_deficit = params_.min_quality_threshold - current_data_.current_quality_score;

    // Speed reduction for quality
    double speed_factor = std::max(0.5, 1.0 - quality_deficit * 0.5);
    double new_speed = current_data_.current_print_speed * speed_factor;

    double confidence = std::min(0.95, current_data_.adaptation_confidence + quality_deficit);

    AdaptationAction action(AdaptationAction::Type::QUALITY_CORRECTION, new_speed, confidence,
                           "Quality correction: " + std::to_string(quality_deficit) + " quality deficit");
    action.requires_immediate_action = quality_deficit > 0.3;

    return action;
}

double RealTimeAdaptationSystem::predict_next_layer_quality() {
    if (monitoring_history_.size() < 3) {
        return current_data_.current_quality_score;
    }

    // Simple linear prediction based on recent quality trend
    double recent_sum = 0.0;
    int count = 0;

    for (size_t i = std::max(size_t(0), monitoring_history_.size() - 5); i < monitoring_history_.size(); ++i) {
        recent_sum += monitoring_history_[i].current_quality_score;
        count++;
    }

    double recent_average = recent_sum / count;
    double quality_trend = recent_average - current_data_.current_quality_score;

    // Predict next layer quality
    double predicted_quality = current_data_.current_quality_score + quality_trend * 0.5;
    predicted_quality = std::clamp(predicted_quality, 0.1, 1.0);

    return predicted_quality;
}

double RealTimeAdaptationSystem::predict_optimal_speed() {
    double base_speed = current_data_.current_print_speed;
    double quality_factor = current_data_.current_quality_score * params_.quality_sensitivity;
    double defect_factor = (1.0 - current_data_.overall_defect_risk) * params_.defect_sensitivity;

    double optimal_speed = base_speed * (0.5 + quality_factor * 0.3 + defect_factor * 0.2);

    // Apply mode-specific adjustments
    switch (params_.adaptation_mode) {
        case AdaptationMode::CONSERVATIVE:
            optimal_speed *= 0.9;
            break;
        case AdaptationMode::BALANCED:
            optimal_speed *= 1.0;
            break;
        case AdaptationMode::AGGRESSIVE:
            optimal_speed *= 1.2;
            break;
        case AdaptationMode::ULTIMATE:
            optimal_speed *= 1.4;
            break;
        default:
            break;
    }

    return std::clamp(optimal_speed, 20.0, 200.0);
}

std::vector<std::string> RealTimeAdaptationSystem::predict_potential_defects() {
    std::vector<std::string> predicted_defects;

    // Simple defect prediction based on current metrics
    if (current_data_.overall_defect_risk > 0.6) {
        predicted_defects.push_back("overextrusion");
    }
    if (current_data_.vibration_level > 0.5) {
        predicted_defects.push_back("vibration_artifacts");
    }
    if (current_data_.nozzle_temperature < 200.0) {
        predicted_defects.push_back("underextrusion");
    }

    return predicted_defects;
}

double RealTimeAdaptationSystem::calculate_quality_trend() {
    if (monitoring_history_.size() < 2) {
        return current_data_.current_quality_score;
    }

    // Calculate weighted average of recent quality scores
    double weighted_sum = 0.0;
    double weight_sum = 0.0;

    for (size_t i = 0; i < monitoring_history_.size(); ++i) {
        double weight = std::pow(0.9, monitoring_history_.size() - i - 1); // Exponential weighting
        weighted_sum += monitoring_history_[i].current_quality_score * weight;
        weight_sum += weight;
    }

    return weight_sum > 0 ? weighted_sum / weight_sum : current_data_.current_quality_score;
}

double RealTimeAdaptationSystem::calculate_defect_risk_score() {
    if (current_data_.defect_severities.empty()) {
        return 0.0;
    }

    // Calculate weighted defect risk
    double max_severity = *std::max_element(current_data_.defect_severities.begin(),
                                           current_data_.defect_severities.end());
    double avg_severity = std::accumulate(current_data_.defect_severities.begin(),
                                         current_data_.defect_severities.end(), 0.0) /
                         current_data_.defect_severities.size();

    return max_severity * 0.7 + avg_severity * 0.3;
}

bool RealTimeAdaptationSystem::is_emergency_situation() {
    return (current_data_.current_quality_score < params_.emergency_quality_threshold) ||
           (current_data_.overall_defect_risk > 0.9) ||
           (current_data_.stability_score < 0.3);
}

void RealTimeAdaptationSystem::handle_emergency_situation() {
    if (!params_.enable_emergency_stop) {
        return;
    }

    AdaptationAction emergency_action(AdaptationAction::Type::EMERGENCY_STOP, 0.0, 1.0,
                                     "Emergency situation detected - immediate stop required");
    emergency_action.requires_immediate_action = true;

    execute_adaptation_action(emergency_action);

    if (emergency_callback_) {
        emergency_callback_("Emergency stop triggered due to critical quality or safety issues");
    }

    stats_.emergency_stops_triggered++;

    utils::Logger::instance().error("🚨 EMERGENCY STOP TRIGGERED - Quality: " +
                                   std::to_string(current_data_.current_quality_score) +
                                   ", Defect Risk: " + std::to_string(current_data_.overall_defect_risk));
}

void RealTimeAdaptationSystem::execute_adaptation_action(const AdaptationAction& action) {
    log_adaptation_action(action);

    // Execute the adaptation based on type
    switch (action.action_type) {
        case AdaptationAction::Type::SPEED_ADJUSTMENT:
            current_data_.current_print_speed = action.parameter_value;
            current_data_.target_print_speed = action.parameter_value;
            break;
        case AdaptationAction::Type::TEMPERATURE_ADJUSTMENT:
            current_data_.nozzle_temperature = action.parameter_value;
            break;
        case AdaptationAction::Type::FLOW_RATE_ADJUSTMENT:
            current_data_.material_flow_rate = action.parameter_value;
            break;
        case AdaptationAction::Type::COOLING_ADJUSTMENT:
            // Fan speed adjustment would be handled by printer controller
            break;
        case AdaptationAction::Type::QUALITY_CORRECTION:
            current_data_.current_print_speed = action.parameter_value;
            break;
        case AdaptationAction::Type::EMERGENCY_STOP:
            current_data_.adaptation_active = false;
            is_running_ = false;
            break;
        default:
            break;
    }

    // Notify callback if set
    if (action_callback_) {
        action_callback_(action);
    }

    // Add to adaptation history
    current_data_.adaptation_history.push_back(action.reason);
}

void RealTimeAdaptationSystem::schedule_adaptation_action(const AdaptationAction& action) {
    // For non-emergency actions, we could implement a scheduling system
    // For now, just execute them directly
    execute_adaptation_action(action);
}

bool RealTimeAdaptationSystem::validate_adaptation_action(const AdaptationAction& action) {
    // Validate action based on parameter limits and system state
    switch (action.action_type) {
        case AdaptationAction::Type::SPEED_ADJUSTMENT:
            return is_parameter_safe(action.parameter_value, current_data_.current_print_speed,
                                    params_.max_speed_adjustment * current_data_.current_print_speed);
        case AdaptationAction::Type::TEMPERATURE_ADJUSTMENT:
            return is_parameter_safe(action.parameter_value, current_data_.nozzle_temperature,
                                    params_.max_temperature_adjustment);
        case AdaptationAction::Type::FLOW_RATE_ADJUSTMENT:
            return is_parameter_safe(action.parameter_value, current_data_.material_flow_rate,
                                    params_.max_flow_adjustment * 100.0);
        case AdaptationAction::Type::EMERGENCY_STOP:
            return params_.enable_emergency_stop;
        default:
            return true;
    }
}

bool RealTimeAdaptationSystem::is_parameter_safe(double new_value, double current_value, double max_change) {
    return std::abs(new_value - current_value) <= max_change;
}

void RealTimeAdaptationSystem::apply_safety_limits(AdaptationAction& action) {
    // Apply additional safety constraints based on adaptation mode
    switch (params_.adaptation_mode) {
        case AdaptationMode::CONSERVATIVE:
            // More conservative limits
            if (action.action_type == AdaptationAction::Type::SPEED_ADJUSTMENT) {
                action.parameter_value = std::min(action.parameter_value,
                                                 current_data_.current_print_speed * 1.1);
            }
            break;
        case AdaptationMode::BALANCED:
            // Standard limits already applied
            break;
        case AdaptationMode::AGGRESSIVE:
        case AdaptationMode::ULTIMATE:
            // Allow more aggressive changes but still within safety bounds
            break;
    }
}

void RealTimeAdaptationSystem::learn_from_pattern(const std::vector<RealTimeMonitoringData>& history) {
    if (history.size() < 5) return;

    // Simple pattern learning - in production, this would use proper ML algorithms
    double avg_quality = std::accumulate(history.begin(), history.end(), 0.0,
                                        [](double sum, const RealTimeMonitoringData& data) {
                                            return sum + data.current_quality_score;
                                        }) / history.size();

    double quality_variance = 0.0;
    for (const auto& data : history) {
        quality_variance += std::pow(data.current_quality_score - avg_quality, 2);
    }
    quality_variance /= history.size();

    // Adapt parameters based on observed patterns
    if (quality_variance < 0.01) { // Very stable quality
        params_.quality_sensitivity *= 1.02; // Can be less sensitive
    } else if (quality_variance > 0.1) { // Unstable quality
        params_.quality_sensitivity *= 0.98; // Should be more sensitive
    }

    stats_.learning_iterations++;
}

SpeedOptimizationParams RealTimeAdaptationSystem::adapt_for_next_layer(int next_layer_number) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    SpeedOptimizationParams adapted_params;
    adapted_params.base_perimeter_speed = current_data_.target_print_speed * 0.8;
    adapted_params.base_infill_speed = current_data_.target_print_speed;
    adapted_params.quality_weight = std::max(0.3, 1.0 - current_data_.current_quality_score * 0.5);

    // Apply real-time adaptations
    if (current_data_.overall_defect_risk > 0.5) {
        adapted_params.quality_weight += 0.2;
        adapted_params.base_perimeter_speed *= 0.9;
        adapted_params.base_infill_speed *= 0.9;
    }

    return adapted_params;
}

void RealTimeAdaptationSystem::set_quality_feedback(double actual_quality, const std::string& layer_info) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    // Update current data with feedback
    current_data_.current_quality_score = actual_quality;
    current_data_.layer_quality_score = actual_quality;
    current_data_.current_layer++;

    // Learn from the feedback
    if (params_.enable_online_learning) {
        update_adaptation_model(AdaptationAction(AdaptationAction::Type::QUALITY_CORRECTION,
                                               current_data_.current_print_speed, 0.8, "Feedback learning"),
                               actual_quality);
    }
}

void RealTimeAdaptationSystem::update_adaptation_model(const AdaptationAction& action, double outcome) {
    // Update model accuracy based on actual outcomes
    double prediction_error = std::abs(action.expected_improvement - outcome);
    stats_.model_accuracy = stats_.model_accuracy * 0.95 + (1.0 - prediction_error) * 0.05;
}

double RealTimeAdaptationSystem::calculate_adaptation_confidence(const AdaptationAction& action) {
    double base_confidence = current_data_.adaptation_confidence;

    // Adjust confidence based on various factors
    if (current_data_.stability_score < 0.5) {
        base_confidence *= 0.8;
    }
    if (current_data_.overall_defect_risk > 0.6) {
        base_confidence *= 0.7;
    }

    return std::clamp(base_confidence, 0.1, 0.95);
}

std::string RealTimeAdaptationSystem::generate_adaptation_reason(const AdaptationAction& action) {
    std::stringstream reason;
    reason << action.reason;

    // Add context information
    if (current_data_.current_quality_score < params_.min_quality_threshold) {
        reason << " (Quality: " << current_data_.current_quality_score << ")";
    }
    if (current_data_.overall_defect_risk > 0.5) {
        reason << " (Defect Risk: " << current_data_.overall_defect_risk << ")";
    }

    return reason.str();
}

void RealTimeAdaptationSystem::log_adaptation_action(const AdaptationAction& action) {
    std::string action_type_str;
    switch (action.action_type) {
        case AdaptationAction::Type::SPEED_ADJUSTMENT:
            action_type_str = "Speed";
            break;
        case AdaptationAction::Type::TEMPERATURE_ADJUSTMENT:
            action_type_str = "Temperature";
            break;
        case AdaptationAction::Type::FLOW_RATE_ADJUSTMENT:
            action_type_str = "Flow";
            break;
        case AdaptationAction::Type::COOLING_ADJUSTMENT:
            action_type_str = "Cooling";
            break;
        case AdaptationAction::Type::QUALITY_CORRECTION:
            action_type_str = "Quality";
            break;
        case AdaptationAction::Type::EMERGENCY_STOP:
            action_type_str = "Emergency";
            break;
        default:
            action_type_str = "Unknown";
            break;
    }

    utils::Logger::instance().info("🎯 Adaptation Action: " + action_type_str +
                                  " -> " + std::to_string(action.parameter_value) +
                                  " (Confidence: " + std::to_string(action.confidence) +
                                  ", Reason: " + action.reason + ")");
}

std::vector<AdaptationAction> RealTimeAdaptationSystem::get_current_actions() const {
    std::lock_guard<std::mutex> lock(action_mutex_);
    return current_actions_;
}

RealTimeAdaptationSystem::AdaptationStats RealTimeAdaptationSystem::get_statistics() const {
    return stats_;
}

RealTimeMonitoringData RealTimeAdaptationSystem::get_current_monitoring_data() const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    return current_data_;
}

void RealTimeAdaptationSystem::set_adaptation_mode(AdaptationMode mode) {
    params_.adaptation_mode = mode;
    utils::Logger::instance().info("⚙️ Adaptation mode changed to: " + std::to_string(static_cast<int>(mode)));
}

void RealTimeAdaptationSystem::set_adaptation_callbacks(
    std::function<void(const AdaptationAction&)> action_callback,
    std::function<void(const std::string&)> emergency_callback) {

    action_callback_ = action_callback;
    emergency_callback_ = emergency_callback;
}

bool RealTimeAdaptationSystem::export_adaptation_data(const std::string& filepath) const {
    try {
        std::ofstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        file << "Real-time Adaptation System Data\n";
        file << "=================================\n";
        file << "Session Start: " << std::chrono::system_clock::to_time_t(stats_.session_start) << "\n";
        file << "Total Adaptations: " << stats_.total_adaptations_made << "\n";
        file << "Emergency Stops: " << stats_.emergency_stops_triggered << "\n";
        file << "Average Quality Improvement: " << stats_.average_quality_improvement << "\n";
        file << "Model Accuracy: " << stats_.model_accuracy << "\n";
        file << "Adaptation Mode: " << static_cast<int>(params_.adaptation_mode) << "\n";
        file << "Current Quality: " << current_data_.current_quality_score << "\n";
        file << "Current Speed: " << current_data_.current_print_speed << "\n";
        file << "Defect Risk: " << current_data_.overall_defect_risk << "\n";

        file.close();
        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("🚫 Adaptation data export failed: " + std::string(e.what()));
        return false;
    }
}

// Factory function implementations
std::unique_ptr<RealTimeAdaptationSystem> create_conservative_adaptation_system(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer) {

    RealTimeAdaptationParams params;
    params.adaptation_mode = AdaptationMode::CONSERVATIVE;
    params.max_speed_adjustment = 0.1;
    params.quality_sensitivity = 0.8;
    params.defect_sensitivity = 0.9;

    auto system = std::make_unique<RealTimeAdaptationSystem>(params);
    system->initialize(ai_optimizer, corner_optimizer);
    return system;
}

std::unique_ptr<RealTimeAdaptationSystem> create_balanced_adaptation_system(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer) {

    RealTimeAdaptationParams params;
    params.adaptation_mode = AdaptationMode::BALANCED;
    params.max_speed_adjustment = 0.2;
    params.quality_sensitivity = 0.5;
    params.defect_sensitivity = 0.6;

    auto system = std::make_unique<RealTimeAdaptationSystem>(params);
    system->initialize(ai_optimizer, corner_optimizer);
    return system;
}

std::unique_ptr<RealTimeAdaptationSystem> create_aggressive_adaptation_system(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer) {

    RealTimeAdaptationParams params;
    params.adaptation_mode = AdaptationMode::AGGRESSIVE;
    params.max_speed_adjustment = 0.3;
    params.quality_sensitivity = 0.3;
    params.defect_sensitivity = 0.4;

    auto system = std::make_unique<RealTimeAdaptationSystem>(params);
    system->initialize(ai_optimizer, corner_optimizer);
    return system;
}

std::unique_ptr<RealTimeAdaptationSystem> create_ultimate_adaptation_system(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer) {

    RealTimeAdaptationParams params;
    params.adaptation_mode = AdaptationMode::ULTIMATE;
    params.max_speed_adjustment = 0.4;
    params.quality_sensitivity = 0.2;
    params.defect_sensitivity = 0.3;
    params.enable_predictive_adaptation = true;
    params.enable_multi_parameter_adaptation = true;

    auto system = std::make_unique<RealTimeAdaptationSystem>(params);
    system->initialize(ai_optimizer, corner_optimizer);
    return system;
}

} // namespace ai
} // namespace turbo_snail