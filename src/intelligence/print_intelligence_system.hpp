#ifndef TURBO_SNAIL_PRINT_INTELLIGENCE_SYSTEM_HPP
#define TURBO_SNAIL_PRINT_INTELLIGENCE_SYSTEM_HPP

#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail::intelligence {

/**
 * @brief Comprehensive print intelligence system for automated optimization and decision making
 * 
 * Features:
 * - Intelligent material selection and optimization
 * - Automated quality control and adaptive corrections
 * - Smart printer scheduling and job queue management  
 * - Contextual learning from print outcomes
 * - Expert system for complex decision making
 * - Integration with IoT sensors and external data sources
 */
class PrintIntelligenceSystem {
public:
    enum class IntelligenceLevel {
        BASIC,          // Rule-based decisions only
        INTERMEDIATE,   // Basic ML with pattern recognition
        ADVANCED,       // Deep learning with predictive modeling
        EXPERT,         // Full AI with continuous learning
        AUTONOMOUS      // Self-optimizing with minimal human input
    };

    struct IntelligentDecision {
        std::string decision_type;                   // "material_selection", "parameter_tuning", etc.
        std::string decision_rationale;              // Why this decision was made
        std::unordered_map<std::string, double> parameters; // Specific parameter values
        double confidence_score = 0.9;               // 0-1, how confident in this decision
        std::vector<std::string> contributing_factors; // What influenced this decision
        
        // Impact assessment
        double expected_quality_improvement = 0.0;   // % improvement expected
        double expected_time_impact = 0.0;           // % change in print time
        double expected_cost_impact = 0.0;           // % change in material cost
        double risk_assessment = 0.1;                // 0-1, risk of this decision
        
        // Validation and feedback
        bool requires_validation = false;            // Needs testing before full implementation
        std::string validation_method;               // How to validate this decision
        std::chrono::system_clock::time_point decision_timestamp;
    };

    struct MaterialIntelligence {
        std::string recommended_material;
        std::string material_rationale;              // Why this material was chosen
        std::vector<std::string> alternative_materials; // Other suitable options
        
        // Material-specific optimizations
        std::unordered_map<std::string, double> optimal_temperatures; // Hotend, bed, chamber
        std::unordered_map<std::string, double> optimal_speeds;       // Print, travel speeds
        std::vector<std::string> special_considerations;              // Unique handling needs
        
        // Compatibility analysis
        double printer_compatibility_score = 1.0;    // 0-1, how well printer handles this material
        double model_suitability_score = 1.0;        // 0-1, how suitable for this model
        std::vector<std::string> potential_issues;    // Possible problems with this material
        std::vector<std::string> optimization_tips;   // How to get best results
    };

    struct QualityIntelligence {
        double predicted_quality_score = 0.95;       // 0-1, expected overall quality
        std::unordered_map<std::string, double> quality_aspects; // Aspect -> score
        
        // Quality optimization strategies
        std::vector<IntelligentDecision> quality_optimizations; // Decisions to improve quality
        std::vector<std::string> critical_quality_factors;     // What most affects quality
        std::vector<std::string> quality_monitoring_points;    // When to check quality
        
        // Adaptive quality control
        bool enables_real_time_adjustment = true;    // Can adjust during print
        std::vector<std::string> adjustment_triggers; // When to make adjustments
        std::unordered_map<std::string, double> adjustment_sensitivity; // How much to adjust
    };

    struct SchedulingIntelligence {
        std::vector<std::string> optimal_print_order; // Best order to print multiple jobs
        std::chrono::system_clock::time_point recommended_start_time;
        std::string scheduling_strategy;              // "efficiency", "deadline", "quality"
        
        // Resource optimization
        double printer_utilization_optimization = 0.85; // Target utilization level
        std::vector<std::string> batch_grouping_suggestions; // How to group jobs
        std::unordered_map<std::string, int> material_change_minimization; // Reduce changes
        
        // Timing intelligence
        std::vector<std::chrono::system_clock::time_point> maintenance_windows; // When to do maintenance
        std::vector<std::string> off_peak_opportunities; // When to run long jobs
        bool considers_energy_costs = true;           // Optimize for electricity rates
    };

    static PrintIntelligenceSystem& instance();

    // Core intelligence capabilities
    IntelligentDecision make_intelligent_decision(
        const std::string& decision_context,         // What kind of decision needed
        const std::unordered_map<std::string, double>& current_parameters,
        const std::string& optimization_objective = "balanced"
    );

    MaterialIntelligence recommend_optimal_material(
        const std::string& model_file_path,
        const std::vector<std::string>& available_materials,
        const std::string& application_purpose = "general", // "prototype", "production", "artistic"
        const std::unordered_map<std::string, double>& constraints = {} // Budget, time, etc.
    );

    QualityIntelligence optimize_for_quality(
        const std::string& model_file_path,
        const std::unordered_map<std::string, double>& current_settings,
        const std::string& quality_priority = "balanced" // "surface", "accuracy", "strength"
    );

    SchedulingIntelligence optimize_print_scheduling(
        const std::vector<std::string>& print_queue,
        const std::vector<std::string>& available_printers,
        const std::unordered_map<std::string, double>& constraints
    );

    // Learning and adaptation
    struct LearningOutcome {
        std::string original_decision_id;
        bool decision_was_successful = true;
        std::unordered_map<std::string, double> actual_outcomes; // Quality, time, cost, etc.
        std::vector<std::string> lessons_learned;
        double learning_confidence = 0.9;            // How confident in these lessons
        
        // Adaptive responses
        std::vector<IntelligentDecision> future_adjustments; // Changes for similar situations
        std::vector<std::string> knowledge_updates;  // Updates to knowledge base
        bool requires_model_retraining = false;      // Should retrain ML models
    };

    void record_learning_outcome(const LearningOutcome& outcome);
    
    std::vector<LearningOutcome> get_recent_learning_outcomes(
        const std::chrono::days& time_period = std::chrono::days{7}
    ) const;

    // Expert system integration
    struct ExpertKnowledge {
        std::string knowledge_domain;                // "materials", "geometry", "troubleshooting"
        std::vector<std::string> expert_rules;       // Human expert knowledge
        std::unordered_map<std::string, double> confidence_weights; // How much to trust each rule
        std::chrono::system_clock::time_point knowledge_timestamp;
        std::string knowledge_source;                // Who provided this knowledge
    };

    void add_expert_knowledge(const ExpertKnowledge& knowledge);
    void update_expert_knowledge(const std::string& domain, const ExpertKnowledge& updated_knowledge);
    std::vector<ExpertKnowledge> get_applicable_expert_knowledge(const std::string& context) const;

    // Context awareness
    struct ContextualFactors {
        // Environmental context
        std::unordered_map<std::string, double> environmental_conditions; // Temperature, humidity, etc.
        std::string time_of_day;                     // "morning", "afternoon", "night"
        std::string day_of_week;                     // For scheduling optimization
        
        // Operational context  
        std::string printer_condition;               // "excellent", "good", "needs_maintenance"
        int recent_print_failures = 0;               // Number of recent failures
        double material_inventory_levels = 1.0;     // How much material available
        
        // User context
        std::string user_experience_level;           // "beginner", "intermediate", "expert"
        std::string user_priorities;                 // "speed", "quality", "cost", "learning"
        std::vector<std::string> user_constraints;   // Time, budget, material limitations
    };

    void update_contextual_factors(const ContextualFactors& context);
    ContextualFactors get_current_context() const;

    // Automated optimization
    struct ContinuousOptimization {
        bool auto_optimization_enabled = true;       // Enable continuous optimization
        double optimization_aggressiveness = 0.5;    // 0-1, how aggressive to be
        std::vector<std::string> optimization_domains; // What areas to optimize
        
        // Optimization results
        std::vector<IntelligentDecision> recent_optimizations; // Recent optimization decisions
        double cumulative_improvement_percent = 0.0;  // Total improvement achieved
        std::chrono::system_clock::time_point last_optimization;
        
        // Safety and constraints
        std::vector<std::string> optimization_boundaries; // What not to change
        double safety_margin = 0.1;                  // Safety buffer for changes
        bool requires_approval_for_major_changes = true; // Ask user for big changes
    };

    ContinuousOptimization get_continuous_optimization_status() const;
    void configure_continuous_optimization(const ContinuousOptimization& config);

    // Integration with external intelligence
    struct ExternalIntelligence {
        std::string weather_api_integration;         // Weather data for environmental optimization
        std::string material_database_api;           // Material property databases
        std::string community_knowledge_api;         // Shared community knowledge
        std::string manufacturer_recommendation_api; // Printer/material manufacturer data
        
        bool use_cloud_intelligence = false;         // Leverage cloud-based AI
        std::string cloud_intelligence_endpoint;
        std::vector<std::string> data_sharing_permissions; // What data can be shared
    };

    void configure_external_intelligence(const ExternalIntelligence& config);
    ExternalIntelligence get_external_intelligence_config() const;

    // Intelligence reporting and insights
    struct IntelligenceInsights {
        // Performance insights
        std::vector<std::string> top_optimization_opportunities; // Best improvement areas
        std::vector<std::string> recurring_patterns;      // Patterns in decisions/outcomes
        std::vector<std::string> success_factors;         // What leads to good outcomes
        
        // Learning insights
        double learning_velocity = 0.02;             // How quickly system is improving
        std::vector<std::string> knowledge_gaps;     // Areas needing more data
        std::vector<std::string> confidence_areas;   // Areas where system is very confident
        
        // Recommendations for users
        std::vector<std::string> user_education_suggestions; // How user can improve
        std::vector<std::string> equipment_upgrade_suggestions; // Hardware improvements
        std::vector<std::string> process_improvement_suggestions; // Workflow improvements
    };

    IntelligenceInsights generate_intelligence_insights(
        const std::chrono::days& analysis_period = std::chrono::days{30}
    ) const;

    // Configuration and calibration
    void set_intelligence_level(IntelligenceLevel level);
    IntelligenceLevel get_intelligence_level() const;
    
    void calibrate_intelligence_system(
        const std::vector<std::pair<IntelligentDecision, LearningOutcome>>& calibration_data
    );

    // Data export and analysis
    void export_intelligence_report(const IntelligenceInsights& insights, const std::string& file_path) const;
    void export_decision_history(const std::string& file_path) const;
    std::string generate_intelligence_summary() const;

private:
    PrintIntelligenceSystem() = default;
    ~PrintIntelligenceSystem() = default;
    PrintIntelligenceSystem(const PrintIntelligenceSystem&) = delete;
    PrintIntelligenceSystem& operator=(const PrintIntelligenceSystem&) = delete;

    // Core intelligence algorithms
    IntelligentDecision apply_rule_based_intelligence(
        const std::string& context,
        const std::unordered_map<std::string, double>& parameters
    );
    
    IntelligentDecision apply_machine_learning_intelligence(
        const std::string& context,
        const std::unordered_map<std::string, double>& parameters
    );
    
    IntelligentDecision apply_expert_system_intelligence(
        const std::string& context,
        const std::unordered_map<std::string, double>& parameters
    );
    
    // Learning and knowledge management
    void update_knowledge_base(const LearningOutcome& outcome);
    double calculate_decision_confidence(const IntelligentDecision& decision, const ContextualFactors& context);
    void retrain_models_if_needed();
    
    // Context analysis
    ContextualFactors analyze_current_context() const;
    double calculate_context_similarity(const ContextualFactors& context1, const ContextualFactors& context2);
    
    // Decision optimization
    std::vector<IntelligentDecision> generate_decision_alternatives(
        const std::string& context,
        const std::unordered_map<std::string, double>& parameters
    );
    
    IntelligentDecision select_best_decision(const std::vector<IntelligentDecision>& alternatives);
    
    // Internal state
    IntelligenceLevel intelligence_level_ = IntelligenceLevel::INTERMEDIATE;
    ContextualFactors current_context_;
    std::vector<ExpertKnowledge> expert_knowledge_base_;
    std::vector<IntelligentDecision> decision_history_;
    std::vector<LearningOutcome> learning_history_;
    ContinuousOptimization optimization_config_;
    ExternalIntelligence external_intelligence_config_;
    
    // Cached intelligence data
    std::unordered_map<std::string, IntelligentDecision> decision_cache_;
    std::unordered_map<std::string, MaterialIntelligence> material_intelligence_cache_;
    IntelligenceInsights latest_insights_;
};

} // namespace turbo_snail::intelligence

#endif // TURBO_SNAIL_PRINT_INTELLIGENCE_SYSTEM_HPP