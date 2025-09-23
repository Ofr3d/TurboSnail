/**
 * @file feedback_collection.hpp
 * @brief Comprehensive feedback collection system for TurboSnail UAT
 *
 * This file implements in-app feedback mechanisms, surveys, analytics,
 * and user interaction tracking for continuous improvement.
 */

#pragma once

#include "user_acceptance_testing.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace uat {

/**
 * Feedback types and collection methods
 */
enum class FeedbackType {
    IN_APP_SURVEY,        // In-app survey popup
    RATING_REQUEST,       // Rating prompt after actions
    BUG_REPORT,           // Bug report form
    FEATURE_REQUEST,      // Feature suggestion form
    USER_INTERVIEW,       // Scheduled user interview
    EMAIL_SURVEY,         // Email-based survey
    COMMUNITY_FEEDBACK,    // Community forum feedback
    ANALYTICS_DATA,       // Anonymous usage analytics
    SCREENSHOT_FEEDBACK,  // Screenshot with annotations
    VOICE_FEEDBACK        // Voice feedback (if supported)
};

/**
 * Feedback priority levels
 */
enum class FeedbackPriority {
    CRITICAL,             // Requires immediate attention
    HIGH,                 // High priority, address soon
    MEDIUM,               // Normal priority
    LOW,                  // Low priority, address when possible
    INFORMATIONAL          // Informational only
};

/**
 * Feedback collection triggers
 */
enum class FeedbackTrigger {
    SESSION_COMPLETE,     // After user completes session
    TASK_COMPLETE,        // After specific task completion
    ERROR_OCCURRED,        // After error occurs
    FEATURE_USED,         // After using specific feature
    TIME_BASED,           // Time-based collection
    USAGE_MILESTONE,      // After usage milestones
    VERSION_UPDATE,       // After version update
    RANDOM_SAMPLING       // Random user sampling
};

/**
 * User satisfaction metrics
 */
struct SatisfactionMetrics {
    double overall_satisfaction;      // 1-10 scale
    double ease_of_use;              // 1-10 scale
    double feature_completeness;     // 1-10 scale
    double performance_rating;       // 1-10 scale
    double likelihood_to_recommend;  // 0-10 scale (NPS)
    double value_for_money;          // 1-10 scale
    std::vector<std::string> positive_aspects;
    std::vector<std::string> improvement_areas;
    std::vector<std::string> pain_points;
    std::string general_feedback;
    std::chrono::system_clock::time_point collection_time;
};

/**
 * Feature usage data
 */
struct FeatureUsageData {
    std::string feature_id;
    std::string feature_name;
    int usage_count;
    double total_usage_time;
    std::chrono::system_clock::time_point first_used;
    std::chrono::system_clock::time_point last_used;
    double average_session_time;
    int error_count;
    int help_request_count;
    std::map<std::string, int> related_features_used;
    std::vector<std::string> user_comments;
};

/**
 * User interaction event
 */
struct InteractionEvent {
    std::string event_id;
    std::string session_id;
    std::string component_name;
    std::string action_type;
    std::string context;
    std::chrono::system_clock::time_point timestamp;
    double duration_seconds;
    bool success;
    std::string error_message;
    std::map<std::string, std::string> metadata;
};

/**
 * Bug report data
 */
struct BugReport {
    std::string bug_id;
    std::string session_id;
    std::string user_id;
    std::string title;
    std::string description;
    std::vector<std::string> steps_to_reproduce;
    std::vector<std::string> expected_results;
    std::vector<std::string> actual_results;
    FeedbackPriority priority;
    std::string component;
    std::string severity;
    std::vector<std::string> screenshots;
    std::vector<std::string> log_files;
    std::chrono::system_clock::time_point reported_time;
    std::string status; // "Open", "Investigating", "Fixed", "Won't Fix"
};

/**
 * Feature request data
 */
struct FeatureRequest {
    std::string request_id;
    std::string session_id;
    std::string user_id;
    std::string title;
    std::string description;
    std::string use_case;
    std::vector<std::string> benefits;
    std::vector<std::string> alternatives;
    int user_vote_count;
    std::vector<std::string> related_requests;
    FeedbackPriority priority;
    std::chrono::system_clock::time_point requested_time;
    std::string status; // "New", "Under Review", "Planned", "Implemented", "Declined"
};

/**
 * Survey data
 */
struct SurveyData {
    std::string survey_id;
    std::string survey_name;
    std::string survey_description;
    std::vector<std::string> questions;
    std::map<std::string, int> rating_questions;
    std::map<std::string, std::string> text_responses;
    std::vector<std::string> multiple_choice_responses;
    std::chrono::system_clock::time_point completion_time;
    double completion_duration_seconds;
    bool completed;
    std::string user_id;
    std::string session_id;
};

/**
 * Analytics data point
 */
struct AnalyticsDataPoint {
    std::string event_type;
    std::string session_id;
    std::string user_id;
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, std::string> dimensions;
    std::map<std::string, double> metrics;
    std::string user_agent;
    std::string app_version;
};

/**
 * Feedback collection manager
 */
class FeedbackCollectionManager {
public:
    FeedbackCollectionManager(UserAcceptanceTesting& uat);
    ~FeedbackCollectionManager();

    // Feedback collection methods
    std::string collect_satisfaction_feedback(const std::string& session_id, const SatisfactionMetrics& metrics);
    std::string collect_bug_report(const std::string& session_id, const BugReport& bug_report);
    std::string collect_feature_request(const std::string& session_id, const FeatureRequest& feature_request);
    std::string collect_survey_response(const std::string& session_id, const SurveyData& survey_data);

    // Usage tracking
    void track_feature_usage(const std::string& session_id, const std::string& feature_id,
                            const std::string& feature_name, double usage_time);
    void track_interaction_event(const std::string& session_id, const InteractionEvent& event);
    void track_error_occurrence(const std::string& session_id, const std::string& error_message,
                               const std::string& context, const std::string& component);

    // Feedback triggers
    void trigger_feedback_collection(FeedbackTrigger trigger, const std::string& session_id,
                                    const std::map<std::string, std::string>& context);
    void schedule_feedback_collection(FeedbackTrigger trigger, const std::string& session_id,
                                     std::chrono::system_clock::time_point trigger_time);

    // Feedback management
    std::vector<BugReport> get_bug_reports(FeedbackPriority min_priority = FeedbackPriority::LOW) const;
    std::vector<FeatureRequest> get_feature_requests(FeedbackPriority min_priority = FeedbackPriority::LOW) const;
    std::vector<SurveyData> get_survey_responses(const std::string& survey_id) const;
    std::vector<FeatureUsageData> get_feature_usage_data(const std::string& feature_id) const;

    // Analytics and reporting
    std::map<std::string, double> generate_feedback_analytics() const;
    std::vector<std::string> generate_insights() const;
    std::vector<std::string> identify_common_issues() const;
    std::vector<std::string> prioritize_improvements() const;

    // Export functionality
    void export_feedback_data(const std::string& format, const std::string& output_path);
    void generate_feedback_report(const std::string& report_type, const std::string& output_path);

    // Configuration
    void set_feedback_collection_enabled(bool enabled);
    void set_analytics_collection_enabled(bool enabled);
    void set_feedback_trigger_threshold(int usage_count);
    void set_user_sampling_rate(double sampling_rate);

private:
    UserAcceptanceTesting& uat_;
    bool feedback_collection_enabled_;
    bool analytics_collection_enabled_;
    int feedback_trigger_threshold_;
    double user_sampling_rate_;

    // Data storage
    std::map<std::string, SatisfactionMetrics> satisfaction_data_;
    std::map<std::string, std::vector<BugReport>> bug_reports_;
    std::map<std::string, std::vector<FeatureRequest>> feature_requests_;
    std::map<std::string, std::vector<SurveyData>> survey_responses_;
    std::map<std::string, std::vector<FeatureUsageData>> feature_usage_;
    std::map<std::string, std::vector<InteractionEvent>> interaction_events_;
    std::map<std::string, std::vector<AnalyticsDataPoint>> analytics_data_;

    // Scheduled feedback
    std::map<std::string, std::vector<std::pair<FeedbackTrigger, std::chrono::system_clock::time_point>>> scheduled_feedback_;

    // Helper methods
    std::string generate_feedback_id(FeedbackType type) const;
    void process_feedback_data(const std::string& session_id);
    void analyze_feedback_patterns();
    void trigger_follow_up_actions(const std::string& session_id);
    void anonymize_sensitive_data();
    bool should_collect_feedback(const std::string& user_id) const;

    // Analytics processing
    void aggregate_usage_statistics();
    void calculate_satisfaction_trends();
    void identify_feature_adoption_patterns();
    void detect_usability_issues();
};

/**
 * In-app feedback UI components
 */
class FeedbackUI {
public:
    FeedbackUI(FeedbackCollectionManager& manager);
    ~FeedbackUI();

    // UI rendering
    void render_feedback_button();
    void render_feedback_dialog();
    void render_bug_report_form();
    void render_feature_request_form();
    void render_satisfaction_survey();
    void render_rating_prompt();
    void render_survey_invitation();

    // Event handling
    void on_feedback_submitted(const std::string& session_id, const std::string& feedback_type,
                              const std::map<std::string, std::string>& responses);
    void on_bug_report_submitted(const std::string& session_id, const BugReport& bug_report);
    void on_feature_request_submitted(const std::string& session_id, const FeatureRequest& feature_request);
    void on_survey_completed(const std::string& session_id, const SurveyData& survey_data);

    // UI state management
    void show_feedback_dialog(FeedbackType type);
    void hide_feedback_dialog();
    bool is_feedback_dialog_visible() const;

    // UI customization
    void set_feedback_button_position(const std::string& position);
    void set_feedback_theme(const std::string& theme);
    void set_dialog_texts(const std::map<std::string, std::string>& texts);

private:
    FeedbackCollectionManager& manager_;
    bool show_feedback_dialog_;
    FeedbackType current_feedback_type_;
    std::string feedback_button_position_;
    std::string feedback_theme_;
    std::map<std::string, std::string> dialog_texts_;

    void render_dialog_header(FeedbackType type);
    void render_dialog_content(FeedbackType type);
    void render_dialog_footer(FeedbackType type);
    void handle_form_submission(FeedbackType type);
};

/**
 * Analytics and behavior tracking
 */
class AnalyticsTracker {
public:
    AnalyticsTracker(FeedbackCollectionManager& manager);
    ~AnalyticsTracker();

    // Event tracking
    void track_screen_view(const std::string& screen_name, const std::string& session_id);
    void track_button_click(const std::string& button_id, const std::string& session_id);
    void track_menu_selection(const std::string& menu_path, const std::string& session_id);
    void track_feature_usage(const std::string& feature_id, const std::string& session_id,
                           double usage_duration, bool success);
    void track_error(const std::string& error_code, const std::string& session_id,
                    const std::string& context);
    void track_performance_metric(const std::string& metric_name, double value,
                                 const std::string& session_id);

    // Session tracking
    void start_session(const std::string& session_id, const std::string& user_id);
    void end_session(const std::string& session_id);
    void update_session_activity(const std::string& session_id);

    // Analytics processing
    std::map<std::string, double> generate_session_analytics(const std::string& session_id) const;
    std::map<std::string, double> generate_feature_analytics() const;
    std::vector<std::string> identify_usage_patterns() const;
    std::vector<std::string> detect_anomalies() const;

    // Export
    void export_analytics_data(const std::string& format, const std::string& output_path);

private:
    FeedbackCollectionManager& manager_;
    std::map<std::string, std::chrono::system_clock::time_point> session_start_times_;
    std::map<std::string, std::chrono::system_clock::time_point> last_activity_times_;
    std::vector<AnalyticsDataPoint> analytics_buffer_;

    void flush_analytics_buffer();
    void aggregate_session_data();
    void calculate_engagement_metrics();
    void identify_drop_off_points();
};

/**
 * Survey management system
 */
class SurveyManager {
public:
    SurveyManager(FeedbackCollectionManager& manager);
    ~SurveyManager();

    // Survey creation
    std::string create_survey(const std::string& name, const std::string& description,
                            const std::vector<std::string>& questions,
                            FeedbackTrigger trigger);
    void add_rating_question(const std::string& survey_id, const std::string& question,
                            int min_rating, int max_rating);
    void add_text_question(const std::string& survey_id, const std::string& question);
    void add_multiple_choice_question(const std::string& survey_id, const std::string& question,
                                     const std::vector<std::string>& options);

    // Survey deployment
    void deploy_survey(const std::string& survey_id, const std::vector<std::string>& target_users);
    void trigger_survey_for_session(const std::string& survey_id, const std::string& session_id);
    std::vector<std::string> get_active_surveys() const;

    // Survey analysis
    double calculate_survey_completion_rate(const std::string& survey_id) const;
    std::map<std::string, double> analyze_survey_responses(const std::string& survey_id) const;
    std::vector<std::string> generate_survey_insights(const std::string& survey_id) const;

private:
    FeedbackCollectionManager& manager_;
    std::map<std::string, SurveyData> survey_templates_;
    std::map<std::string, std::vector<std::string>> deployed_surveys_;

    void validate_survey_questions(const std::string& survey_id);
    void calculate_response_statistics(const std::string& survey_id);
    void identify_response_patterns(const std::string& survey_id);
};

/**
 * Feedback processing and analysis
 */
class FeedbackProcessor {
public:
    FeedbackProcessor(FeedbackCollectionManager& manager);
    ~FeedbackProcessor();

    // Feedback analysis
    std::vector<std::string> categorize_feedback(const std::string& feedback_text) const;
    double calculate_sentiment_score(const std::string& text) const;
    std::vector<std::string> extract_key_phrases(const std::string& text) const;
    std::vector<std::string> identify_action_items(const std::string& feedback_text) const;

    // Trend analysis
    std::map<std::string, double> analyze_sentiment_trends() const;
    std::map<std::string, int> analyze_issue_frequency() const;
    std::vector<std::string> identify_emerging_issues() const;
    std::vector<std::string> detect_improvement_opportunities() const;

    // Prioritization
    std::vector<BugReport> prioritize_bug_reports() const;
    std::vector<FeatureRequest> prioritize_feature_requests() const;
    std::vector<std::string> generate_priority_recommendations() const;

    // Reporting
    std::string generate_weekly_feedback_report() const;
    std::string generate_monthly_insights_report() const;
    std::map<std::string, std::string> generate_team_recommendations() const;

private:
    FeedbackCollectionManager& manager_;

    // Analysis methods
    void perform_sentiment_analysis();
    void perform_topic_modeling();
    void perform_trend_analysis();
    void perform_correlation_analysis();

    // Helper methods
    std::vector<std::string> tokenize_text(const std::string& text) const;
    std::map<std::string, double> calculate_term_frequency(const std::string& text) const;
    bool is_action_item(const std::string& text) const;
    double calculate_urgency_score(const std::string& feedback_text) const;
};

/**
 * Integration with main application
 */
class FeedbackIntegration {
public:
    FeedbackIntegration(UserAcceptanceTesting& uat);
    ~FeedbackIntegration();

    // Application integration
    void initialize_feedback_hooks();
    void setup_event_listeners();
    void configure_data_collection();

    // Real-time feedback
    void handle_real_time_feedback(const std::string& feedback_type,
                                  const std::map<std::string, std::string>& data);
    void process_immediate_actions(const std::string& feedback_id);

    // Data synchronization
    void sync_feedback_data();
    void upload_feedback_to_server();
    void download_feedback_configurations();

private:
    UserAcceptanceTesting& uat_;
    std::unique_ptr<FeedbackCollectionManager> feedback_manager_;
    std::unique_ptr<FeedbackUI> feedback_ui_;
    std::unique_ptr<AnalyticsTracker> analytics_tracker_;
    std::unique_ptr<SurveyManager> survey_manager_;
    std::unique_ptr<FeedbackProcessor> feedback_processor_;

    void setup_ui_integration();
    void setup_analytics_integration();
    void setup_survey_integration();
    void setup_data_pipeline();
};

} // namespace uat
} // namespace turbo_snail