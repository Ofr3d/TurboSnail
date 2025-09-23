/**
 * @file testing_scenarios.hpp
 * @brief Comprehensive user testing scenarios for TurboSnail UAT
 *
 * This file defines detailed testing scenarios for different user personas
 * and workflows, including first-time onboarding, common tasks, and edge cases.
 */

#pragma once

#include "user_acceptance_testing.hpp"
#include <vector>
#include <map>
#include <string>

namespace turbo_snail {
namespace uat {

/**
 * Scenario categories for organized testing
 */
enum class ScenarioCategory {
    ONBOARDING,           // First-time user experience
    BASIC_WORKFLOW,       // Core slicing functionality
    ADVANCED_FEATURES,    // Expert-level features
    MULTI_MATERIAL,       // Multi-material printing
    BATCH_PRODUCTION,     // Batch processing
    ERROR_HANDLING,       // Error recovery and troubleshooting
    PERFORMANCE_TESTING,  // Performance and scalability
    ACCESSIBILITY,        // Accessibility and inclusive design
    INTEGRATION,          // Integration with other tools
    ENTERPRISE,           // Enterprise-specific workflows
    EDUCATIONAL           // Educational use cases
};

/**
 * Scenario difficulty levels
 */
enum class ScenarioDifficulty {
    BEGINNER,             // Easy, straightforward tasks
    INTERMEDIATE,         // Moderate complexity
    ADVANCED,             // Complex tasks requiring expertise
    EXPERT                // Highly complex, edge cases
};

/**
 * Detailed testing scenario with comprehensive validation
 */
struct DetailedTestingScenario {
    std::string scenario_id;
    std::string name;
    std::string description;
    ScenarioCategory category;
    ScenarioDifficulty difficulty;
    UserPersona target_persona;
    int estimated_duration_minutes;

    // Prerequisites
    std::vector<std::string> system_requirements;
    std::vector<std::string> user_skills_required;
    std::vector<std::string> test_data_needed;

    // Step-by-step procedure
    std::vector<std::string> setup_steps;
    std::vector<std::string> execution_steps;
    std::vector<std::string> cleanup_steps;

    // Success criteria
    std::vector<std::string> must_pass_criteria;
    std::vector<std::string> should_pass_criteria;
    std::vector<std::string> could_pass_criteria;

    // Failure conditions
    std::vector<std::string> critical_failures;
    std::vector<std::string> non_critical_failures;

    // Data collection points
    std::vector<std::string> metrics_to_collect;
    std::vector<std::string> user_feedback_points;
    std::vector<std::string> observation_points;

    // Expected outcomes
    std::string primary_success_outcome;
    std::vector<std::string> secondary_outcomes;
    std::vector<std::string> alternative_paths;

    // Dependencies
    std::vector<std::string> dependent_scenarios;
    std::vector<std::string> prerequisite_scenarios;

    // Notes and considerations
    std::vector<std::string> special_considerations;
    std::vector<std::string> common_mistakes;
    std::vector<std::string> troubleshooting_steps;
};

/**
 * Scenario collection and management
 */
class TestingScenarioManager {
public:
    TestingScenarioManager();
    ~TestingScenarioManager();

    // Scenario discovery and selection
    std::vector<DetailedTestingScenario> get_all_scenarios() const;
    std::vector<DetailedTestingScenario> get_scenarios_by_category(ScenarioCategory category) const;
    std::vector<DetailedTestingScenario> get_scenarios_by_persona(UserPersona persona) const;
    std::vector<DetailedTestingScenario> get_scenarios_by_difficulty(ScenarioDifficulty difficulty) const;

    DetailedTestingScenario get_scenario(const std::string& scenario_id) const;

    // Scenario execution
    bool execute_scenario(const std::string& session_id, const std::string& scenario_id);
    bool validate_scenario_completion(const std::string& session_id, const std::string& scenario_id);
    std::map<std::string, bool> get_scenario_results(const std::string& session_id) const;

    // Scenario customization
    DetailedTestingScenario customize_scenario(const std::string& scenario_id,
                                             const std::map<std::string, std::string>& customizations);
    std::vector<DetailedTestingScenario> generate_persona_specific_scenarios(UserPersona persona) const;

    // Scenario analytics
    std::map<std::string, double> calculate_scenario_success_rates() const;
    std::vector<std::string> identify_problematic_scenarios() const;
    std::vector<std::string> recommend_scenario_improvements() const;

private:
    std::map<std::string, DetailedTestingScenario> scenarios_;

    void initialize_onboarding_scenarios();
    void initialize_basic_workflow_scenarios();
    void initialize_advanced_feature_scenarios();
    void initialize_multi_material_scenarios();
    void initialize_batch_production_scenarios();
    void initialize_error_handling_scenarios();
    void initialize_performance_scenarios();
    void initialize_accessibility_scenarios();
    void initialize_integration_scenarios();
    void initialize_enterprise_scenarios();
    void initialize_educational_scenarios();

    // Helper methods
    std::string generate_scenario_id(ScenarioCategory category, const std::string& name) const;
    bool validate_scenario_prerequisites(const DetailedTestingScenario& scenario) const;
    std::vector<std::string> get_required_test_data(const DetailedTestingScenario& scenario) const;
};

/**
 * Pre-defined scenario collections for different testing phases
 */
class ScenarioCollections {
public:
    // Beta testing scenarios
    static std::vector<DetailedTestingScenario> get_beta_testing_scenarios();

    // Release candidate scenarios
    static std::vector<DetailedTestingScenario> get_release_candidate_scenarios();

    // Persona-specific collections
    static std::vector<DetailedTestingScenario> get_beginner_scenarios();
    static std::vector<DetailedTestingScenario> get_professional_scenarios();
    static std::vector<DetailedTestingScenario> get_enterprise_scenarios();
    static std::vector<DetailedTestingScenario> get_educational_scenarios();

    // Feature-specific collections
    static std::vector<DetailedTestingScenario> get_core_functionality_scenarios();
    static std::vector<DetailedTestingScenario> get_advanced_features_scenarios();
    static std::vector<DetailedTestingScenario> get_performance_scenarios();

    // Regression testing scenarios
    static std::vector<DetailedTestingScenario> get_regression_scenarios();

    // Smoke testing scenarios
    static std::vector<DetailedTestingScenario> get_smoke_test_scenarios();

private:
    ScenarioCollections() = delete; // Static class
};

/**
 * Scenario execution engine
 */
class ScenarioExecutor {
public:
    ScenarioExecutor(UserAcceptanceTesting& uat);
    ~ScenarioExecutor();

    // Scenario execution
    bool start_scenario(const std::string& session_id, const std::string& scenario_id);
    bool execute_step(const std::string& session_id, const std::string& scenario_id, int step_index);
    bool complete_scenario(const std::string& session_id, const std::string& scenario_id);
    void abort_scenario(const std::string& session_id, const std::string& scenario_id);

    // Progress tracking
    double get_scenario_progress(const std::string& session_id, const std::string& scenario_id) const;
    int get_current_step(const std::string& session_id, const std::string& scenario_id) const;
    std::vector<std::string> get_completed_steps(const std::string& session_id, const std::string& scenario_id) const;

    // Validation
    bool validate_step_completion(const std::string& session_id, const std::string& scenario_id, int step_index);
    std::map<std::string, bool> get_validation_results(const std::string& session_id, const std::string& scenario_id) const;

    // Error handling
    void handle_scenario_error(const std::string& session_id, const std::string& scenario_id,
                              const std::string& error_message, const std::string& context);
    std::vector<std::string> get_scenario_errors(const std::string& session_id, const std::string& scenario_id) const;

private:
    UserAcceptanceTesting& uat_;
    std::map<std::string, int> current_steps_; // session_scenario_id -> current_step
    std::map<std::string, std::vector<std::string>> completed_steps_;
    std::map<std::string, std::vector<std::string>> scenario_errors_;

    std::string generate_session_scenario_key(const std::string& session_id, const std::string& scenario_id) const;
    bool validate_prerequisites(const std::string& session_id, const DetailedTestingScenario& scenario);
    void record_step_metrics(const std::string& session_id, const std::string& scenario_id, int step_index);
    void trigger_step_validation(const std::string& session_id, const std::string& scenario_id, int step_index);
};

/**
 * Scenario validation framework
 */
class ScenarioValidator {
public:
    ScenarioValidator();
    ~ScenarioValidator();

    // Validation criteria
    void add_validation_criteria(const std::string& scenario_id, const std::string& criteria,
                                bool is_critical = false);
    void remove_validation_criteria(const std::string& scenario_id, const std::string& criteria);
    std::vector<std::string> get_validation_criteria(const std::string& scenario_id) const;

    // Validation execution
    std::map<std::string, bool> validate_scenario(const std::string& session_id, const std::string& scenario_id);
    bool validate_single_criteria(const std::string& session_id, const std::string& scenario_id,
                                 const std::string& criteria);
    double calculate_scenario_score(const std::string& session_id, const std::string& scenario_id) const;

    // Validation reporting
    std::string generate_validation_report(const std::string& session_id, const std::string& scenario_id) const;
    std::vector<std::string> identify_validation_failures(const std::string& session_id, const std::string& scenario_id) const;

    // Validation customization
    void set_validation_threshold(const std::string& scenario_id, double threshold);
    double get_validation_threshold(const std::string& scenario_id) const;

private:
    std::map<std::string, std::vector<std::pair<std::string, bool>>> validation_criteria_; // scenario_id -> (criteria, is_critical)
    std::map<std::string, double> validation_thresholds_; // scenario_id -> threshold

    std::map<std::string, bool> execute_validation_checks(const std::string& session_id,
                                                         const std::string& scenario_id);
    bool validate_system_state(const std::string& session_id, const std::string& criteria);
    bool validate_user_actions(const std::string& session_id, const std::string& criteria);
    bool validate_output_quality(const std::string& session_id, const std::string& criteria);
    bool validate_performance_metrics(const std::string& session_id, const std::string& criteria);
};

/**
 * Real-world workflow testing
 */
class WorkflowTesting {
public:
    WorkflowTesting(UserAcceptanceTesting& uat);
    ~WorkflowTesting();

    // Workflow execution
    std::string start_workflow(const std::string& session_id, const std::string& workflow_id);
    bool execute_workflow_step(const std::string& session_id, const std::string& workflow_id,
                               const std::string& step_name);
    bool complete_workflow(const std::string& session_id, const std::string& workflow_id);

    // Workflow validation
    bool validate_workflow_completion(const std::string& session_id, const std::string& workflow_id);
    double calculate_workflow_efficiency(const std::string& session_id, const std::string& workflow_id) const;
    std::vector<std::string> get_workflow_insights(const std::string& session_id, const std::string& workflow_id) const;

    // Workflow customization
    UsageWorkflow customize_workflow(const std::string& workflow_id,
                                   const std::map<std::string, std::string>& modifications);
    std::vector<UsageWorkflow> generate_persona_workflows(UserPersona persona) const;

private:
    UserAcceptanceTesting& uat_;
    std::map<std::string, std::vector<std::string>> active_workflows_;

    void record_workflow_metrics(const std::string& session_id, const std::string& workflow_id);
    void analyze_workflow_patterns(const std::string& session_id, const std::string& workflow_id);
    std::vector<std::string> identify_workflow_optimizations(const std::string& session_id,
                                                            const std::string& workflow_id) const;
};

} // namespace uat
} // namespace turbo_snail