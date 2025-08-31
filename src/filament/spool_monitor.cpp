#include "spool_monitor.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <random>
#include <cmath>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <regex>
#include <thread>
#include <chrono>

namespace mako {
namespace filament {

// Implementation class for spool monitor
class SpoolMonitor::Impl {
public:
    std::atomic<int> next_session_id_{1000};
    std::atomic<int> next_prediction_id_{2000};
    thread_local static std::mt19937 rng_;
    
    // Calibration data
    std::unordered_map<std::string, double> printer_flow_calibration_; // printer_id -> calibration_factor
    std::unordered_map<std::string, std::chrono::system_clock::time_point> last_calibration_time_;
    
    // Empty spool weight database
    std::unordered_map<std::string, double> empty_spool_weights_db_; // spool_model -> weight_g
    std::unordered_map<std::string, int> spool_weight_sample_counts_; // spool_model -> number_of_samples
    
    Impl() {
        rng_.seed(std::chrono::steady_clock::now().time_since_epoch().count());
        initialize_default_calibrations();
        load_empty_spool_database();
    }
    
    void initialize_default_calibrations() {
        // Default calibration factors for different measurement methods
        default_flow_accuracy_ = 0.95;  // 95% accuracy for flow-based estimation
        default_scale_accuracy_ = 0.99; // 99% accuracy for weight-based measurement
        default_optical_accuracy_ = 0.85; // 85% accuracy for optical measurement
    }
    
    std::string generate_session_id() {
        return "session_" + std::to_string(next_session_id_++);
    }
    
    std::string generate_prediction_id() {
        return "pred_" + std::to_string(next_prediction_id_++);
    }
    
    // Advanced filament length calculation from weight
    double calculate_filament_length_from_weight_advanced(const SpoolProfile& spool, double filament_weight_g) {
        // Account for filament diameter variations and material density
        double cross_sectional_area_mm2 = M_PI * (spool.filament_diameter_mm / 2.0) * (spool.filament_diameter_mm / 2.0);
        double volume_cm3 = filament_weight_g / spool.density_g_per_cm3;
        double length_mm = (volume_cm3 * 1000.0) / cross_sectional_area_mm2; // Convert cm3 to mm3
        
        // Apply degradation factors
        if (spool.brittleness_factor > 0.1) {
            length_mm *= (1.0 - spool.brittleness_factor * 0.1); // Brittle filament may have density changes
        }
        
        return length_mm;
    }
    
    // Smart flow rate analysis for accurate prediction
    double analyze_flow_rate_trend(const std::vector<std::pair<std::chrono::system_clock::time_point, double>>& flow_history) {
        if (flow_history.size() < 5) {
            return 0.0; // Need at least 5 data points
        }
        
        // Calculate linear trend in flow rate
        std::vector<double> x_values, y_values;
        auto start_time = flow_history.front().first;
        
        for (const auto& [timestamp, flow_rate] : flow_history) {
            auto elapsed = std::chrono::duration_cast<std::chrono::minutes>(timestamp - start_time);
            x_values.push_back(static_cast<double>(elapsed.count()));
            y_values.push_back(flow_rate);
        }
        
        // Simple linear regression for trend
        double n = static_cast<double>(x_values.size());
        double sum_x = std::accumulate(x_values.begin(), x_values.end(), 0.0);
        double sum_y = std::accumulate(y_values.begin(), y_values.end(), 0.0);
        double sum_xy = 0.0, sum_x2 = 0.0;
        
        for (size_t i = 0; i < x_values.size(); ++i) {
            sum_xy += x_values[i] * y_values[i];
            sum_x2 += x_values[i] * x_values[i];
        }
        
        double slope = (n * sum_xy - sum_x * sum_y) / (n * sum_x2 - sum_x * sum_x);
        return slope; // mm/min per minute (acceleration/deceleration in flow)
    }
    
    // Generate comprehensive spool termination prediction
    SpoolTerminationPrediction generate_comprehensive_prediction(
        const SpoolProfile& spool,
        const FilamentUsage* usage = nullptr) {
        
        SpoolTerminationPrediction prediction;
        prediction.prediction_id = generate_prediction_id();
        prediction.spool_id = spool.spool_id;
        prediction.prediction_timestamp = std::chrono::system_clock::now();
        
        // Calculate remaining filament using multiple methods
        double remaining_by_weight = calculate_remaining_by_weight(spool);
        double remaining_by_flow = usage ? calculate_remaining_by_flow(spool, *usage) : remaining_by_weight;
        
        // Weighted average of methods (prefer more accurate methods)
        double weight_method_confidence = 0.99; // High confidence in weight
        double flow_method_confidence = 0.85;   // Lower confidence in flow estimation
        
        double remaining_filament_g = 0.0;
        if (usage && flow_method_confidence > 0.8) {
            // Use weighted average of both methods
            double total_confidence = weight_method_confidence + flow_method_confidence;
            remaining_filament_g = (remaining_by_weight * weight_method_confidence + 
                                   remaining_by_flow * flow_method_confidence) / total_confidence;
        } else {
            remaining_filament_g = remaining_by_weight;
        }
        
        // Convert to percentage and length
        prediction.remaining_filament_percentage = (remaining_filament_g / spool.initial_filament_weight_g) * 100.0;
        prediction.remaining_filament_percentage = std::max(0.0, std::min(100.0, prediction.remaining_filament_percentage));
        
        // Estimate time to empty based on current usage patterns
        if (usage && usage->current_flow_rate_mm_per_min > 0.1) {
            double remaining_length_mm = calculate_filament_length_from_weight_advanced(spool, remaining_filament_g);
            double time_to_empty_min = remaining_length_mm / usage->current_flow_rate_mm_per_min;
            prediction.estimated_time_to_empty = std::chrono::minutes(static_cast<int>(time_to_empty_min));
        } else {
            // Use historical average usage rate
            double avg_daily_usage = estimate_daily_usage(spool);
            if (avg_daily_usage > 0) {
                double days_remaining = remaining_filament_g / avg_daily_usage;
                prediction.estimated_time_to_empty = std::chrono::minutes(static_cast<int>(days_remaining * 24 * 60));
            } else {
                prediction.estimated_time_to_empty = std::chrono::minutes(0);
            }
        }
        
        prediction.estimated_empty_time = prediction.prediction_timestamp + prediction.estimated_time_to_empty;
        
        // Analyze current print completion probability
        if (usage && usage->estimated_total_consumption_mm > 0) {
            double remaining_length_mm = calculate_filament_length_from_weight_advanced(spool, remaining_filament_g);
            double remaining_print_length = usage->estimated_total_consumption_mm * (1.0 - usage->completion_percentage / 100.0);
            
            prediction.current_print_will_complete = (remaining_length_mm >= remaining_print_length);
            
            if (!prediction.current_print_will_complete) {
                prediction.shortage_percentage = ((remaining_print_length - remaining_length_mm) / usage->estimated_total_consumption_mm) * 100.0;
                
                // Estimate when during the print the shortage will occur
                double shortage_at_completion = (remaining_length_mm / remaining_print_length) * (100.0 - usage->completion_percentage);
                double total_completion_when_shortage = usage->completion_percentage + shortage_at_completion;
                
                if (usage->estimated_print_completion_time_hours > 0) {
                    double shortage_time_hours = usage->estimated_print_completion_time_hours * (total_completion_when_shortage / 100.0);
                    prediction.shortage_time = std::chrono::minutes(static_cast<int>(shortage_time_hours * 60));
                }
            }
            
            // Confidence based on measurement accuracy and usage consistency
            prediction.completion_confidence = std::min(0.95, 
                usage->extrusion_consistency_score * 0.8 + default_flow_accuracy_ * 0.2);
        }
        
        // Generate scenario analyses
        generate_scenario_analyses(prediction, spool, usage);
        
        // Classify warning level
        prediction.warning_level = classify_warning_level(prediction.remaining_filament_percentage, 
                                                         prediction.estimated_time_to_empty);
        
        // Generate warnings and recommendations
        generate_warnings_and_recommendations(prediction, spool, usage);
        
        // Calculate probabilities
        calculate_runout_probabilities(prediction, spool, usage);
        
        // Quality and cost analysis
        analyze_quality_and_cost_factors(prediction, spool);
        
        return prediction;
    }
    
    void generate_scenario_analyses(SpoolTerminationPrediction& prediction, 
                                   const SpoolProfile& spool,
                                   const FilamentUsage* usage) {
        
        // Scenario 1: Current flow rate continues
        SpoolTerminationPrediction::ScenarioAnalysis current_scenario;
        current_scenario.scenario_name = "current_flow";
        current_scenario.flow_rate_multiplier = 1.0;
        current_scenario.scenario_description = "Assumes current usage pattern continues";
        current_scenario.time_to_empty = prediction.estimated_time_to_empty;
        current_scenario.current_print_completes = prediction.current_print_will_complete;
        
        if (usage && usage->average_flow_rate_mm_per_min > 0) {
            double remaining_length_mm = calculate_filament_length_from_weight_advanced(
                spool, spool.remaining_filament_g);
            current_scenario.additional_prints_possible = static_cast<int>(
                remaining_length_mm / (usage->average_flow_rate_mm_per_min * 60 * 2)); // Assume 2-hour prints
        }
        
        prediction.scenarios.push_back(current_scenario);
        
        // Scenario 2: Increased flow rate (faster printing)
        SpoolTerminationPrediction::ScenarioAnalysis fast_scenario;
        fast_scenario.scenario_name = "increased_flow";
        fast_scenario.flow_rate_multiplier = 1.3;
        fast_scenario.scenario_description = "If print speed is increased by 30%";
        fast_scenario.time_to_empty = std::chrono::minutes(
            static_cast<int>(prediction.estimated_time_to_empty.count() / 1.3));
        fast_scenario.current_print_completes = prediction.current_print_will_complete; // Usually still completes
        fast_scenario.additional_prints_possible = static_cast<int>(current_scenario.additional_prints_possible * 0.7);
        
        prediction.scenarios.push_back(fast_scenario);
        
        // Scenario 3: Reduced flow rate (slower, more careful printing)
        SpoolTerminationPrediction::ScenarioAnalysis slow_scenario;
        slow_scenario.scenario_name = "reduced_flow";
        slow_scenario.flow_rate_multiplier = 0.7;
        slow_scenario.scenario_description = "If print speed is reduced by 30%";
        slow_scenario.time_to_empty = std::chrono::minutes(
            static_cast<int>(prediction.estimated_time_to_empty.count() / 0.7));
        slow_scenario.current_print_completes = true; // More likely to complete
        slow_scenario.additional_prints_possible = static_cast<int>(current_scenario.additional_prints_possible * 1.4);
        
        prediction.scenarios.push_back(slow_scenario);
    }
    
    void generate_warnings_and_recommendations(SpoolTerminationPrediction& prediction,
                                             const SpoolProfile& spool,
                                             const FilamentUsage* usage) {
        
        std::vector<std::string> recommendations;
        
        switch (prediction.warning_level) {
            case SpoolTerminationPrediction::WarningLevel::NORMAL:
                prediction.warning_message = "Filament level normal (ESTIMATION ONLY)";
                recommendations.push_back("Continue monitoring usage");
                break;
                
            case SpoolTerminationPrediction::WarningLevel::LOW:
                prediction.warning_message = "Low filament warning - " + 
                    std::to_string(static_cast<int>(prediction.remaining_filament_percentage)) + "% remaining (ESTIMATION ONLY)";
                recommendations.push_back("Consider ordering replacement filament");
                recommendations.push_back("Plan shorter prints or split long prints");
                if (!prediction.current_print_will_complete) {
                    recommendations.push_back("Current print may not complete - consider pausing and replacing");
                }
                break;
                
            case SpoolTerminationPrediction::WarningLevel::CRITICAL:
                prediction.warning_message = "CRITICAL: Very low filament - " + 
                    std::to_string(static_cast<int>(prediction.remaining_filament_percentage)) + "% remaining (ESTIMATION ONLY)";
                recommendations.push_back("URGENT: Replace filament immediately");
                recommendations.push_back("Do not start new prints without replacement");
                if (prediction.current_print_will_complete) {
                    recommendations.push_back("Current print should complete, but replace immediately after");
                } else {
                    recommendations.push_back("STOP current print and replace filament NOW");
                }
                break;
                
            case SpoolTerminationPrediction::WarningLevel::EMERGENCY:
                prediction.warning_message = "EMERGENCY: Filament exhaustion imminent! (ESTIMATION ONLY)";
                recommendations.push_back("STOP ALL PRINTING IMMEDIATELY");
                recommendations.push_back("Replace filament before continuing");
                recommendations.push_back("Current print WILL FAIL if not paused now");
                prediction.recommend_immediate_replacement = true;
                prediction.recommend_pause_and_replace = true;
                break;
                
            case SpoolTerminationPrediction::WarningLevel::IMMINENT:
                prediction.warning_message = "IMMINENT FAILURE: Filament will run out within minutes! (ESTIMATION ONLY)";
                recommendations.push_back("EMERGENCY STOP RECOMMENDED");
                recommendations.push_back("Filament change required within 30 minutes");
                prediction.recommend_immediate_replacement = true;
                prediction.can_continue_safely = false;
                break;
        }
        
        // Add quality-based recommendations
        if (spool.brittleness_factor > 0.3) {
            recommendations.push_back("Filament showing brittleness - consider replacement for quality");
            prediction.recommend_replacement_for_quality = true;
        }
        
        if (spool.has_moisture_absorption) {
            recommendations.push_back("Filament has moisture absorption - dry before use or replace");
        }
        
        // Add cost-based recommendations
        double remaining_value = prediction.remaining_material_value_usd;
        if (remaining_value < 2.0 && prediction.remaining_filament_percentage < 15.0) {
            recommendations.push_back("Low remaining value - economically efficient to replace");
        }
        
        prediction.recommended_actions = recommendations;
        
        // Set primary recommendation
        if (prediction.warning_level >= SpoolTerminationPrediction::WarningLevel::EMERGENCY) {
            prediction.primary_recommendation = "EMERGENCY: Stop print and replace filament immediately";
        } else if (prediction.warning_level >= SpoolTerminationPrediction::WarningLevel::CRITICAL) {
            prediction.primary_recommendation = "Replace filament as soon as current print completes";
        } else if (prediction.warning_level >= SpoolTerminationPrediction::WarningLevel::LOW) {
            prediction.primary_recommendation = "Order replacement filament and monitor closely";
        } else {
            prediction.primary_recommendation = "Continue normal operation with regular monitoring";
        }
    }
    
    void calculate_runout_probabilities(SpoolTerminationPrediction& prediction,
                                       const SpoolProfile& spool,
                                       const FilamentUsage* usage) {
        
        // Base probability on remaining percentage and time
        double base_prob_hour = 0.0;
        double base_prob_print = 0.0;
        
        if (prediction.estimated_time_to_empty.count() > 0) {
            double hours_to_empty = prediction.estimated_time_to_empty.count() / 60.0;
            
            // Probability increases exponentially as time decreases
            if (hours_to_empty < 1.0) {
                base_prob_hour = 0.9; // 90% chance within next hour
            } else if (hours_to_empty < 4.0) {
                base_prob_hour = 0.3; // 30% chance within next hour
            } else if (hours_to_empty < 12.0) {
                base_prob_hour = 0.1; // 10% chance within next hour
            } else {
                base_prob_hour = 0.01; // 1% chance within next hour
            }
            
            // Probability for next print
            if (usage && usage->estimated_print_completion_time_hours > 0) {
                double print_hours = usage->estimated_print_completion_time_hours;
                base_prob_print = std::min(1.0, print_hours / hours_to_empty);
            } else {
                // Assume 2-hour average print
                base_prob_print = std::min(1.0, 2.0 / hours_to_empty);
            }
        }
        
        // Adjust for measurement uncertainty
        double uncertainty_factor = 1.2; // 20% uncertainty increases probability
        prediction.runout_probability_next_hour = std::min(1.0, base_prob_hour * uncertainty_factor);
        prediction.runout_probability_next_print = std::min(1.0, base_prob_print * uncertainty_factor);
        
        // Estimate prints remaining
        if (usage && usage->average_flow_rate_mm_per_min > 0) {
            double avg_print_length = usage->average_flow_rate_mm_per_min * 120; // 2 hours average
            double remaining_length = calculate_filament_length_from_weight_advanced(spool, spool.remaining_filament_g);
            prediction.estimated_prints_remaining = static_cast<int>(remaining_length / avg_print_length);
        } else {
            // Conservative estimate
            prediction.estimated_prints_remaining = static_cast<int>(prediction.remaining_filament_percentage / 10);
        }
    }
    
    void analyze_quality_and_cost_factors(SpoolTerminationPrediction& prediction, const SpoolProfile& spool) {
        // Calculate remaining material value
        prediction.remaining_material_value_usd = spool.remaining_filament_g * spool.cost_per_gram;
        
        // Calculate waste cost if replaced now
        prediction.waste_if_replaced_now_usd = prediction.remaining_material_value_usd;
        
        // Economic efficiency analysis
        double replacement_cost = spool.initial_filament_weight_g * spool.cost_per_gram; // Cost of new spool
        double remaining_utility = prediction.remaining_filament_percentage / 100.0;
        
        // It's economically efficient to continue if remaining utility > 5% and no quality issues
        prediction.economically_efficient_to_continue = 
            (remaining_utility > 0.05 && spool.brittleness_factor < 0.3 && !spool.has_moisture_absorption);
        
        // Quality degradation analysis
        if (spool.brittleness_factor > 0.2 || spool.has_moisture_absorption || 
            !spool.quality_issues.empty()) {
            prediction.quality_degradation_detected = true;
            prediction.quality_issues = spool.quality_issues;
            
            if (spool.brittleness_factor > 0.5) {
                prediction.recommend_replacement_for_quality = true;
            }
        }
    }
    
private:
    double default_flow_accuracy_;
    double default_scale_accuracy_;
    double default_optical_accuracy_;
    
    double calculate_remaining_by_weight(const SpoolProfile& spool) {
        return std::max(0.0, spool.current_weight_g - spool.empty_spool_weight_g);
    }
    
    double calculate_remaining_by_flow(const SpoolProfile& spool, const FilamentUsage& usage) {
        // Calculate based on initial amount minus used amount
        double used_weight = calculate_weight_from_length(usage.session_filament_used_mm, spool);
        return std::max(0.0, spool.remaining_filament_g - used_weight);
    }
    
    double calculate_weight_from_length(double length_mm, const SpoolProfile& spool) {
        double cross_sectional_area_mm2 = M_PI * (spool.filament_diameter_mm / 2.0) * (spool.filament_diameter_mm / 2.0);
        double volume_mm3 = length_mm * cross_sectional_area_mm2;
        double volume_cm3 = volume_mm3 / 1000.0;
        return volume_cm3 * spool.density_g_per_cm3;
    }
    
    double calculate_filament_length_by_layer_counting(const SpoolProfile& spool, int visible_layers, int horizontal_wraps_per_layer) {
        double spool_outer_diameter = spool.spool_outer_diameter_mm;
        double spool_inner_diameter = spool.spool_inner_diameter_mm;
        
        double estimated_length_mm = (spool_outer_diameter - spool_inner_diameter) * M_PI * 2.0 * visible_layers * horizontal_wraps_per_layer;
        
        return estimated_length_mm;
    }
    
    double calculate_filament_length_hybrid_method(const SpoolProfile& spool, bool fresh_spool = true, int visible_layers = 0, int horizontal_wraps_per_layer = 0) {
        if (fresh_spool && spool.initial_filament_weight_g > 0) {
            return calculate_filament_length_from_weight_advanced(spool, spool.remaining_filament_g);
        } else if (visible_layers > 0 && horizontal_wraps_per_layer > 0) {
            return calculate_filament_length_by_layer_counting(spool, visible_layers, horizontal_wraps_per_layer);
        } else {
            return calculate_filament_length_from_weight_advanced(spool, spool.remaining_filament_g);
        }
    }
    
    void load_empty_spool_database() {
        empty_spool_weights_db_["generic_1kg"] = 220.0;
        empty_spool_weights_db_["generic_500g"] = 130.0;
        empty_spool_weights_db_["bambu_1kg"] = 240.0;
        empty_spool_weights_db_["prusa_1kg"] = 230.0;
        empty_spool_weights_db_["overture_1kg"] = 210.0;
        
        for (auto& [model, weight] : empty_spool_weights_db_) {
            spool_weight_sample_counts_[model] = 1;
        }
    }
    
    void learn_empty_spool_weight(const std::string& spool_model, double empty_weight_g) {
        if (empty_spool_weights_db_.find(spool_model) != empty_spool_weights_db_.end()) {
            double current_avg = empty_spool_weights_db_[spool_model];
            int sample_count = spool_weight_sample_counts_[spool_model];
            
            double new_avg = (current_avg * sample_count + empty_weight_g) / (sample_count + 1);
            empty_spool_weights_db_[spool_model] = new_avg;
            spool_weight_sample_counts_[spool_model]++;
        } else {
            empty_spool_weights_db_[spool_model] = empty_weight_g;
            spool_weight_sample_counts_[spool_model] = 1;
        }
    }
    
    double get_learned_empty_weight(const std::string& spool_model) {
        auto it = empty_spool_weights_db_.find(spool_model);
        if (it != empty_spool_weights_db_.end()) {
            return it->second;
        }
        return 200.0; // Default generic weight
    }
    
    double estimate_daily_usage(const SpoolProfile& spool) {
        // Estimate based on print hours and typical usage
        if (spool.print_hours_used > 0) {
            double total_used = spool.initial_filament_weight_g - spool.remaining_filament_g;
            double hours_per_day = 24.0;
            return (total_used / spool.print_hours_used) * (hours_per_day * 0.3); // Assume 30% duty cycle
        }
        return 0.0;
    }
    
    SpoolTerminationPrediction::WarningLevel classify_warning_level(double remaining_percentage, 
                                                                  std::chrono::minutes time_to_empty) {
        if (remaining_percentage < 1.0 || time_to_empty.count() < 30) {
            return SpoolTerminationPrediction::WarningLevel::IMMINENT;
        } else if (remaining_percentage < 5.0 || time_to_empty.count() < 120) {
            return SpoolTerminationPrediction::WarningLevel::EMERGENCY;
        } else if (remaining_percentage < 10.0 || time_to_empty.count() < 360) {
            return SpoolTerminationPrediction::WarningLevel::CRITICAL;
        } else if (remaining_percentage < 25.0 || time_to_empty.count() < 1440) {
            return SpoolTerminationPrediction::WarningLevel::LOW;
        } else {
            return SpoolTerminationPrediction::WarningLevel::NORMAL;
        }
    }
};

SpoolMonitor::SpoolMonitor(const MonitorConfig& config)
    : pimpl_(std::make_unique<Impl>()), config_(config) {
    
    utils::log_info("SpoolMonitor", "Initializing spool monitoring system");
    
    if (config_.enable_continuous_monitoring) {
        start_monitoring_thread();
    }
}

SpoolMonitor::~SpoolMonitor() {
    shutdown_requested_ = true;
    
    for (auto& thread : monitoring_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

std::string SpoolMonitor::register_spool(const SpoolProfile& spool_profile) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    std::string spool_id = spool_profile.spool_id;
    if (spool_id.empty()) {
        spool_id = "spool_" + std::to_string(spool_database_.size() + 1);
    }
    
    SpoolProfile profile = spool_profile;
    profile.spool_id = spool_id;
    profile.remaining_filament_g = profile.initial_filament_weight_g;
    profile.remaining_filament_mm = spool_utils::calculate_spool_capacity_mm(
        profile.spool_diameter_mm, profile.spool_core_diameter_mm, 
        profile.spool_width_mm, profile.filament_diameter_mm);
    
    spool_database_[spool_id] = profile;
    
    trigger_event(SpoolEvent::SPOOL_REGISTERED, spool_id, "Spool registered: " + profile.material_type);
    
    utils::log_info("SpoolMonitor", "Registered new spool: " + spool_id + 
                    " (" + profile.material_type + ", " + profile.brand + ")");
    
    return spool_id;
}

void SpoolMonitor::set_active_spool(const std::string& printer_id, const std::string& spool_id) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    if (spool_database_.find(spool_id) == spool_database_.end()) {
        utils::log_error("SpoolMonitor", "Cannot set active spool - spool not found: " + spool_id);
        return;
    }
    
    printer_active_spools_[printer_id] = spool_id;
    trigger_event(SpoolEvent::SPOOL_ACTIVATED, spool_id, "Activated on printer: " + printer_id);
    
    utils::log_info("SpoolMonitor", "Set active spool for " + printer_id + ": " + spool_id);
}

void SpoolMonitor::start_monitoring_session(const std::string& session_id,
                                           const std::string& spool_id,
                                           const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    FilamentUsage usage;
    usage.session_id = session_id;
    usage.session_start = std::chrono::system_clock::now();
    
    active_sessions_[session_id] = usage;
    
    // Set as active spool for printer
    printer_active_spools_[printer_id] = spool_id;
    
    utils::log_info("SpoolMonitor", "Started monitoring session: " + session_id + 
                    " for spool: " + spool_id + " on printer: " + printer_id);
}

void SpoolMonitor::update_filament_usage(const std::string& session_id,
                                        double filament_used_mm,
                                        double current_flow_rate) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    auto session_it = active_sessions_.find(session_id);
    if (session_it == active_sessions_.end()) {
        utils::log_warning("SpoolMonitor", "Session not found for usage update: " + session_id);
        return;
    }
    
    FilamentUsage& usage = session_it->second;
    
    // Update cumulative usage
    double additional_usage = filament_used_mm - usage.session_filament_used_mm;
    usage.session_filament_used_mm = filament_used_mm;
    
    // Update flow rate
    usage.current_flow_rate_mm_per_min = current_flow_rate;
    if (current_flow_rate > 0) {
        usage.flow_rate_history.push_back({std::chrono::system_clock::now(), current_flow_rate});
        
        // Keep only recent history (last 100 readings)
        if (usage.flow_rate_history.size() > 100) {
            usage.flow_rate_history.erase(usage.flow_rate_history.begin());
        }
        
        // Update statistics
        if (current_flow_rate > usage.peak_flow_rate_mm_per_min) {
            usage.peak_flow_rate_mm_per_min = current_flow_rate;
        }
        
        // Calculate average flow rate
        double total_flow = 0.0;
        for (const auto& [timestamp, rate] : usage.flow_rate_history) {
            total_flow += rate;
        }
        usage.average_flow_rate_mm_per_min = total_flow / usage.flow_rate_history.size();
    }
    
    // Update session time
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::hours>(now - usage.session_start);
    usage.session_print_time_hours = elapsed.count();
    
    // Convert length to weight (approximate)
    usage.session_filament_used_g = filament_used_mm * 0.003; // Rough estimate: 3mg per mm for PLA
    
    // Update spool usage
    update_spool_usage_statistics(session_id, usage);
}

SpoolTerminationPrediction SpoolMonitor::predict_spool_termination(const std::string& spool_id) const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    auto spool_it = spool_database_.find(spool_id);
    if (spool_it == spool_database_.end()) {
        utils::log_error("SpoolMonitor", "Spool not found for prediction: " + spool_id);
        
        SpoolTerminationPrediction empty_pred;
        empty_pred.spool_id = spool_id;
        empty_pred.warning_level = SpoolTerminationPrediction::WarningLevel::EMERGENCY;
        empty_pred.warning_message = "ERROR: Spool not found";
        return empty_pred;
    }
    
    const SpoolProfile& spool = spool_it->second;
    
    // Find active session for this spool
    FilamentUsage* active_usage = nullptr;
    for (auto& [session_id, usage] : active_sessions_) {
        // Check if this session is using our spool (simplified check)
        for (const auto& [printer_id, active_spool_id] : printer_active_spools_) {
            if (active_spool_id == spool_id) {
                active_usage = &usage;
                break;
            }
        }
    }
    
    return pimpl_->generate_comprehensive_prediction(spool, active_usage);
}

SpoolTerminationPrediction SpoolMonitor::predict_termination_for_print(
    const std::string& spool_id,
    double estimated_print_length_mm,
    std::chrono::minutes estimated_print_time) const {
    
    auto base_prediction = predict_spool_termination(spool_id);
    
    // Adjust prediction for specific print
    auto spool_it = spool_database_.find(spool_id);
    if (spool_it != spool_database_.end()) {
        const SpoolProfile& spool = spool_it->second;
        
        double remaining_length_mm = pimpl_->calculate_filament_length_from_weight_advanced(
            spool, spool.remaining_filament_g);
        
        base_prediction.current_print_will_complete = (remaining_length_mm >= estimated_print_length_mm);
        
        if (!base_prediction.current_print_will_complete) {
            double shortage_length = estimated_print_length_mm - remaining_length_mm;
            base_prediction.shortage_percentage = (shortage_length / estimated_print_length_mm) * 100.0;
            
            // Estimate when shortage will occur
            double completion_at_shortage = (remaining_length_mm / estimated_print_length_mm) * 100.0;
            if (estimated_print_time.count() > 0) {
                base_prediction.shortage_time = std::chrono::minutes(
                    static_cast<int>((completion_at_shortage / 100.0) * estimated_print_time.count()));
            }
        }
        
        base_prediction.completion_confidence = base_prediction.current_print_will_complete ? 0.9 : 0.1;
    }
    
    return base_prediction;
}

std::vector<SpoolTerminationPrediction> SpoolMonitor::get_active_warnings() const {
    std::vector<SpoolTerminationPrediction> warnings;
    
    for (const auto& [spool_id, spool] : spool_database_) {
        auto prediction = predict_spool_termination(spool_id);
        
        if (prediction.warning_level >= SpoolTerminationPrediction::WarningLevel::LOW) {
            warnings.push_back(prediction);
        }
    }
    
    // Sort by warning level (most critical first)
    std::sort(warnings.begin(), warnings.end(),
              [](const SpoolTerminationPrediction& a, const SpoolTerminationPrediction& b) {
                  return static_cast<int>(a.warning_level) > static_cast<int>(b.warning_level);
              });
    
    return warnings;
}

FilamentChangeEvent SpoolMonitor::plan_filament_change(const std::string& spool_id,
                                                      const std::string& new_spool_id,
                                                      const std::string& current_gcode_file) const {
    
    FilamentChangeEvent change_event;
    change_event.event_id = "change_" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
    change_event.event_timestamp = std::chrono::system_clock::now();
    change_event.old_spool_id = spool_id;
    change_event.new_spool_id = new_spool_id;
    change_event.reason = FilamentChangeEvent::ChangeReason::PREDICTIVE_REPLACEMENT;
    
    // Get spool information
    auto old_spool = spool_database_.find(spool_id);
    auto new_spool = new_spool_id.empty() ? spool_database_.end() : spool_database_.find(new_spool_id);
    
    if (old_spool != spool_database_.end()) {
        // Calculate optimal change parameters
        auto prediction = predict_spool_termination(spool_id);
        
        if (prediction.estimated_time_to_empty.count() < 60) { // Less than 1 hour
            change_event.optimal_change_time = std::chrono::minutes(0); // Immediate
        } else {
            change_event.optimal_change_time = std::chrono::minutes(30); // 30 minutes before predicted empty
        }
        
        // Set change layer based on current print progress
        change_event.change_layer = 50; // Default mid-print layer
        change_event.change_height_mm = 10.0; // 10mm height
        
        // Determine if temperature change needed
        if (new_spool != spool_database_.end()) {
            if (old_spool->second.material_type != new_spool->second.material_type) {
                change_event.requires_temperature_change = true;
                // Set appropriate temperatures based on material
                if (new_spool->second.material_type == "ABS") {
                    change_event.new_temperature = 250.0;
                    change_event.new_bed_temperature = 100.0;
                    change_event.requires_bed_temp_change = true;
                } else if (new_spool->second.material_type == "PLA") {
                    change_event.new_temperature = 210.0;
                    change_event.new_bed_temperature = 60.0;
                    change_event.requires_bed_temp_change = true;
                } else if (new_spool->second.material_type == "PETG") {
                    change_event.new_temperature = 235.0;
                    change_event.new_bed_temperature = 75.0;
                    change_event.requires_bed_temp_change = true;
                }
            }
        }
        
        // Set purging parameters
        change_event.purge_length_mm = 150.0; // 150mm purge
        change_event.purge_layers = 3;        // 3 layers after change
        change_event.estimated_change_time = std::chrono::minutes(10); // 10 minutes for change
        
        // Generate user guidance
        change_event.preparation_steps = {
            "Prepare new " + (new_spool != spool_database_.end() ? new_spool->second.material_type : "filament") + " spool",
            "Heat nozzle to appropriate temperature",
            "Have cutting tools ready",
            "Clear printer area for access"
        };
        
        change_event.change_procedure = {
            "Pause print at optimal layer",
            "Cut old filament cleanly",
            "Remove old filament from extruder",
            "Insert new filament",
            "Prime extruder with new filament",
            "Resume print"
        };
        
        change_event.verification_steps = {
            "Check extrusion consistency",
            "Verify layer adhesion",
            "Monitor first few layers after change",
            "Adjust flow rate if needed"
        };
    }
    
    return change_event;
}

std::vector<int> SpoolMonitor::suggest_optimal_change_layers(const std::string& gcode_file,
                                                           int estimated_runout_layer) const {
    std::vector<int> optimal_layers;
    
    // Suggest layers around the estimated runout point
    int base_layer = std::max(1, estimated_runout_layer - 10); // Start 10 layers before
    
    // Look for good change points (typically at layer boundaries with minimal detail)
    for (int offset = -10; offset <= 5; ++offset) {
        int layer = base_layer + offset;
        if (layer > 0) {
            optimal_layers.push_back(layer);
        }
    }
    
    return optimal_layers;
}

SpoolMonitor::InventoryStatus SpoolMonitor::get_inventory_status() const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    InventoryStatus status;
    status.total_spools = static_cast<int>(spool_database_.size());
    
    for (const auto& [spool_id, spool] : spool_database_) {
        auto prediction = predict_spool_termination(spool_id);
        
        if (prediction.remaining_filament_percentage > 0.1) {
            status.active_spools++;
        }
        
        if (prediction.warning_level >= SpoolTerminationPrediction::WarningLevel::LOW) {
            status.low_spools++;
        }
        
        if (prediction.warning_level >= SpoolTerminationPrediction::WarningLevel::CRITICAL) {
            status.critical_spools++;
        }
        
        // Check if expired
        auto now = std::chrono::system_clock::now();
        auto age = std::chrono::duration_cast<std::chrono::days>(now - spool.manufactured_date);
        if (age.count() > 730) { // 2 years
            status.expired_spools++;
        }
        
        // Count by material and color
        status.spools_by_material[spool.material_type]++;
        status.spools_by_color[spool.color]++;
        status.remaining_weight_by_material[spool.material_type] += spool.remaining_filament_g;
        
        status.total_inventory_value_usd += spool.remaining_filament_g * spool.cost_per_gram;
        status.total_remaining_filament_kg += spool.remaining_filament_g / 1000.0;
    }
    
    // Generate recommendations
    if (status.critical_spools > 0) {
        status.reorder_recommendations.push_back("URGENT: " + std::to_string(status.critical_spools) + 
                                                " spools critically low - order immediately");
    }
    
    if (status.low_spools > 2) {
        status.reorder_recommendations.push_back("Multiple spools running low - consider bulk order");
    }
    
    if (status.expired_spools > 0) {
        status.disposal_recommendations.push_back("Replace " + std::to_string(status.expired_spools) + 
                                                 " expired spools");
    }
    
    return status;
}

std::vector<SpoolMonitor::OrderingRecommendation> SpoolMonitor::generate_ordering_recommendations() const {
    std::vector<OrderingRecommendation> recommendations;
    
    auto inventory = get_inventory_status();
    
    // Analyze usage patterns and generate recommendations
    for (const auto& [material, count] : inventory.spools_by_material) {
        if (count <= 1 || inventory.remaining_weight_by_material.at(material) < 500.0) { // Less than 500g
            OrderingRecommendation rec;
            rec.material_type = material;
            rec.recommended_brand = "Premium Brand"; // Would use real brand analysis
            rec.recommended_quantity = 2;
            rec.urgency_level = (inventory.remaining_weight_by_material.at(material) < 100.0) ? "critical" : "medium";
            rec.recommended_order_date = std::chrono::system_clock::now() + std::chrono::days(
                (rec.urgency_level == "critical") ? 0 : 7);
            rec.reasoning = "Low inventory for " + material + " - " + 
                           std::to_string(static_cast<int>(inventory.remaining_weight_by_material.at(material))) + "g remaining";
            rec.estimated_cost_usd = 50.0; // Typical spool cost
            
            recommendations.push_back(rec);
        }
    }
    
    return recommendations;
}

void SpoolMonitor::start_monitoring_thread() {
    monitoring_threads_.emplace_back(&SpoolMonitor::monitoring_thread_function, this);
}

void SpoolMonitor::monitoring_thread_function() {
    utils::log_info("SpoolMonitor", "Monitoring thread started");
    
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(config_.monitoring_interval);
        
        try {
            check_for_warnings();
            update_predictions();
            analyze_usage_patterns();
            
        } catch (const std::exception& e) {
            utils::log_error("SpoolMonitor", "Error in monitoring thread: " + std::string(e.what()));
        }
    }
    
    utils::log_info("SpoolMonitor", "Monitoring thread ended");
}

void SpoolMonitor::check_for_warnings() {
    for (const auto& [spool_id, spool] : spool_database_) {
        auto prediction = predict_spool_termination(spool_id);
        
        // Trigger events based on warning level
        static std::unordered_map<std::string, SpoolTerminationPrediction::WarningLevel> last_warning_levels;
        
        auto last_level_it = last_warning_levels.find(spool_id);
        bool should_trigger = (last_level_it == last_warning_levels.end() || 
                              last_level_it->second != prediction.warning_level);
        
        if (should_trigger) {
            switch (prediction.warning_level) {
                case SpoolTerminationPrediction::WarningLevel::LOW:
                    trigger_event(SpoolEvent::LOW_FILAMENT_WARNING, spool_id, prediction.warning_message);
                    break;
                case SpoolTerminationPrediction::WarningLevel::CRITICAL:
                case SpoolTerminationPrediction::WarningLevel::EMERGENCY:
                case SpoolTerminationPrediction::WarningLevel::IMMINENT:
                    trigger_event(SpoolEvent::CRITICAL_FILAMENT_WARNING, spool_id, prediction.warning_message);
                    break;
                default:
                    break;
            }
            
            last_warning_levels[spool_id] = prediction.warning_level;
        }
    }
}

void SpoolMonitor::update_predictions() {
    // Update prediction accuracy based on actual usage
    // In a real implementation, would compare predictions to actual outcomes
}

void SpoolMonitor::analyze_usage_patterns() {
    // Analyze usage patterns to improve predictions
    // In a real implementation, would use machine learning to identify patterns
}

void SpoolMonitor::trigger_event(SpoolEvent event, const std::string& spool_id, const std::string& data) {
    auto it = event_callbacks_.find(event);
    if (it != event_callbacks_.end() && it->second) {
        try {
            it->second(event, spool_id, data);
        } catch (const std::exception& e) {
            utils::log_error("SpoolMonitor", "Error in event callback: " + std::string(e.what()));
        }
    }
    
    // Log the event
    std::string event_name;
    switch (event) {
        case SpoolEvent::SPOOL_REGISTERED: event_name = "SPOOL_REGISTERED"; break;
        case SpoolEvent::LOW_FILAMENT_WARNING: event_name = "LOW_FILAMENT_WARNING"; break;
        case SpoolEvent::CRITICAL_FILAMENT_WARNING: event_name = "CRITICAL_FILAMENT_WARNING"; break;
        case SpoolEvent::SPOOL_EMPTY_PREDICTED: event_name = "SPOOL_EMPTY_PREDICTED"; break;
        default: event_name = "UNKNOWN_EVENT"; break;
    }
    
    utils::log_info("SpoolMonitor", "Event " + event_name + " for spool " + spool_id + 
                    (data.empty() ? "" : ": " + data));
}

void SpoolMonitor::update_spool_usage_statistics(const std::string& session_id, const FilamentUsage& usage) {
    // Update spool statistics based on usage data
    // This would be more comprehensive in a real implementation
}

SpoolProfile SpoolMonitor::get_spool_profile(const std::string& spool_id) const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    
    auto it = spool_database_.find(spool_id);
    if (it != spool_database_.end()) {
        return it->second;
    }
    
    return SpoolProfile{}; // Return empty profile if not found
}

void SpoolMonitor::register_event_callback(SpoolEvent event, EventCallback callback) {
    event_callbacks_[event] = callback;
}

// Utility functions implementation
namespace spool_utils {

double calculate_filament_volume_cm3(double length_mm, double diameter_mm) {
    double radius_mm = diameter_mm / 2.0;
    double cross_sectional_area_mm2 = M_PI * radius_mm * radius_mm;
    double volume_mm3 = length_mm * cross_sectional_area_mm2;
    return volume_mm3 / 1000.0; // Convert to cm³
}

double calculate_filament_weight_g(double volume_cm3, double density_g_per_cm3) {
    return volume_cm3 * density_g_per_cm3;
}

double calculate_spool_capacity_mm(double spool_diameter_mm, double core_diameter_mm, 
                                  double spool_width_mm, double filament_diameter_mm) {
    // Calculate the volume available for filament
    double spool_radius = spool_diameter_mm / 2.0;
    double core_radius = core_diameter_mm / 2.0;
    double available_area_mm2 = M_PI * (spool_radius * spool_radius - core_radius * core_radius);
    double available_volume_mm3 = available_area_mm2 * spool_width_mm;
    
    // Calculate filament cross-sectional area
    double filament_radius = filament_diameter_mm / 2.0;
    double filament_area_mm2 = M_PI * filament_radius * filament_radius;
    
    // Account for packing efficiency (typically around 70-80% for circular filament)
    double packing_efficiency = 0.75;
    
    return (available_volume_mm3 * packing_efficiency) / filament_area_mm2;
}

bool is_filament_too_old(const SpoolProfile& spool, int max_age_months) {
    auto now = std::chrono::system_clock::now();
    auto age = std::chrono::duration_cast<std::chrono::days>(now - spool.manufactured_date);
    return age.count() > (max_age_months * 30); // Approximate days in months
}

bool requires_drying(const SpoolProfile& spool, double humidity_threshold) {
    return spool.humidity_exposure > humidity_threshold || spool.has_moisture_absorption;
}

double calculate_brittleness_factor(const SpoolProfile& spool) {
    double age_factor = 0.0;
    auto now = std::chrono::system_clock::now();
    auto age_days = std::chrono::duration_cast<std::chrono::days>(now - spool.manufactured_date).count();
    age_factor = std::min(1.0, age_days / 1095.0); // 3 years = max age factor
    
    double humidity_factor = std::max(0.0, (spool.humidity_exposure - 50.0) / 50.0); // Starts at 50% humidity
    double temperature_factor = std::max(0.0, (spool.temperature_exposure - 30.0) / 20.0); // Starts at 30°C
    
    return std::min(1.0, age_factor * 0.5 + humidity_factor * 0.3 + temperature_factor * 0.2);
}

std::string classify_urgency_level(double remaining_percentage, int estimated_days_remaining) {
    if (remaining_percentage < 5.0 || estimated_days_remaining < 1) {
        return "critical";
    } else if (remaining_percentage < 15.0 || estimated_days_remaining < 7) {
        return "high";
    } else if (remaining_percentage < 30.0 || estimated_days_remaining < 30) {
        return "medium";
    } else {
        return "low";
    }
}

bool validate_spool_profile(const SpoolProfile& spool) {
    // Basic validation checks
    if (spool.spool_diameter_mm <= spool.spool_core_diameter_mm) return false;
    if (spool.filament_diameter_mm <= 0 || spool.filament_diameter_mm > 5.0) return false;
    if (spool.initial_filament_weight_g <= 0) return false;
    if (spool.empty_spool_weight_g >= spool.initial_total_weight_g) return false;
    if (spool.density_g_per_cm3 <= 0 || spool.density_g_per_cm3 > 5.0) return false;
    
    return true;
}

std::string export_spool_to_json(const SpoolProfile& spool) {
    std::stringstream json;
    json << "{\n";
    json << "  \"spool_id\": \"" << spool.spool_id << "\",\n";
    json << "  \"material_type\": \"" << spool.material_type << "\",\n";
    json << "  \"brand\": \"" << spool.brand << "\",\n";
    json << "  \"color\": \"" << spool.color << "\",\n";
    json << "  \"filament_diameter_mm\": " << spool.filament_diameter_mm << ",\n";
    json << "  \"initial_filament_weight_g\": " << spool.initial_filament_weight_g << ",\n";
    json << "  \"remaining_filament_g\": " << spool.remaining_filament_g << ",\n";
    json << "  \"cost_per_gram\": " << spool.cost_per_gram << ",\n";
    json << "  \"density_g_per_cm3\": " << spool.density_g_per_cm3 << "\n";
    json << "}";
    
    return json.str();
}

} // namespace spool_utils

} // namespace filament
} // namespace mako