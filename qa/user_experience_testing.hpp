/**
 * @file user_experience_testing.hpp
 * @brief User experience testing framework for TurboSnail
 *
 * This module provides comprehensive user experience testing capabilities
 * including workflow testing, usability assessment, and user satisfaction analysis.
 */

#pragma once

#include "quality_standards.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace quality {

/**
 * @brief User experience testing categories
 */
enum class UXTestCategory {
    WORKFLOW_EFFICIENCY,     // Completing common tasks efficiently
    INTERFACE_INTUITIVENESS, // How easy the interface is to understand
    LEARNING_CURVE,         // How quickly users become productive
    ERROR_HANDLING,         // How well errors are handled and communicated
    VISUAL_DESIGN,          // Visual appeal and clarity
    ACCESSIBILITY,          // Accessibility for users with disabilities
    RESPONSIVENESS,         // System responsiveness and feedback
    CUSTOMIZATION,          // Ability to customize the experience
    HELP_SYSTEM,            // Effectiveness of help and documentation
    OVERALL_SATISFACTION    // Overall user satisfaction
};

/**
 * @brief User experience test scenarios
 */
struct UXTestScenario {
    std::string scenario_name;
    std::string description;
    UXTestCategory category;

    // Test setup
    std::vector<std::string> prerequisites;
    std::string starting_state;
    std::vector<std::string> required_resources;

    // Test steps
    std::vector<std::string> test_steps;
    std::vector<std::string> expected_outcomes;

    // Success criteria
    double max_completion_time_seconds;
    int max_click_count;
    double success_rate_threshold;  // 0.0 - 1.0

    // Target user profiles
    std::vector<std::string> target_user_types;
    int difficulty_level;  // 1-10 scale

    UXTestScenario() : category(UXTestCategory::WORKFLOW_EFFICIENCY),
                      max_completion_time_seconds(0.0), max_click_count(0),
                      success_rate_threshold(0.0), difficulty_level(0) {}
};

/**
 * @brief User profile for testing
 */
struct UserProfile {
    std::string profile_name;
    std::string description;

    // Experience level
    int experience_years;  // Years of 3D printing experience
    int technical_skill_level;  // 1-10 technical skill assessment
    std::vector<std::string> familiar_slicers;  // Slicers they've used

    // Usage patterns
    std::vector<std::string> common_tasks;
    int weekly_usage_hours;
    std::string primary_printer_type;

    // Special requirements
    bool requires_accessibility_features;
    std::vector<std::string> accessibility_needs;
    std::string preferred_language;

    UserProfile() : experience_years(0), technical_skill_level(0), weekly_usage_hours(0),
                    requires_accessibility_features(false) {}
};

/**
 * @brief User experience test result
 */
struct UXTestResult {
    std::string test_id;
    std::string scenario_name;
    std::string user_profile;
    std::chrono::system_clock::time_point test_date;

    // Performance metrics
    double completion_time_seconds;
    int click_count;
    int error_count;
    bool completed_successfully;

    // User feedback
    double task_difficulty_rating;  // 1-10 scale (10 = very difficult)
    double satisfaction_rating;      // 1-10 scale (10 = very satisfied)
    double intuitiveness_rating;     // 1-10 scale (10 = very intuitive)
    std::string verbal_feedback;
    std::vector<std::string> positive_comments;
    std::vector<std::string> negative_comments;
    std::vector<std::string> improvement_suggestions;

    // Quality assessment
    double ux_score;  // 0-100 overall UX score
    QualityLevel quality_level;
    bool meets_usability_standards;

    // Detailed metrics
    std::unordered_map<std::string, double> category_scores;  // Scores by UX category
    std::vector<std::string> identified_issues;
    std::vector<std::string> best_practices_observed;

    UXTestResult() : completion_time_seconds(0.0), click_count(0), error_count(0),
                    completed_successfully(false), task_difficulty_rating(0.0),
                    satisfaction_rating(0.0), intuitiveness_rating(0.0),
                    ux_score(0.0), quality_level(QualityLevel::UNACCEPTABLE),
                    meets_usability_standards(false) {}
};

/**
 * @brief Usability heuristics evaluation
 */
struct HeuristicEvaluation {
    std::string heuristic_name;
    std::string description;
    double score;  // 0-10 scale
    std::string justification;
    std::vector<std::string> violations_found;
    std::vector<std::string> strengths_observed;

    HeuristicEvaluation() : score(0.0) {}
};

/**
 * @brief Accessibility assessment
 */
struct AccessibilityAssessment {
    std::string assessment_id;
    std::chrono::system_clock::time_point assessment_date;

    // WCAG compliance
    double overall_wcag_compliance;  // 0-100%
    std::unordered_map<std::string, double> guideline_scores;  // Scores by WCAG guideline

    // Specific accessibility features
    bool keyboard_navigation_works;
    bool screen_reader_compatible;
    bool sufficient_color_contrast;
    bool resizable_text_works;
    bool alternative_text_available;
    bool captions_available_for_media;

    // Issues found
    std::vector<std::string> accessibility_violations;
    std::vector<std::string> recommendations;

    // Overall assessment
    double accessibility_score;  // 0-100
    bool meets_accessibility_standards;

    AccessibilityAssessment() : overall_wcag_compliance(0.0), keyboard_navigation_works(false),
                               screen_reader_compatible(false), sufficient_color_contrast(false),
                               resizable_text_works(false), alternative_text_available(false),
                               captions_available_for_media(false), accessibility_score(0.0),
                               meets_accessibility_standards(false) {}
};

/**
 * @brief User experience testing framework
 */
class UserExperienceTester {
public:
    UserExperienceTester();
    ~UserExperienceTester();

    // Test scenario management
    bool add_test_scenario(const UXTestScenario& scenario);
    bool remove_test_scenario(const std::string& scenario_name);
    const std::vector<UXTestScenario>& get_test_scenarios() const { return test_scenarios_; }
    bool load_test_scenarios(const std::string& config_file);
    bool save_test_scenarios(const std::string& config_file) const;

    // User profile management
    bool add_user_profile(const UserProfile& profile);
    bool remove_user_profile(const std::string& profile_name);
    const std::vector<UserProfile>& get_user_profiles() const { return user_profiles_; }
    UserProfile* find_user_profile(const std::string& profile_name);

    // UX test execution
    UXTestResult execute_ux_test(const std::string& scenario_name,
                                 const std::string& user_profile_name,
                                 bool record_screen = true,
                                 bool collect_think_aloud = true);

    bool execute_batch_ux_tests(const std::vector<std::string>& scenario_names,
                               const std::vector<std::string>& user_profile_names,
                               std::vector<UXTestResult>& results);

    // Heuristic evaluation
    std::vector<HeuristicEvaluation> perform_heuristic_evaluation();
    std::vector<HeuristicEvaluation> evaluate_specific_category(UXTestCategory category);

    // Accessibility assessment
    AccessibilityAssessment perform_accessibility_assessment();
    bool test_keyboard_navigation();
    bool test_screen_reader_compatibility();
    bool test_color_contrast_compliance();
    bool test_text_resizing();

    // User satisfaction surveys
    std::unordered_map<std::string, double> conduct_satisfaction_survey(const std::vector<std::string>& questions);
    bool analyze_user_feedback(const std::vector<std::string>& feedback,
                              std::unordered_map<std::string, int>& sentiment_analysis);

    // Competitive UX analysis
    std::unordered_map<std::string, std::vector<UXTestResult>> compare_competitor_ux(
        const std::vector<std::string>& competitor_names,
        const std::string& test_scenario);

    // Longitudinal studies
    bool setup_longitudinal_study(const std::string& study_name,
                                 const std::vector<std::string>& participants,
                                 const std::vector<std::string>& scenarios,
                                 int duration_weeks);

    bool collect_longitudinal_data(const std::string& study_name,
                                  std::vector<UXTestResult>& results);

    // Reporting and analysis
    std::string generate_ux_report(const std::vector<UXTestResult>& results) const;
    std::string generate_heuristic_report(const std::vector<HeuristicEvaluation>& evaluations) const;
    std::string generate_accessibility_report(const AccessibilityAssessment& assessment) const;

    std::unordered_map<std::string, double> calculate_ux_metrics(const std::vector<UXTestResult>& results) const;
    std::vector<std::string> identify_ux_improvement_opportunities(const std::vector<UXTestResult>& results) const;

    // Dashboard generation
    bool create_ux_dashboard(const std::string& dashboard_path) const;
    bool export_ux_data(const std::vector<UXTestResult>& results, const std::string& filename) const;

private:
    std::vector<UXTestScenario> test_scenarios_;
    std::vector<UserProfile> user_profiles_;
    std::string database_path_;

    // Test execution helpers
    bool setup_test_environment(const std::string& scenario_name);
    bool guide_user_through_scenario(const UXTestScenario& scenario,
                                   const UserProfile& user,
                                   UXTestResult& result);
    bool collect_user_feedback(UXTestResult& result);
    bool cleanup_test_environment();

    // Heuristic evaluation helpers
    std::vector<HeuristicEvaluation> evaluate_system_visibility();
    std::vector<HeuristicEvaluation> evaluate_match_between_system_and_real_world();
    std::vector<HeuristicEvaluation> evaluate_user_control_and_freedom();
    std::vector<HeuristicEvaluation> evaluate_consistency_and_standards();
    std::vector<HeuristicEvaluation> evaluate_error_prevention();
    std::vector<HeuristicEvaluation> evaluate_recognition_rather_than_recall();
    std::vector<HeuristicEvaluation> evaluate_flexibility_and_efficiency_of_use();
    std::vector<HeuristicEvaluation> evaluate_aesthetic_and_minimalist_design();
    std::vector<HeuristicEvaluation> evaluate_help_users_recognize_diagnose_recover_from_errors();
    std::vector<HeuristicEvaluation> evaluate_help_and_documentation();

    // Analysis helpers
    double calculate_ux_score(const UXTestResult& result) const;
    QualityLevel determine_ux_quality_level(double score) const;
    std::unordered_map<std::string, double> calculate_category_scores(const UXTestResult& result) const;

    std::vector<std::string> identify_usability_issues(const std::vector<UXTestResult>& results) const;
    std::vector<std::string> identify_best_practices(const std::vector<UXTestResult>& results) const;

    // Statistical analysis
    bool perform_statistical_analysis(const std::vector<UXTestResult>& results,
                                     std::unordered_map<std::string, double>& statistics);
    bool calculate_confidence_intervals(const std::vector<UXTestResult>& results,
                                       std::unordered_map<std::string, std::pair<double, double>>& intervals);

    // Report generation helpers
    std::string generate_html_ux_report(const std::vector<UXTestResult>& results) const;
    std::string generate_json_ux_report(const std::vector<UXTestResult>& results) const;
    std::string generate_csv_ux_report(const std::vector<UXTestResult>& results) const;

    std::string generate_html_heuristic_report(const std::vector<HeuristicEvaluation>& evaluations) const;
    std::string generate_html_accessibility_report(const AccessibilityAssessment& assessment) const;
};

/**
 * @brief Standard UX test scenarios
 */
class StandardUXTestScenarios {
public:
    // First-time user experience
    static UXTestScenario create_first_time_setup_scenario();
    static UXTestScenario create_model_loading_scenario();
    static UXTestScenario create_basic_slicing_scenario();
    static UXTestScenario create_gcode_export_scenario();

    // Common workflow scenarios
    static UXTestScenario create_quick_print_scenario();
    static UXTestScenario create_custom_settings_scenario();
    static UXTestScenario create_multi_material_scenario();
    static UXTestScenario create_printer_management_scenario();

    // Advanced feature scenarios
    static UXTestScenario create_advanced_settings_scenario();
    static UXTestScenario create_support_generation_scenario();
    static UXTestScenario create_print_simulation_scenario();
    static UXTestScenario create_file_format_conversion_scenario();

    // Error handling scenarios
    static UXTestScenario create_invalid_file_handling_scenario();
    static UXTestScenario create_print_failure_recovery_scenario();
    static UXTestScenario create_settings_validation_scenario();
    static UXTestScenario create_connectivity_error_scenario();

    // Get all standard scenarios
    static std::vector<UXTestScenario> get_all_standard_scenarios();
    static std::vector<UXTestScenario> get_scenarios_by_category(UXTestCategory category);
};

/**
 * @brief Standard user profiles for testing
 */
class StandardUserProfiles {
public:
    // Experience-based profiles
    static UserProfile create_beginner_profile();
    static UserProfile create_intermediate_profile();
    static UserProfile create_advanced_profile();
    static UserProfile create_expert_profile();

    // Role-based profiles
    static UserProfile create_hobbyist_profile();
    static UserProfile create_professional_profile();
    static UserProfile create_educator_profile();
    static UserProfile create_student_profile();

    // Special needs profiles
    static UserProfile create_vision_impaired_profile();
    static UserProfile create_motor_impaired_profile();
    static UserProfile create_cognitive_disability_profile();
    static UserProfile create_elderly_user_profile();

    // Get all standard profiles
    static std::vector<UserProfile> get_all_standard_profiles();
    static std::vector<UserProfile> get_profiles_by_experience_level(int min_years, int max_years);
};

/**
 * @brief Automated UX testing system
 */
class AutomatedUXTester {
public:
    AutomatedUXTester();
    ~AutomatedUXTester();

    // Test automation setup
    bool setup_automation_environment(const std::string& config_file);
    bool configure_automation_tools(const std::string& tools_config);

    // Automated test execution
    bool run_automated_ux_tests(const std::vector<std::string>& scenario_names,
                               std::vector<UXTestResult>& results);

    bool run_automated_heuristic_evaluation(std::vector<HeuristicEvaluation>& evaluations);
    bool run_automated_accessibility_tests(AccessibilityAssessment& assessment);

    // Performance monitoring
    bool setup_ux_monitoring(const std::string& monitoring_config);
    bool monitor_user_interactions(std::unordered_map<std::string, double>& interaction_metrics);
    bool detect_ux_issues(std::vector<std::string>& potential_issues);

    // Continuous improvement
    bool analyze_ux_trends(const std::vector<UXTestResult>& historical_data,
                          std::vector<std::string>& trends);
    bool generate_ux_improvement_recommendations(std::vector<std::string>& recommendations);

private:
    std::string automation_config_path_;
    bool is_automation_enabled_;

    // Automation helpers
    bool simulate_user_interaction(const std::string& action,
                                 const std::string& target_element,
                                 double& response_time);
    bool analyze_interface_layout(std::vector<HeuristicEvaluation>& evaluations);
    bool test_accessibility_automatically(AccessibilityAssessment& assessment);

    // Monitoring helpers
    bool record_user_actions();
    bool analyze_response_times();
    bool identify_usability_patterns();
};

/**
 * @brief Global user experience tester instance
 */
extern UserExperienceTester g_user_experience_tester;

/**
 * @brief Convenience functions for user experience testing
 */
bool initialize_ux_testing(const std::string& config_file);
UXTestResult execute_standard_ux_test(const std::string& scenario_name, const std::string& user_profile_name);
std::vector<HeuristicEvaluation> perform_heuristic_evaluation();
AccessibilityAssessment assess_accessibility();
std::string generate_ux_dashboard_report();

} // namespace quality
} // namespace turbo_snail