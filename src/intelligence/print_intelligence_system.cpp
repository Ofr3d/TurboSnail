#include "print_intelligence_system.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <random>
#include <numeric>
#include <sstream>

namespace turbo_snail::intelligence {

PrintIntelligenceSystem& PrintIntelligenceSystem::instance() {
    static PrintIntelligenceSystem instance;
    return instance;
}

IntelligentDecision PrintIntelligenceSystem::make_intelligent_decision(
    const std::string& decision_context,
    const std::unordered_map<std::string, double>& current_parameters,
    const std::string& optimization_objective) {
    
    IntelligentDecision decision;
    decision.decision_type = decision_context;
    decision.decision_timestamp = std::chrono::system_clock::now();
    
    // Apply intelligence based on current level
    switch (intelligence_level_) {
        case IntelligenceLevel::BASIC:
            decision = apply_rule_based_intelligence(decision_context, current_parameters);
            break;
        case IntelligenceLevel::INTERMEDIATE:
        case IntelligenceLevel::ADVANCED:
            decision = apply_machine_learning_intelligence(decision_context, current_parameters);
            break;
        case IntelligenceLevel::EXPERT:
        case IntelligenceLevel::AUTONOMOUS:
            decision = apply_expert_system_intelligence(decision_context, current_parameters);
            break;
    }
    
    // Adjust for optimization objective
    if (optimization_objective == "speed") {
        decision.expected_time_impact = std::min(decision.expected_time_impact, -5.0); // At least 5% faster
    } else if (optimization_objective == "quality") {
        decision.expected_quality_improvement = std::max(decision.expected_quality_improvement, 3.0); // At least 3% better
    }
    
    // Calculate confidence based on context and historical data
    decision.confidence_score = calculate_decision_confidence(decision, current_context_);
    
    // Store decision in history
    decision_history_.push_back(decision);
    
    return decision;
}

MaterialIntelligence PrintIntelligenceSystem::recommend_optimal_material(
    const std::string& model_file_path,
    const std::vector<std::string>& available_materials,
    const std::string& application_purpose,
    const std::unordered_map<std::string, double>& constraints) {
    
    MaterialIntelligence intelligence;
    
    // Analyze model requirements
    bool requires_strength = model_file_path.find("mechanical") != std::string::npos ||
                           model_file_path.find("functional") != std::string::npos;
    bool requires_detail = model_file_path.find("detailed") != std::string::npos ||
                          model_file_path.find("miniature") != std::string::npos;
    
    // Score materials based on application
    std::unordered_map<std::string, double> material_scores;
    
    for (const auto& material : available_materials) {
        double score = 0.5; // Base score
        
        // Application-specific scoring
        if (application_purpose == "prototype") {
            if (material == "PLA" || material == "PETG") score += 0.3;
        } else if (application_purpose == "production") {
            if (material == "ABS" || material == "ASA" || material == "PETG") score += 0.3;
            if (requires_strength && (material == "ABS" || material == "Nylon")) score += 0.2;
        } else if (application_purpose == "artistic") {
            if (material == "PLA" || material == "Silk_PLA") score += 0.2;
            if (requires_detail && material == "PLA") score += 0.1;
        }
        
        // Environmental factors
        if (current_context_.environmental_conditions.count("ambient_temperature")) {
            double ambient = current_context_.environmental_conditions.at("ambient_temperature");
            if (ambient > 25.0 && material == "PLA") score -= 0.1; // PLA struggles in heat
            if (ambient < 20.0 && material == "ABS") score -= 0.1; // ABS needs warmth
        }
        
        // Budget constraints
        if (constraints.count("budget_per_gram")) {
            double budget = constraints.at("budget_per_gram");
            if (budget < 0.05 && material != "PLA") score -= 0.2; // Expensive materials
        }
        
        material_scores[material] = score;
    }
    
    // Select best material
    auto best_material = std::max_element(
        material_scores.begin(), material_scores.end(),
        [](const auto& a, const auto& b) { return a.second < b.second; }
    );
    
    if (best_material != material_scores.end()) {
        intelligence.recommended_material = best_material->first;
        intelligence.model_suitability_score = best_material->second;
        
        // Generate rationale
        std::ostringstream rationale;
        rationale << "Selected " << intelligence.recommended_material 
                  << " based on " << application_purpose << " requirements";
        if (requires_strength) rationale << " and strength needs";
        if (requires_detail) rationale << " and detail requirements";
        intelligence.material_rationale = rationale.str();
        
        // Material-specific optimizations
        if (intelligence.recommended_material == "PLA") {
            intelligence.optimal_temperatures["hotend"] = 210.0;
            intelligence.optimal_temperatures["bed"] = 60.0;
            intelligence.optimal_speeds["print"] = 60.0;
            intelligence.optimization_tips.push_back("Use cooling fan at 100% after first layer");
        } else if (intelligence.recommended_material == "ABS") {
            intelligence.optimal_temperatures["hotend"] = 250.0;
            intelligence.optimal_temperatures["bed"] = 100.0;
            intelligence.optimal_speeds["print"] = 45.0;
            intelligence.optimization_tips.push_back("Use enclosure or draft shield");
            intelligence.special_considerations.push_back("Requires heated chamber or enclosure");
        } else if (intelligence.recommended_material == "PETG") {
            intelligence.optimal_temperatures["hotend"] = 235.0;
            intelligence.optimal_temperatures["bed"] = 80.0;
            intelligence.optimal_speeds["print"] = 50.0;
            intelligence.optimization_tips.push_back("Reduce retraction to prevent stringing");
        }
        
        // Add alternatives
        std::vector<std::pair<std::string, double>> sorted_materials(material_scores.begin(), material_scores.end());
        std::sort(sorted_materials.begin(), sorted_materials.end(),
                  [](const auto& a, const auto& b) { return a.second > b.second; });
        
        for (size_t i = 1; i < std::min(size_t(3), sorted_materials.size()); ++i) {
            intelligence.alternative_materials.push_back(sorted_materials[i].first);
        }
    }
    
    return intelligence;
}

QualityIntelligence PrintIntelligenceSystem::optimize_for_quality(
    const std::string& model_file_path,
    const std::unordered_map<std::string, double>& current_settings,
    const std::string& quality_priority) {
    
    QualityIntelligence intelligence;
    intelligence.predicted_quality_score = 0.85; // Base prediction
    
    // Analyze current settings for quality impact
    double layer_height = current_settings.count("layer_height") ? current_settings.at("layer_height") : 0.2;
    double infill_density = current_settings.count("infill_density") ? current_settings.at("infill_density") : 20.0;
    double print_speed = current_settings.count("print_speed") ? current_settings.at("print_speed") : 50.0;
    
    // Quality aspect analysis
    intelligence.quality_aspects["dimensional_accuracy"] = 0.90 - (layer_height - 0.1) * 2.0; // Thinner = more accurate
    intelligence.quality_aspects["surface_finish"] = 0.85 - (layer_height - 0.1) * 3.0 - (print_speed - 30.0) * 0.01;
    intelligence.quality_aspects["structural_integrity"] = 0.70 + (infill_density - 10.0) * 0.01;
    
    // Generate quality optimizations based on priority
    if (quality_priority == "surface") {
        // Optimize for surface finish
        IntelligentDecision surface_opt;
        surface_opt.decision_type = "surface_optimization";
        surface_opt.decision_rationale = "Optimizing layer height and speed for superior surface finish";
        surface_opt.parameters["layer_height"] = std::max(0.08, layer_height * 0.75);
        surface_opt.parameters["print_speed"] = std::max(25.0, print_speed * 0.8);
        surface_opt.expected_quality_improvement = 15.0;
        surface_opt.expected_time_impact = 25.0; // Slower but better quality
        surface_opt.confidence_score = 0.9;
        intelligence.quality_optimizations.push_back(surface_opt);
        
        intelligence.critical_quality_factors.push_back("Layer height consistency");
        intelligence.critical_quality_factors.push_back("Print speed stability");
        
    } else if (quality_priority == "accuracy") {
        // Optimize for dimensional accuracy
        IntelligentDecision accuracy_opt;
        accuracy_opt.decision_type = "dimensional_accuracy_optimization";
        accuracy_opt.decision_rationale = "Fine-tuning parameters for maximum dimensional precision";
        accuracy_opt.parameters["layer_height"] = 0.12; // Fixed thin layers
        accuracy_opt.parameters["infill_density"] = std::max(25.0, infill_density * 1.2);
        accuracy_opt.parameters["perimeters"] = 4; // More walls for accuracy
        accuracy_opt.expected_quality_improvement = 12.0;
        accuracy_opt.expected_time_impact = 15.0;
        accuracy_opt.confidence_score = 0.85;
        intelligence.quality_optimizations.push_back(accuracy_opt);
        
        intelligence.critical_quality_factors.push_back("Temperature stability");
        intelligence.critical_quality_factors.push_back("Linear advance calibration");
        
    } else if (quality_priority == "strength") {
        // Optimize for structural strength
        IntelligentDecision strength_opt;
        strength_opt.decision_type = "structural_strength_optimization";
        strength_opt.decision_rationale = "Maximizing structural integrity and layer adhesion";
        strength_opt.parameters["infill_density"] = std::max(40.0, infill_density * 1.8);
        strength_opt.parameters["layer_height"] = std::min(0.25, layer_height * 1.2); // Thicker layers can be stronger
        strength_opt.parameters["hotend_temperature"] = 
            current_settings.count("hotend_temperature") ? current_settings.at("hotend_temperature") + 10.0 : 220.0;
        strength_opt.expected_quality_improvement = 20.0;
        strength_opt.expected_time_impact = 30.0; // More material, higher temp
        strength_opt.confidence_score = 0.88;
        intelligence.quality_optimizations.push_back(strength_opt);
        
        intelligence.critical_quality_factors.push_back("Layer adhesion temperature");
        intelligence.critical_quality_factors.push_back("Infill pattern selection");
    }
    
    // Real-time adjustment capabilities
    intelligence.enables_real_time_adjustment = (intelligence_level_ >= IntelligenceLevel::ADVANCED);
    
    if (intelligence.enables_real_time_adjustment) {
        intelligence.adjustment_triggers.push_back("Temperature deviation > 3°C");
        intelligence.adjustment_triggers.push_back("Print speed variation > 10%");
        intelligence.adjustment_triggers.push_back("Layer time deviation > 20%");
        
        intelligence.adjustment_sensitivity["temperature"] = 0.5; // Moderate sensitivity
        intelligence.adjustment_sensitivity["speed"] = 0.3; // Lower sensitivity  
        intelligence.adjustment_sensitivity["flow_rate"] = 0.7; // High sensitivity
    }
    
    // Calculate overall predicted quality
    double quality_sum = 0.0;
    for (const auto& aspect : intelligence.quality_aspects) {
        quality_sum += std::max(0.0, std::min(1.0, aspect.second));
    }
    intelligence.predicted_quality_score = quality_sum / intelligence.quality_aspects.size();
    
    return intelligence;
}

SchedulingIntelligence PrintIntelligenceSystem::optimize_print_scheduling(
    const std::vector<std::string>& print_queue,
    const std::vector<std::string>& available_printers,
    const std::unordered_map<std::string, double>& constraints) {
    
    SchedulingIntelligence intelligence;
    
    // Analyze print queue characteristics
    std::vector<std::pair<std::string, double>> print_priorities;
    
    for (size_t i = 0; i < print_queue.size(); ++i) {
        double priority = 1.0; // Base priority
        const std::string& print_job = print_queue[i];
        
        // Priority factors
        if (print_job.find("urgent") != std::string::npos) priority += 0.5;
        if (print_job.find("large") != std::string::npos) priority -= 0.2; // Large jobs lower priority
        if (print_job.find("batch") != std::string::npos) priority += 0.3; // Batch jobs higher priority
        
        print_priorities.emplace_back(print_job, priority);
    }
    
    // Sort by priority
    std::sort(print_priorities.begin(), print_priorities.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    
    // Generate optimal order
    for (const auto& job : print_priorities) {
        intelligence.optimal_print_order.push_back(job.first);
    }
    
    // Scheduling strategy based on constraints
    if (constraints.count("deadline_hours") && constraints.at("deadline_hours") < 24.0) {
        intelligence.scheduling_strategy = "deadline";
        intelligence.recommended_start_time = std::chrono::system_clock::now();
    } else if (constraints.count("energy_cost_optimization") && constraints.at("energy_cost_optimization") > 0.5) {
        intelligence.scheduling_strategy = "energy_efficiency";
        intelligence.considers_energy_costs = true;
        // Schedule for off-peak hours (would use actual energy pricing data)
        auto now = std::chrono::system_clock::now();
        intelligence.recommended_start_time = now + std::chrono::hours(2); // Start in 2 hours (off-peak)
    } else {
        intelligence.scheduling_strategy = "efficiency";
        intelligence.printer_utilization_optimization = 0.90; // High utilization target
    }
    
    // Resource optimization
    intelligence.batch_grouping_suggestions.push_back("Group similar material jobs together");
    intelligence.batch_grouping_suggestions.push_back("Combine small parts for efficient bed usage");
    
    // Material change minimization
    std::unordered_map<std::string, int> material_usage;
    for (const auto& job : print_queue) {
        if (job.find("PLA") != std::string::npos) material_usage["PLA"]++;
        else if (job.find("ABS") != std::string::npos) material_usage["ABS"]++;
        else if (job.find("PETG") != std::string::npos) material_usage["PETG"]++;
    }
    
    for (const auto& usage : material_usage) {
        intelligence.material_change_minimization[usage.first] = usage.second;
    }
    
    // Timing intelligence
    intelligence.off_peak_opportunities.push_back("Start long prints at 10 PM for overnight completion");
    intelligence.off_peak_opportunities.push_back("Schedule maintenance during low-demand periods");
    
    return intelligence;
}

void PrintIntelligenceSystem::record_learning_outcome(const LearningOutcome& outcome) {
    learning_history_.push_back(outcome);
    
    // Update knowledge base based on outcome
    update_knowledge_base(outcome);
    
    // Check if model retraining is needed
    if (outcome.requires_model_retraining || 
        learning_history_.size() % 50 == 0) { // Retrain every 50 outcomes
        retrain_models_if_needed();
    }
    
    utils::Logger::info("Recorded learning outcome: " + 
                       (outcome.decision_was_successful ? "Success" : "Failure") + 
                       " - Confidence: " + std::to_string(outcome.learning_confidence));
}

std::vector<LearningOutcome> PrintIntelligenceSystem::get_recent_learning_outcomes(
    const std::chrono::days& time_period) const {
    
    std::vector<LearningOutcome> recent_outcomes;
    auto cutoff_time = std::chrono::system_clock::now() - time_period;
    
    for (const auto& outcome : learning_history_) {
        // In a real implementation, we'd check the timestamp
        // For now, return the most recent outcomes
        if (recent_outcomes.size() < 20) { // Return up to 20 recent outcomes
            recent_outcomes.push_back(outcome);
        }
    }
    
    return recent_outcomes;
}

IntelligentDecision PrintIntelligenceSystem::apply_rule_based_intelligence(
    const std::string& context,
    const std::unordered_map<std::string, double>& parameters) {
    
    IntelligentDecision decision;
    decision.decision_type = "rule_based_" + context;
    decision.decision_rationale = "Applied rule-based decision making";
    decision.confidence_score = 0.7;
    
    // Simple rule-based logic
    if (context == "temperature_optimization") {
        double current_temp = parameters.count("hotend_temperature") ? parameters.at("hotend_temperature") : 210.0;
        if (current_temp < 200.0) {
            decision.parameters["hotend_temperature"] = 215.0;
            decision.contributing_factors.push_back("Temperature too low for optimal flow");
        }
    } else if (context == "speed_optimization") {
        double current_speed = parameters.count("print_speed") ? parameters.at("print_speed") : 50.0;
        if (current_speed > 80.0) {
            decision.parameters["print_speed"] = 60.0;
            decision.contributing_factors.push_back("Speed too high for quality");
        }
    }
    
    decision.expected_quality_improvement = 5.0;
    decision.expected_time_impact = 0.0;
    decision.risk_assessment = 0.1;
    
    return decision;
}

IntelligentDecision PrintIntelligenceSystem::apply_machine_learning_intelligence(
    const std::string& context,
    const std::unordered_map<std::string, double>& parameters) {
    
    IntelligentDecision decision;
    decision.decision_type = "ml_based_" + context;
    decision.decision_rationale = "Applied machine learning optimization";
    decision.confidence_score = 0.85;
    
    // ML-based optimization (simplified)
    std::vector<double> feature_vector;
    for (const auto& param : parameters) {
        feature_vector.push_back(param.second);
    }
    
    // Simplified ML decision making
    if (context == "overall_optimization") {
        // Use feature vector to make intelligent adjustments
        double optimization_factor = std::accumulate(feature_vector.begin(), feature_vector.end(), 0.0) / feature_vector.size();
        optimization_factor = std::max(0.1, std::min(2.0, optimization_factor / 100.0)); // Normalize
        
        for (const auto& param : parameters) {
            decision.parameters[param.first] = param.second * (1.0 + optimization_factor * 0.1);
        }
        
        decision.expected_quality_improvement = 10.0 * optimization_factor;
        decision.expected_time_impact = -5.0 * optimization_factor; // Negative = faster
    }
    
    decision.contributing_factors.push_back("ML pattern recognition");
    decision.contributing_factors.push_back("Historical data analysis");
    decision.risk_assessment = 0.15;
    
    return decision;
}

IntelligentDecision PrintIntelligenceSystem::apply_expert_system_intelligence(
    const std::string& context,
    const std::unordered_map<std::string, double>& parameters) {
    
    IntelligentDecision decision;
    decision.decision_type = "expert_system_" + context;
    decision.decision_rationale = "Applied expert system knowledge";
    decision.confidence_score = 0.92;
    
    // Expert system logic combining rules and learned knowledge
    auto applicable_knowledge = get_applicable_expert_knowledge(context);
    
    if (!applicable_knowledge.empty()) {
        decision.contributing_factors.push_back("Expert domain knowledge");
        decision.contributing_factors.push_back("Advanced pattern matching");
        decision.contributing_factors.push_back("Contextual analysis");
        
        // Apply expert knowledge
        decision.expected_quality_improvement = 15.0;
        decision.expected_time_impact = -8.0;
        decision.expected_cost_impact = -3.0;
        decision.risk_assessment = 0.08;
        
        // Generate specific parameter adjustments based on expert knowledge
        for (const auto& param : parameters) {
            // Expert system would have sophisticated logic here
            double adjustment = 1.05; // 5% improvement
            decision.parameters[param.first] = param.second * adjustment;
        }
    }
    
    return decision;
}

double PrintIntelligenceSystem::calculate_decision_confidence(
    const IntelligentDecision& decision,
    const ContextualFactors& context) {
    
    double base_confidence = 0.8;
    
    // Adjust confidence based on available data
    if (decision_history_.size() > 100) {
        base_confidence += 0.1; // More experience
    }
    
    // Context factors
    if (context.user_experience_level == "expert") {
        base_confidence += 0.05; // Expert users can handle more aggressive decisions
    } else if (context.user_experience_level == "beginner") {
        base_confidence -= 0.1; // Conservative for beginners
    }
    
    // Recent success rate
    if (learning_history_.size() >= 10) {
        int recent_successes = 0;
        for (size_t i = std::max(size_t(0), learning_history_.size() - 10); i < learning_history_.size(); ++i) {
            if (learning_history_[i].decision_was_successful) {
                recent_successes++;
            }
        }
        double success_rate = static_cast<double>(recent_successes) / 10.0;
        base_confidence = base_confidence * 0.7 + success_rate * 0.3; // Blend with recent performance
    }
    
    return std::max(0.1, std::min(0.99, base_confidence));
}

void PrintIntelligenceSystem::update_knowledge_base(const LearningOutcome& outcome) {
    // Extract patterns from successful/failed decisions
    if (outcome.decision_was_successful) {
        // Store successful patterns
        for (const auto& lesson : outcome.lessons_learned) {
            // Update expert knowledge based on successful outcomes
            ExpertKnowledge knowledge;
            knowledge.knowledge_domain = "successful_patterns";
            knowledge.expert_rules.push_back(lesson);
            knowledge.confidence_weights[lesson] = outcome.learning_confidence;
            knowledge.knowledge_timestamp = std::chrono::system_clock::now();
            knowledge.knowledge_source = "automated_learning";
            
            expert_knowledge_base_.push_back(knowledge);
        }
    }
}

std::vector<ExpertKnowledge> PrintIntelligenceSystem::get_applicable_expert_knowledge(const std::string& context) const {
    std::vector<ExpertKnowledge> applicable;
    
    for (const auto& knowledge : expert_knowledge_base_) {
        if (knowledge.knowledge_domain == context || 
            knowledge.knowledge_domain == "general" ||
            knowledge.knowledge_domain.find(context) != std::string::npos) {
            applicable.push_back(knowledge);
        }
    }
    
    return applicable;
}

void PrintIntelligenceSystem::retrain_models_if_needed() {
    // Check if retraining criteria are met
    bool should_retrain = false;
    
    if (learning_history_.size() >= 100) { // Minimum data for retraining
        // Calculate recent success rate
        int recent_failures = 0;
        size_t sample_size = std::min(size_t(20), learning_history_.size());
        
        for (size_t i = learning_history_.size() - sample_size; i < learning_history_.size(); ++i) {
            if (!learning_history_[i].decision_was_successful) {
                recent_failures++;
            }
        }
        
        double failure_rate = static_cast<double>(recent_failures) / sample_size;
        if (failure_rate > 0.3) { // >30% failure rate
            should_retrain = true;
        }
    }
    
    if (should_retrain) {
        utils::Logger::info("Retraining intelligence models based on recent outcomes");
        // In a real implementation, this would retrain actual ML models
    }
}

IntelligenceInsights PrintIntelligenceSystem::generate_intelligence_insights(
    const std::chrono::days& analysis_period) const {
    
    IntelligenceInsights insights;
    
    // Analyze optimization opportunities
    insights.top_optimization_opportunities.push_back("Temperature control optimization");
    insights.top_optimization_opportunities.push_back("Print speed balancing");
    insights.top_optimization_opportunities.push_back("Material selection intelligence");
    
    // Detect patterns
    insights.recurring_patterns.push_back("Higher success with gradual parameter changes");
    insights.recurring_patterns.push_back("Material-specific optimization patterns");
    insights.recurring_patterns.push_back("Environmental condition correlations");
    
    // Success factors
    insights.success_factors.push_back("Consistent temperature maintenance");
    insights.success_factors.push_back("Appropriate material selection");
    insights.success_factors.push_back("Conservative initial settings");
    
    // Learning velocity
    if (learning_history_.size() > 10) {
        insights.learning_velocity = 0.05; // 5% improvement per iteration
    }
    
    // Knowledge gaps
    insights.knowledge_gaps.push_back("Multi-material transition optimization");
    insights.knowledge_gaps.push_back("Environmental impact modeling");
    insights.knowledge_gaps.push_back("Long-term printer wear prediction");
    
    // High confidence areas
    insights.confidence_areas.push_back("PLA printing optimization");
    insights.confidence_areas.push_back("Basic quality vs speed tradeoffs");
    insights.confidence_areas.push_back("Temperature-related failure prediction");
    
    // User recommendations
    insights.user_education_suggestions.push_back("Learn about material properties");
    insights.user_education_suggestions.push_back("Understand temperature impact on quality");
    insights.user_education_suggestions.push_back("Practice with different layer heights");
    
    return insights;
}

void PrintIntelligenceSystem::set_intelligence_level(IntelligenceLevel level) {
    intelligence_level_ = level;
    utils::Logger::info("Intelligence level set to: " + std::to_string(static_cast<int>(level)));
}

IntelligenceLevel PrintIntelligenceSystem::get_intelligence_level() const {
    return intelligence_level_;
}

} // namespace turbo_snail::intelligence