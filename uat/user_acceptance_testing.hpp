/**
 * @file user_acceptance_testing.hpp
 * @brief Comprehensive User Acceptance Testing framework for TurboSnail
 *
 * This framework validates TurboSnail's readiness for real users by testing
 * usability, workflows, and user satisfaction across different user personas.
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <map>
#include <unordered_map>
#include <functional>
#include <filesystem>

#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"
#include "../ui/imgui/gui_state.hpp"

namespace turbo_snail {
namespace uat {

/**
 * User Persona definitions for targeted testing
 */
enum class UserPersona {
    MAKER_HOBBYIST,      // Home 3D printing enthusiast
    PROFESSIONAL_USER,   // Professional using 3D printing for work
    ENTERPRISE_USER,     // Business/industrial user
    EDUCATOR,           // Teacher or educational institution
    BEGINNER,           // New to 3D printing
    EXPERT_USER,        // Experienced with multiple slicers
    STUDENT             // Learning 3D printing
};

/**
 * User experience metrics and satisfaction levels
 */
enum class SatisfactionLevel {
    VERY_SATISFIED,
    SATISFIED,
    NEUTRAL,
    DISSATISFIED,
    VERY_DISSATISFIED
};

/**
 * Task completion status for usability testing
 */
enum class TaskStatus {
    COMPLETED_SUCCESSFULLY,
    COMPLETED_WITH_DIFFICULTY,
    COMPLETED_WITH_HELP,
    FAILED,
    ABANDONED
};

/**
 * User persona profile with characteristics and needs
 */
struct UserProfile {
    UserPersona persona;
    std::string name;
    std::string description;
    std::vector<std::string> skills;
    std::vector<std::string> goals;
    std::vector<std::string> pain_points;
    std::vector<std::string> common_workflows;
    double experience_level; // 0.0 (beginner) to 1.0 (expert)
    std::string primary_use_case;
};

/**
 * User testing session information
 */
struct TestingSession {
    std::string session_id;
    UserPersona persona;
    std::string user_id;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::string version;
    std::map<std::string, std::string> environment_info;
    std::vector<std::string> tasks_attempted;
};

/**
 * Task completion metrics
 */
struct TaskMetrics {
    std::string task_id;
    std::string task_name;
    TaskStatus status;
    double completion_time_seconds;
    int error_count;
    int help_requests;
    std::vector<std::string> steps_taken;
    std::string difficulty_rating; // 1-5 scale
    std::vector<std::string> user_comments;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
};

/**
 * User feedback and satisfaction metrics
 */
struct UserFeedback {
    std::string session_id;
    SatisfactionLevel overall_satisfaction;
    double ease_of_use_rating; // 1-10 scale
    double feature_completeness_rating; // 1-10 scale
    double performance_rating; // 1-10 scale
    double likelihood_to_recommend; // 0-10 scale (NPS)
    std::vector<std::string> liked_features;
    std::vector<std::string> disliked_features;
    std::vector<std::string> suggested_improvements;
    std::string general_comments;
    std::vector<std::string> encountered_issues;
};

/**
 * Usability testing scenario
 */
struct TestingScenario {
    std::string scenario_id;
    std::string name;
    std::string description;
    UserPersona target_persona;
    std::vector<std::string> prerequisites;
    std::vector<std::string> steps;
    std::vector<std::string> success_criteria;
    std::string expected_outcome;
    int estimated_duration_minutes;
    double difficulty_level; // 0.0 (easy) to 1.0 (hard)
};

/**
 * Real-world usage workflow
 */
struct UsageWorkflow {
    std::string workflow_id;
    std::string name;
    std::string description;
    std::vector<UserPersona> target_personas;
    std::vector<std::string> workflow_steps;
    std::vector<std::string> common_variations;
    std::vector<std::string> potential_pain_points;
    std::string success_metric;
};

/**
 * Beta testing program management
 */
struct BetaTestProgram {
    std::string program_id;
    std::string name;
    std::string description;
    std::vector<std::string> participant_ids;
    std::chrono::system_clock::time_point start_date;
    std::chrono::system_clock::time_point end_date;
    std::vector<std::string> test_scenarios;
    std::vector<std::string> feedback_mechanisms;
    bool is_active;
    std::map<std::string, double> completion_rates;
};

/**
 * User acceptance testing framework
 */
class UserAcceptanceTesting {
public:
    UserAcceptanceTesting();
    ~UserAcceptanceTesting();

    // User Persona Management
    std::vector<UserProfile> get_defined_personas() const;
    UserProfile get_persona_profile(UserPersona persona) const;
    std::vector<UserPersona> recommend_personas_for_feature(const std::string& feature) const;

    // Testing Session Management
    std::string start_testing_session(UserPersona persona, const std::string& user_id);
    void end_testing_session(const std::string& session_id);
    TestingSession get_session_info(const std::string& session_id) const;
    std::vector<TestingSession> get_user_sessions(const std::string& user_id) const;

    // Task Completion Tracking
    void start_task(const std::string& session_id, const std::string& task_id, const std::string& task_name);
    void complete_task(const std::string& session_id, const std::string& task_id, TaskStatus status);
    void record_task_step(const std::string& session_id, const std::string& task_id, const std::string& step);
    void record_task_error(const std::string& session_id, const std::string& task_id, const std::string& error);
    TaskMetrics get_task_metrics(const std::string& session_id, const std::string& task_id) const;
    std::vector<TaskMetrics> get_session_tasks(const std::string& session_id) const;

    // User Feedback Collection
    void collect_feedback(const std::string& session_id, const UserFeedback& feedback);
    void record_satisfaction_rating(const std::string& session_id, SatisfactionLevel satisfaction);
    void record_feature_rating(const std::string& session_id, const std::string& feature, double rating);
    void record_user_comment(const std::string& session_id, const std::string& comment);
    UserFeedback get_session_feedback(const std::string& session_id) const;

    // Usability Testing Scenarios
    std::vector<TestingScenario> get_available_scenarios() const;
    std::vector<TestingScenario> get_scenarios_for_persona(UserPersona persona) const;
    TestingScenario get_scenario(const std::string& scenario_id) const;
    void execute_scenario(const std::string& session_id, const std::string& scenario_id);
    bool validate_scenario_completion(const std::string& session_id, const std::string& scenario_id);

    // Real-World Workflow Testing
    std::vector<UsageWorkflow> get_defined_workflows() const;
    std::vector<UsageWorkflow> get_workflows_for_persona(UserPersona persona) const;
    void start_workflow(const std::string& session_id, const std::string& workflow_id);
    void complete_workflow_step(const std::string& session_id, const std::string& workflow_id, const std::string& step);
    double calculate_workflow_efficiency(const std::string& session_id, const std::string& workflow_id) const;

    // Beta Testing Program
    std::string create_beta_program(const std::string& name, const std::string& description);
    void add_beta_participant(const std::string& program_id, const std::string& user_id);
    void assign_scenario_to_program(const std::string& program_id, const std::string& scenario_id);
    std::vector<BetaTestProgram> get_active_beta_programs() const;
    double calculate_beta_program_success_rate(const std::string& program_id) const;

    // Analytics and Reporting
    std::map<std::string, double> generate_usability_metrics() const;
    std::map<UserPersona, double> calculate_persona_satisfaction() const;
    std::vector<std::string> identify_common_pain_points() const;
    std::vector<std::string> generate_improvement_recommendations() const;
    void export_session_report(const std::string& session_id, const std::string& format);

    // Integration with Application
    void setup_gui_hooks();
    void record_user_interaction(const std::string& component, const std::string& action);
    void record_feature_usage(const std::string& feature, const std::string& context);
    void record_help_request(const std::string& topic);
    void record_error_encountered(const std::string& error, const std::string& context);

    // Continuous Feedback System
    void enable_continuous_feedback(bool enabled);
    void set_feedback_interval_hours(double hours);
    void trigger_feedback_survey(const std::string& user_id);
    void collect_anonymous_usage_data(const std::map<std::string, std::string>& data);

    // Production Readiness Assessment
    bool is_production_ready() const;
    std::vector<std::string> get_production_readiness_criteria() const;
    double calculate_user_readiness_score() const;
    std::vector<std::string> identify_critical_issues() const;

private:
    // User persona definitions
    void initialize_user_personas();
    std::map<UserPersona, UserProfile> user_personas_;

    // Testing scenarios and workflows
    void initialize_testing_scenarios();
    void initialize_usage_workflows();
    std::map<std::string, TestingScenario> testing_scenarios_;
    std::map<std::string, UsageWorkflow> usage_workflows_;

    // Session and data management
    std::unordered_map<std::string, TestingSession> active_sessions_;
    std::unordered_map<std::string, TaskMetrics> task_metrics_;
    std::unordered_map<std::string, UserFeedback> user_feedback_;
    std::unordered_map<std::string, BetaTestProgram> beta_programs_;

    // Analytics and reporting
    utils::Logger& logger_;
    utils::PerformanceTimer performance_timer_;
    std::unique_ptr<class UATAnalytics> analytics_;

    // Configuration and settings
    bool continuous_feedback_enabled_;
    double feedback_interval_hours_;
    std::string data_storage_path_;

    // Helper methods
    std::string generate_session_id() const;
    std::string generate_task_id() const;
    void save_session_data(const std::string& session_id);
    void load_session_data(const std::string& session_id);
    void analyze_session_patterns(const std::string& session_id);
    void trigger_immediate_follow_up(const std::string& session_id);

    // Persona-specific scenario generation
    std::vector<TestingScenario> generate_persona_scenarios(UserPersona persona) const;
    std::vector<UsageWorkflow> generate_persona_workflows(UserPersona persona) const;

    // Beta program management
    void send_beta_invitation(const std::string& user_id, const std::string& program_id);
    void track_beta_progress(const std::string& program_id);
    void generate_beta_report(const std::string& program_id);

    // Production readiness validation
    bool validate_user_onboarding() const;
    bool validate_core_functionality() const;
    bool validate_error_handling() const;
    bool validate_performance_expectations() const;
    bool validate_feature_discoverability() const;
};

/**
 * UAT Analytics engine for data analysis and insights
 */
class UATAnalytics {
public:
    UATAnalytics();
    ~UATAnalytics();

    // Data analysis
    std::map<std::string, double> analyze_task_completion_rates() const;
    std::map<std::string, double> analyze_user_satisfaction_trends() const;
    std::vector<std::string> identify_usage_patterns() const;
    std::vector<std::string> detect_usability_issues() const;

    // Predictive analysis
    double predict_user_retention() const;
    std::vector<std::string> predict_feature_adoption() const;
    double calculate_user_engagement_score() const;

    // Reporting
    std::string generate_weekly_report() const;
    std::string generate_monthly_insights() const;
    std::map<std::string, std::string> generate_product_recommendations() const;

private:
    // Analytics data storage
    std::vector<UserFeedback> feedback_history_;
    std::vector<TaskMetrics> task_history_;
    std::vector<TestingSession> session_history_;

    // Analysis algorithms
    void analyze_sentiment_trends();
    void identify_success_patterns();
    void detect_friction_points();
    void calculate_user_success_metrics();
};

/**
 * User feedback collection UI components
 */
class FeedbackCollector {
public:
    FeedbackCollector(UserAcceptanceTesting& uat);
    ~FeedbackCollector();

    // UI rendering
    void render_feedback_button();
    void render_feedback_dialog();
    void render_satisfaction_survey();
    void render_feature_rating_dialog();
    void render_help_feedback_form();

    // Event handling
    void on_feedback_submitted(const UserFeedback& feedback);
    void on_survey_completed(const std::map<std::string, double>& ratings);
    void on_help_requested(const std::string& topic);

private:
    UserAcceptanceTesting& uat_;
    bool show_feedback_dialog_;
    bool show_satisfaction_survey_;
    bool show_feature_rating_;
    std::string current_topic_;
    UserFeedback current_feedback_;
};

/**
 * User behavior tracking for usability analysis
 */
class BehaviorTracker {
public:
    BehaviorTracker(UserAcceptanceTesting& uat);
    ~BehaviorTracker();

    // Tracking methods
    void track_mouse_movement(const std::string& context);
    void track_keyboard_input(const std::string& action);
    void track_menu_navigation(const std::string& menu_path);
    void track_feature_usage(const std::string& feature, const std::string& parameters);
    void track_error_occurrence(const std::string& error, const std::string& context);
    void track_help_access(const std::string& help_topic);

    // Analysis
    std::map<std::string, int> get_feature_usage_statistics() const;
    std::vector<std::string> identify_common_errors() const;
    double calculate_user_efficiency_score() const;
    std::vector<std::string> suggest_ui_improvements() const;

private:
    UserAcceptanceTesting& uat_;
    std::map<std::string, int> feature_usage_counts_;
    std::map<std::string, int> error_occurrences_;
    std::vector<std::string> navigation_paths_;
    std::chrono::system_clock::time_point session_start_;
};

} // namespace uat
} // namespace turbo_snail