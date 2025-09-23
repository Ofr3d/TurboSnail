/**
 * @file feedback_collection.cpp
 * @brief Implementation of comprehensive feedback collection system
 *
 * This file implements in-app feedback mechanisms, surveys, analytics,
 * and user interaction tracking for continuous improvement of TurboSnail.
 */

#include "feedback_collection.hpp"
#include "utils/logging.hpp"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace uat {

FeedbackCollectionManager::FeedbackCollectionManager(UserAcceptanceTesting& uat)
    : uat_(uat),
      feedback_collection_enabled_(true),
      analytics_collection_enabled_(true),
      feedback_trigger_threshold_(5),
      user_sampling_rate_(0.1) {

    utils::Logger::get_instance().info("Initializing Feedback Collection Manager");

    // Create data storage directory
    std::filesystem::create_directories("uat_data/feedback");

    utils::Logger::get_instance().info("Feedback Collection Manager initialized successfully");
}

FeedbackCollectionManager::~FeedbackCollectionManager() {
    utils::Logger::get_instance().info("Shutting down Feedback Collection Manager");

    // Flush any pending data
    process_feedback_data("all_sessions");
    analyze_feedback_patterns();
}

// Feedback Collection Methods
std::string FeedbackCollectionManager::collect_satisfaction_feedback(const std::string& session_id,
                                                                     const SatisfactionMetrics& metrics) {
    if (!feedback_collection_enabled_) {
        return "";
    }

    std::string feedback_id = generate_feedback_id(FeedbackType::IN_APP_SURVEY);
    satisfaction_data_[feedback_id] = metrics;

    utils::Logger::get_instance().info("Collected satisfaction feedback: " + feedback_id +
                                     " for session: " + session_id);

    // Process the feedback
    process_feedback_data(session_id);

    return feedback_id;
}

std::string FeedbackCollectionManager::collect_bug_report(const std::string& session_id,
                                                           const BugReport& bug_report) {
    if (!feedback_collection_enabled_) {
        return "";
    }

    BugReport processed_report = bug_report;
    processed_report.bug_id = generate_feedback_id(FeedbackType::BUG_REPORT);
    processed_report.session_id = session_id;
    processed_report.reported_time = std::chrono::system_clock::now();
    processed_report.status = "Open";

    bug_reports_[session_id].push_back(processed_report);

    utils::Logger::get_instance().warning("Bug report received: " + processed_report.title +
                                        " (Priority: " + std::to_string(static_cast<int>(processed_report.priority)) + ")");

    // Process high-priority bugs immediately
    if (processed_report.priority == FeedbackPriority::CRITICAL) {
        trigger_follow_up_actions(session_id);
    }

    return processed_report.bug_id;
}

std::string FeedbackCollectionManager::collect_feature_request(const std::string& session_id,
                                                               const FeatureRequest& feature_request) {
    if (!feedback_collection_enabled_) {
        return "";
    }

    FeatureRequest processed_request = feature_request;
    processed_request.request_id = generate_feedback_id(FeedbackType::FEATURE_REQUEST);
    processed_request.session_id = session_id;
    processed_request.requested_time = std::chrono::system_clock::now();
    processed_request.status = "New";
    processed_request.user_vote_count = 1;

    feature_requests_[session_id].push_back(processed_request);

    utils::Logger::get_instance().info("Feature request received: " + processed_request.title);

    return processed_request.request_id;
}

std::string FeedbackCollectionManager::collect_survey_response(const std::string& session_id,
                                                               const SurveyData& survey_data) {
    if (!feedback_collection_enabled_) {
        return "";
    }

    SurveyData processed_survey = survey_data;
    processed_survey.survey_id = generate_feedback_id(FeedbackType::EMAIL_SURVEY);
    processed_survey.session_id = session_id;
    processed_survey.completion_time = std::chrono::system_clock::now();
    processed_survey.completed = true;

    survey_responses_[session_id].push_back(processed_survey);

    utils::Logger::get_instance().info("Survey response collected: " + processed_survey.survey_name);

    return processed_survey.survey_id;
}

// Usage Tracking
void FeedbackCollectionManager::track_feature_usage(const std::string& session_id,
                                                     const std::string& feature_id,
                                                     const std::string& feature_name,
                                                     double usage_time) {
    if (!analytics_collection_enabled_) {
        return;
    }

    FeatureUsageData usage_data;
    usage_data.feature_id = feature_id;
    usage_data.feature_name = feature_name;
    usage_data.usage_count = 1;
    usage_data.total_usage_time = usage_time;
    usage_data.first_used = std::chrono::system_clock::now();
    usage_data.last_used = std::chrono::system_clock::now();
    usage_data.average_session_time = usage_time;
    usage_data.error_count = 0;
    usage_data.help_request_count = 0;

    feature_usage_[session_id].push_back(usage_data);

    utils::Logger::get_instance().debug("Tracked feature usage: " + feature_name +
                                      " (" + std::to_string(usage_time) + "s)");

    // Trigger feedback if usage threshold reached
    if (usage_data.usage_count >= feedback_trigger_threshold_) {
        trigger_feedback_collection(FeedbackTrigger::USAGE_MILESTONE, session_id,
                                   {{"feature_id", feature_id}, {"usage_count", std::to_string(usage_data.usage_count)}});
    }
}

void FeedbackCollectionManager::track_interaction_event(const std::string& session_id,
                                                        const InteractionEvent& event) {
    if (!analytics_collection_enabled_) {
        return;
    }

    InteractionEvent processed_event = event;
    processed_event.session_id = session_id;
    processed_event.timestamp = std::chrono::system_clock::now();

    interaction_events_[session_id].push_back(processed_event);

    utils::Logger::get_instance().debug("Tracked interaction: " + event.component_name + " - " + event.action_type);

    // Check for error events
    if (!event.success) {
        track_error_occurrence(session_id, event.error_message, event.context, event.component_name);
    }
}

void FeedbackCollectionManager::track_error_occurrence(const std::string& session_id,
                                                        const std::string& error_message,
                                                        const std::string& context,
                                                        const std::string& component) {
    if (!analytics_collection_enabled_) {
        return;
    }

    utils::Logger::get_instance().warning("Error tracked: " + error_message + " in " + component);

    // Create analytics data point for error
    AnalyticsDataPoint error_point;
    error_point.event_type = "error_occurred";
    error_point.session_id = session_id;
    error_point.timestamp = std::chrono::system_clock::now();
    error_point.dimensions["error_message"] = error_message;
    error_point.dimensions["context"] = context;
    error_point.dimensions["component"] = component;
    error_point.metrics["error_count"] = 1.0;

    analytics_data_[session_id].push_back(error_point);

    // Trigger feedback collection for errors
    trigger_feedback_collection(FeedbackTrigger::ERROR_OCCURRED, session_id,
                               {{"error_message", error_message}, {"component", component}});
}

// Feedback Triggers
void FeedbackCollectionManager::trigger_feedback_collection(FeedbackTrigger trigger,
                                                           const std::string& session_id,
                                                           const std::map<std::string, std::string>& context) {
    if (!feedback_collection_enabled_) {
        return;
    }

    utils::Logger::get_instance().info("Triggering feedback collection: " + std::to_string(static_cast<int>(trigger)) +
                                     " for session: " + session_id);

    switch (trigger) {
        case FeedbackTrigger::SESSION_COMPLETE:
            // Trigger satisfaction survey
            break;
        case FeedbackTrigger::TASK_COMPLETE:
            // Trigger task-specific feedback
            break;
        case FeedbackTrigger::ERROR_OCCURRED:
            // Trigger error feedback form
            break;
        case FeedbackTrigger::FEATURE_USED:
            // Trigger feature feedback
            break;
        case FeedbackTrigger::TIME_BASED:
            // Trigger time-based feedback
            break;
        case FeedbackTrigger::USAGE_MILESTONE:
            // Trigger milestone feedback
            break;
        case FeedbackTrigger::VERSION_UPDATE:
            // Trigger version update feedback
            break;
        case FeedbackTrigger::RANDOM_SAMPLING:
            // Trigger random sampling feedback
            break;
    }

    // Process the trigger
    process_feedback_data(session_id);
}

void FeedbackCollectionManager::schedule_feedback_collection(FeedbackTrigger trigger,
                                                            const std::string& session_id,
                                                            std::chrono::system_clock::time_point trigger_time) {
    scheduled_feedback_[session_id].emplace_back(trigger, trigger_time);

    utils::Logger::get_instance().info("Scheduled feedback collection for session: " + session_id +
                                     " at " + std::to_string(std::chrono::system_clock::to_time_t(trigger_time)));
}

// Feedback Management
std::vector<BugReport> FeedbackCollectionManager::get_bug_reports(FeedbackPriority min_priority) const {
    std::vector<BugReport> all_bugs;

    for (const auto& [session_id, bugs] : bug_reports_) {
        for (const auto& bug : bugs) {
            if (bug.priority >= min_priority) {
                all_bugs.push_back(bug);
            }
        }
    }

    // Sort by priority and time
    std::sort(all_bugs.begin(), all_bugs.end(),
              [](const BugReport& a, const BugReport& b) {
                  if (a.priority != b.priority) {
                      return a.priority > b.priority;
                  }
                  return a.reported_time > b.reported_time;
              });

    return all_bugs;
}

std::vector<FeatureRequest> FeedbackCollectionManager::get_feature_requests(FeedbackPriority min_priority) const {
    std::vector<FeatureRequest> all_requests;

    for (const auto& [session_id, requests] : feature_requests_) {
        for (const auto& request : requests) {
            if (request.priority >= min_priority) {
                all_requests.push_back(request);
            }
        }
    }

    // Sort by votes and priority
    std::sort(all_requests.begin(), all_requests.end(),
              [](const FeatureRequest& a, const FeatureRequest& b) {
                  if (a.user_vote_count != b.user_vote_count) {
                      return a.user_vote_count > b.user_vote_count;
                  }
                  return a.priority > b.priority;
              });

    return all_requests;
}

std::vector<SurveyData> FeedbackCollectionManager::get_survey_responses(const std::string& survey_id) const {
    std::vector<SurveyData> responses;

    for (const auto& [session_id, surveys] : survey_responses_) {
        for (const auto& survey : surveys) {
            if (survey.survey_id == survey_id) {
                responses.push_back(survey);
            }
        }
    }

    return responses;
}

std::vector<FeatureUsageData> FeedbackCollectionManager::get_feature_usage_data(const std::string& feature_id) const {
    std::vector<FeatureUsageData> usage_data;

    for (const auto& [session_id, features] : feature_usage_) {
        for (const auto& feature : features) {
            if (feature.feature_id == feature_id) {
                usage_data.push_back(feature);
            }
        }
    }

    return usage_data;
}

// Analytics and Reporting
std::map<std::string, double> FeedbackCollectionManager::generate_feedback_analytics() const {
    std::map<std::string, double> analytics;

    // Calculate overall satisfaction
    double total_satisfaction = 0.0;
    int satisfaction_count = 0;
    for (const auto& [feedback_id, metrics] : satisfaction_data_) {
        total_satisfaction += metrics.overall_satisfaction;
        satisfaction_count++;
    }
    analytics["average_satisfaction"] = satisfaction_count > 0 ? total_satisfaction / satisfaction_count : 0.0;

    // Calculate bug report rates
    int total_bug_reports = 0;
    int critical_bugs = 0;
    for (const auto& [session_id, bugs] : bug_reports_) {
        total_bug_reports += bugs.size();
        for (const auto& bug : bugs) {
            if (bug.priority == FeedbackPriority::CRITICAL) {
                critical_bugs++;
            }
        }
    }
    analytics["total_bug_reports"] = static_cast<double>(total_bug_reports);
    analytics["critical_bug_rate"] = total_bug_reports > 0 ?
                                     static_cast<double>(critical_bugs) / total_bug_reports : 0.0;

    // Calculate feature usage
    int total_feature_usage = 0;
    double total_usage_time = 0.0;
    for (const auto& [session_id, features] : feature_usage_) {
        for (const auto& feature : features) {
            total_feature_usage += feature.usage_count;
            total_usage_time += feature.total_usage_time;
        }
    }
    analytics["total_feature_usage"] = static_cast<double>(total_feature_usage);
    analytics["average_usage_time"] = total_feature_usage > 0 ?
                                      total_usage_time / total_feature_usage : 0.0;

    // Calculate survey completion rates
    int total_surveys = 0;
    int completed_surveys = 0;
    for (const auto& [session_id, surveys] : survey_responses_) {
        for (const auto& survey : surveys) {
            total_surveys++;
            if (survey.completed) {
                completed_surveys++;
            }
        }
    }
    analytics["survey_completion_rate"] = total_surveys > 0 ?
                                        static_cast<double>(completed_surveys) / total_surveys : 0.0;

    return analytics;
}

std::vector<std::string> FeedbackCollectionManager::generate_insights() const {
    std::vector<std::string> insights;
    auto analytics = generate_feedback_analytics();

    // Satisfaction insights
    if (analytics["average_satisfaction"] < 5.0) {
        insights.push_back("Low user satisfaction detected - immediate attention needed");
    } else if (analytics["average_satisfaction"] > 8.0) {
        insights.push_back("High user satisfaction - maintain current direction");
    }

    // Bug report insights
    if (analytics["critical_bug_rate"] > 0.1) {
        insights.push_back("High critical bug rate requires immediate investigation");
    }

    // Feature usage insights
    if (analytics["average_usage_time"] < 30.0) {
        insights.push_back("Short average usage time may indicate usability issues");
    }

    // Survey completion insights
    if (analytics["survey_completion_rate"] < 0.3) {
        insights.push_back("Low survey completion rate - improve engagement");
    }

    // Additional pattern-based insights
    auto common_issues = identify_common_issues();
    if (!common_issues.empty()) {
        insights.push_back("Common issues identified: " + common_issues[0]);
    }

    return insights;
}

std::vector<std::string> FeedbackCollectionManager::identify_common_issues() const {
    std::map<std::string, int> issue_counts;

    // Count bug report titles
    for (const auto& [session_id, bugs] : bug_reports_) {
        for (const auto& bug : bugs) {
            issue_counts[bug.title]++;
        }
    }

    // Count satisfaction pain points
    for (const auto& [feedback_id, metrics] : satisfaction_data_) {
        for (const auto& pain_point : metrics.pain_points) {
            issue_counts[pain_point]++;
        }
    }

    // Convert to sorted list
    std::vector<std::pair<std::string, int>> sorted_issues(issue_counts.begin(), issue_counts.end());
    std::sort(sorted_issues.begin(), sorted_issues.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    // Extract top issues
    std::vector<std::string> common_issues;
    for (size_t i = 0; i < std::min(size_t(5), sorted_issues.size()); ++i) {
        if (sorted_issues[i].second > 1) {
            common_issues.push_back(sorted_issues[i].first + " (" + std::to_string(sorted_issues[i].second) + " occurrences)");
        }
    }

    return common_issues;
}

std::vector<std::string> FeedbackCollectionManager::prioritize_improvements() const {
    std::vector<std::string> improvements;
    auto bugs = get_bug_reports(FeedbackPriority::MEDIUM);
    auto features = get_feature_requests(FeedbackPriority::MEDIUM);
    auto issues = identify_common_issues();

    // Prioritize critical bugs
    int critical_count = 0;
    for (const auto& bug : bugs) {
        if (bug.priority == FeedbackPriority::CRITICAL && critical_count < 3) {
            improvements.push_back("Fix critical bug: " + bug.title);
            critical_count++;
        }
    }

    // Prioritize high-impact feature requests
    int feature_count = 0;
    for (const auto& feature : features) {
        if (feature.priority >= FeedbackPriority::HIGH && feature_count < 2) {
            improvements.push_back("Implement feature request: " + feature.title);
            feature_count++;
        }
    }

    // Address common issues
    for (size_t i = 0; i < std::min(size_t(3), issues.size()); ++i) {
        improvements.push_back("Address common issue: " + issues[i]);
    }

    return improvements;
}

// Export Functionality
void FeedbackCollectionManager::export_feedback_data(const std::string& format, const std::string& output_path) {
    utils::Logger::get_instance().info("Exporting feedback data in " + format + " format to: " + output_path);

    if (format == "json") {
        export_feedback_as_json(output_path);
    } else if (format == "csv") {
        export_feedback_as_csv(output_path);
    } else {
        utils::Logger::get_instance().error("Unsupported export format: " + format);
    }
}

void FeedbackCollectionManager::generate_feedback_report(const std::string& report_type, const std::string& output_path) {
    utils::Logger::get_instance().info("Generating " + report_type + " report to: " + output_path);

    std::string report_content;

    if (report_type == "weekly") {
        report_content = generate_weekly_feedback_report();
    } else if (report_type == "monthly") {
        report_content = generate_monthly_feedback_report();
    } else {
        report_content = generate_general_feedback_report();
    }

    std::ofstream report_file(output_path);
    if (report_file.is_open()) {
        report_file << report_content;
        report_file.close();
        utils::Logger::get_instance().info("Report generated successfully: " + output_path);
    } else {
        utils::Logger::get_instance().error("Failed to generate report: " + output_path);
    }
}

// Configuration
void FeedbackCollectionManager::set_feedback_collection_enabled(bool enabled) {
    feedback_collection_enabled_ = enabled;
    utils::Logger::get_instance().info("Feedback collection " + std::string(enabled ? "enabled" : "disabled"));
}

void FeedbackCollectionManager::set_analytics_collection_enabled(bool enabled) {
    analytics_collection_enabled_ = enabled;
    utils::Logger::get_instance().info("Analytics collection " + std::string(enabled ? "enabled" : "disabled"));
}

void FeedbackCollectionManager::set_feedback_trigger_threshold(int usage_count) {
    feedback_trigger_threshold_ = usage_count;
    utils::Logger::get_instance().info("Feedback trigger threshold set to: " + std::to_string(usage_count));
}

void FeedbackCollectionManager::set_user_sampling_rate(double sampling_rate) {
    user_sampling_rate_ = std::clamp(sampling_rate, 0.0, 1.0);
    utils::Logger::get_instance().info("User sampling rate set to: " + std::to_string(user_sampling_rate_));
}

// Helper Methods
std::string FeedbackCollectionManager::generate_feedback_id(FeedbackType type) const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);

    std::string type_prefix;
    switch (type) {
        case FeedbackType::IN_APP_SURVEY: type_prefix = "survey"; break;
        case FeedbackType::RATING_REQUEST: type_prefix = "rating"; break;
        case FeedbackType::BUG_REPORT: type_prefix = "bug"; break;
        case FeedbackType::FEATURE_REQUEST: type_prefix = "feature"; break;
        case FeedbackType::USER_INTERVIEW: type_prefix = "interview"; break;
        case FeedbackType::EMAIL_SURVEY: type_prefix = "email"; break;
        case FeedbackType::COMMUNITY_FEEDBACK: type_prefix = "community"; break;
        case FeedbackType::ANALYTICS_DATA: type_prefix = "analytics"; break;
        case FeedbackType::SCREENSHOT_FEEDBACK: type_prefix = "screenshot"; break;
        case FeedbackType::VOICE_FEEDBACK: type_prefix = "voice"; break;
    }

    return type_prefix + "_" + std::to_string(timestamp) + "_" + std::to_string(rand() % 10000);
}

void FeedbackCollectionManager::process_feedback_data(const std::string& session_id) {
    utils::Logger::get_instance().debug("Processing feedback data for session: " + session_id);

    // Save feedback data to files
    save_feedback_data(session_id);

    // Analyze patterns
    analyze_feedback_patterns();

    // Check for immediate actions
    check_for_immediate_actions(session_id);

    // Anonymize sensitive data
    anonymize_sensitive_data();
}

void FeedbackCollectionManager::analyze_feedback_patterns() {
    utils::Logger::get_instance().info("Analyzing feedback patterns");

    // Analyze satisfaction trends
    analyze_satisfaction_trends();

    // Identify common issues
    identify_common_issues();

    // Detect usage patterns
    aggregate_usage_statistics();

    // Generate insights
    auto insights = generate_insights();
    for (const auto& insight : insights) {
        utils::Logger::get_instance().info("Insight: " + insight);
    }
}

void FeedbackCollectionManager::trigger_follow_up_actions(const std::string& session_id) {
    utils::Logger::get_instance().info("Triggering follow-up actions for session: " + session_id);

    // Check for critical issues
    auto bugs = get_bug_reports(FeedbackPriority::CRITICAL);
    if (!bugs.empty()) {
        utils::Logger::get_instance().warning("Critical bugs detected - immediate attention required");
        // In a real implementation, this would send alerts to the development team
    }

    // Check for urgent feature requests
    auto features = get_feature_requests(FeedbackPriority::CRITICAL);
    if (!features.empty()) {
        utils::Logger::get_instance().info("Urgent feature requests detected");
        // In a real implementation, this would escalate to product management
    }
}

void FeedbackCollectionManager::anonymize_sensitive_data() {
    utils::Logger::get_instance().debug("Anonymizing sensitive data");

    // In a real implementation, this would:
    // - Remove user identifiers from analytics data
    // - Anonymize IP addresses
    // - Remove personally identifiable information
    // - Aggregate data where appropriate
}

bool FeedbackCollectionManager::should_collect_feedback(const std::string& user_id) const {
    // Use sampling rate to determine if feedback should be collected
    if (user_sampling_rate_ >= 1.0) {
        return true;
    }

    // Simple random sampling based on user_id hash
    std::hash<std::string> hasher;
    size_t hash_value = hasher(user_id);
    double random_value = static_cast<double>(hash_value % 10000) / 10000.0;

    return random_value <= user_sampling_rate_;
}

// Analytics Processing
void FeedbackCollectionManager::aggregate_usage_statistics() {
    utils::Logger::get_instance().debug("Aggregating usage statistics");

    // Aggregate feature usage data
    std::map<std::string, FeatureUsageData> aggregated_features;
    for (const auto& [session_id, features] : feature_usage_) {
        for (const auto& feature : features) {
            if (aggregated_features.find(feature.feature_id) == aggregated_features.end()) {
                aggregated_features[feature.feature_id] = feature;
            } else {
                auto& agg_feature = aggregated_features[feature.feature_id];
                agg_feature.usage_count += feature.usage_count;
                agg_feature.total_usage_time += feature.total_usage_time;
                agg_feature.error_count += feature.error_count;
                agg_feature.help_request_count += feature.help_request_count;
                agg_feature.last_used = std::max(agg_feature.last_used, feature.last_used);
            }
        }
    }

    // Calculate average session times
    for (auto& [feature_id, feature] : aggregated_features) {
        if (feature.usage_count > 0) {
            feature.average_session_time = feature.total_usage_time / feature.usage_count;
        }
    }

    utils::Logger::get_instance().info("Aggregated usage statistics for " +
                                     std::to_string(aggregated_features.size()) + " features");
}

void FeedbackCollectionManager::calculate_satisfaction_trends() {
    utils::Logger::get_instance().debug("Calculating satisfaction trends");

    if (satisfaction_data_.empty()) {
        return;
    }

    // Group satisfaction data by time periods (e.g., weekly)
    std::map<std::string, std::vector<SatisfactionMetrics>> time_grouped_data;

    for (const auto& [feedback_id, metrics] : satisfaction_data_) {
        auto time = std::chrono::system_clock::to_time_t(metrics.collection_time);
        std::tm* tm = std::localtime(&time);
        char week_key[20];
        std::strftime(week_key, sizeof(week_key), "%Y-%W", tm);

        time_grouped_data[week_key].push_back(metrics);
    }

    // Calculate trends
    std::vector<double> weekly_satisfaction;
    for (const auto& [week, metrics_list] : time_grouped_data) {
        double week_total = 0.0;
        for (const auto& metrics : metrics_list) {
            week_total += metrics.overall_satisfaction;
        }
        double week_average = week_total / metrics_list.size();
        weekly_satisfaction.push_back(week_average);
    }

    // Analyze trend direction
    if (weekly_satisfaction.size() >= 2) {
        double recent_avg = weekly_satisfaction.back();
        double previous_avg = weekly_satisfaction[weekly_satisfaction.size() - 2];

        if (recent_avg > previous_avg + 0.5) {
            utils::Logger::get_instance().info("Positive satisfaction trend detected");
        } else if (recent_avg < previous_avg - 0.5) {
            utils::Logger::get_instance().warning("Negative satisfaction trend detected");
        }
    }
}

void FeedbackCollectionManager::identify_feature_adoption_patterns() {
    utils::Logger::get_instance().debug("Identifying feature adoption patterns");

    // Analyze feature usage over time
    std::map<std::string, std::vector<std::pair<std::chrono::system_clock::time_point, int>>> feature_usage_timeline;

    for (const auto& [session_id, features] : feature_usage_) {
        for (const auto& feature : features) {
            feature_usage_timeline[feature.feature_id].emplace_back(feature.first_used, feature.usage_count);
        }
    }

    // Identify adoption patterns
    for (const auto& [feature_id, timeline] : feature_usage_timeline) {
        if (timeline.size() < 2) continue;

        // Sort by time
        auto sorted_timeline = timeline;
        std::sort(sorted_timeline.begin(), sorted_timeline.end());

        // Calculate adoption rate
        double adoption_rate = 0.0;
        for (size_t i = 1; i < sorted_timeline.size(); ++i) {
            auto time_diff = std::chrono::duration_cast<std::chrono::hours>(
                sorted_timeline[i].first - sorted_timeline[i-1].first);
            double usage_diff = sorted_timeline[i].second - sorted_timeline[i-1].second;

            if (time_diff.count() > 0) {
                adoption_rate += usage_diff / time_diff.count();
            }
        }

        utils::Logger::get_instance().debug("Feature " + feature_id + " adoption rate: " +
                                          std::to_string(adoption_rate));
    }
}

void FeedbackCollectionManager::detect_usability_issues() {
    utils::Logger::get_instance().debug("Detecting usability issues");

    // Analyze error rates by feature
    std::map<std::string, std::pair<int, int>> feature_error_stats; // feature_id -> (errors, total_usage)

    for (const auto& [session_id, features] : feature_usage_) {
        for (const auto& feature : features) {
            auto& stats = feature_error_stats[feature.feature_id];
            stats.first += feature.error_count;
            stats.second += feature.usage_count;
        }
    }

    // Identify features with high error rates
    for (const auto& [feature_id, stats] : feature_error_stats) {
        if (stats.second > 10) { // Only consider features with sufficient usage
            double error_rate = static_cast<double>(stats.first) / stats.second;

            if (error_rate > 0.1) { // 10% error rate threshold
                utils::Logger::get_instance().warning("High error rate detected for feature: " + feature_id +
                                                     " (" + std::to_string(error_rate * 100) + "%)");
            }
        }
    }

    // Analyze help request patterns
    std::map<std::string, int> help_request_counts;
    for (const auto& [session_id, features] : feature_usage_) {
        for (const auto& feature : features) {
            help_request_counts[feature.feature_id] += feature.help_request_count;
        }
    }

    // Identify features requiring frequent help
    for (const auto& [feature_id, help_count] : help_request_counts) {
        if (help_count > 5) {
            utils::Logger::get_instance().info("Feature requiring frequent help: " + feature_id +
                                               " (" + std::to_string(help_count) + " requests)");
        }
    }
}

// Export methods
void FeedbackCollectionManager::export_feedback_as_json(const std::string& output_path) {
    std::ofstream json_file(output_path);
    if (!json_file.is_open()) {
        utils::Logger::get_instance().error("Failed to create JSON file: " + output_path);
        return;
    }

    json_file << "{\n";
    json_file << "  \"export_timestamp\": \"" << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\",\n";

    // Export satisfaction data
    json_file << "  \"satisfaction_data\": [\n";
    bool first = true;
    for (const auto& [feedback_id, metrics] : satisfaction_data_) {
        if (!first) json_file << ",\n";
        json_file << "    {\n";
        json_file << "      \"feedback_id\": \"" << feedback_id << "\",\n";
        json_file << "      \"overall_satisfaction\": " << metrics.overall_satisfaction << ",\n";
        json_file << "      \"ease_of_use\": " << metrics.ease_of_use << ",\n";
        json_file << "      \"collection_time\": \"" << std::chrono::system_clock::to_time_t(metrics.collection_time) << "\"\n";
        json_file << "    }";
        first = false;
    }
    json_file << "\n  ],\n";

    // Export bug reports
    json_file << "  \"bug_reports\": [\n";
    first = true;
    for (const auto& [session_id, bugs] : bug_reports_) {
        for (const auto& bug : bugs) {
            if (!first) json_file << ",\n";
            json_file << "    {\n";
            json_file << "      \"bug_id\": \"" << bug.bug_id << "\",\n";
            json_file << "      \"title\": \"" << bug.title << "\",\n";
            json_file << "      \"priority\": " << static_cast<int>(bug.priority) << ",\n";
            json_file << "      \"status\": \"" << bug.status << "\"\n";
            json_file << "    }";
            first = false;
        }
    }
    json_file << "\n  ]\n";

    json_file << "}\n";
    json_file.close();

    utils::Logger::get_instance().info("Exported feedback data to JSON: " + output_path);
}

void FeedbackCollectionManager::export_feedback_as_csv(const std::string& output_path) {
    std::ofstream csv_file(output_path);
    if (!csv_file.is_open()) {
        utils::Logger::get_instance().error("Failed to create CSV file: " + output_path);
        return;
    }

    // Export satisfaction data
    csv_file << "Type,ID,Data,Session,Timestamp\n";
    for (const auto& [feedback_id, metrics] : satisfaction_data_) {
        csv_file << "Satisfaction," << feedback_id << "," << metrics.overall_satisfaction << ","
                << "various," << std::chrono::system_clock::to_time_t(metrics.collection_time) << "\n";
    }

    // Export bug reports
    for (const auto& [session_id, bugs] : bug_reports_) {
        for (const auto& bug : bugs) {
            csv_file << "Bug," << bug.bug_id << ",\"" << bug.title << "\"," << session_id << ","
                    << std::chrono::system_clock::to_time_t(bug.reported_time) << "\n";
        }
    }

    // Export feature usage
    for (const auto& [session_id, features] : feature_usage_) {
        for (const auto& feature : features) {
            csv_file << "Usage," << feature.feature_id << "," << feature.usage_count << "," << session_id << ","
                    << std::chrono::system_clock::to_time_t(feature.first_used) << "\n";
        }
    }

    csv_file.close();

    utils::Logger::get_instance().info("Exported feedback data to CSV: " + output_path);
}

// Report generation methods
std::string FeedbackCollectionManager::generate_weekly_feedback_report() {
    std::ostringstream report;

    report << "=== Weekly Feedback Report ===\n\n";
    report << "Generated: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\n\n";

    auto analytics = generate_feedback_analytics();
    auto insights = generate_insights();
    auto issues = identify_common_issues();

    report << "=== Analytics Summary ===\n";
    report << "Average Satisfaction: " << analytics["average_satisfaction"] << "\n";
    report << "Total Bug Reports: " << analytics["total_bug_reports"] << "\n";
    report << "Critical Bug Rate: " << (analytics["critical_bug_rate"] * 100) << "%\n";
    report << "Survey Completion Rate: " << (analytics["survey_completion_rate"] * 100) << "%\n\n";

    report << "=== Key Insights ===\n";
    for (const auto& insight : insights) {
        report << "- " << insight << "\n";
    }
    report << "\n";

    report << "=== Common Issues ===\n";
    for (const auto& issue : issues) {
        report << "- " << issue << "\n";
    }
    report << "\n";

    report << "=== Top Priorities ===\n";
    auto priorities = prioritize_improvements();
    for (const auto& priority : priorities) {
        report << "- " << priority << "\n";
    }

    return report.str();
}

std::string FeedbackCollectionManager::generate_monthly_feedback_report() {
    std::ostringstream report;

    report << "=== Monthly Feedback Report ===\n\n";
    report << "Generated: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\n\n";

    auto analytics = generate_feedback_analytics();
    auto bugs = get_bug_reports();
    auto features = get_feature_requests();

    report << "=== Monthly Analytics ===\n";
    report << "Average Satisfaction: " << analytics["average_satisfaction"] << "\n";
    report << "Total Bug Reports: " << analytics["total_bug_reports"] << "\n";
    report << "Critical Bug Rate: " << (analytics["critical_bug_rate"] * 100) << "%\n";
    report << "Survey Completion Rate: " << (analytics["survey_completion_rate"] * 100) << "%\n\n";

    report << "=== Bug Report Summary ===\n";
    std::map<std::string, int> bug_status_counts;
    for (const auto& bug : bugs) {
        bug_status_counts[bug.status]++;
    }
    for (const auto& [status, count] : bug_status_counts) {
        report << status << ": " << count << "\n";
    }
    report << "\n";

    report << "=== Feature Request Summary ===\n";
    std::map<std::string, int> feature_status_counts;
    for (const auto& feature : features) {
        feature_status_counts[feature.status]++;
    }
    for (const auto& [status, count] : feature_status_counts) {
        report << status << ": " << count << "\n";
    }
    report << "\n";

    report << "=== Trend Analysis ===\n";
    report << "Satisfaction trends: [Analysis would go here]\n";
    report << "Feature adoption: [Analysis would go here]\n";
    report << "Usage patterns: [Analysis would go here]\n\n";

    report << "=== Recommendations ===\n";
    auto recommendations = prioritize_improvements();
    for (const auto& rec : recommendations) {
        report << "- " << rec << "\n";
    }

    return report.str();
}

std::string FeedbackCollectionManager::generate_general_feedback_report() {
    std::ostringstream report;

    report << "=== General Feedback Report ===\n\n";
    report << "Generated: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\n\n";

    auto analytics = generate_feedback_analytics();

    report << "=== Summary Statistics ===\n";
    report << "Total Satisfaction Records: " << satisfaction_data_.size() << "\n";
    report << "Total Bug Reports: " << analytics["total_bug_reports"] << "\n";
    report << "Total Feature Requests: " << feature_requests_.size() << "\n";
    report << "Total Survey Responses: " << survey_responses_.size() << "\n\n";

    return report.str();
}

void FeedbackCollectionManager::save_feedback_data(const std::string& session_id) {
    // In a real implementation, this would save data to a database
    // For now, we'll save to files
    std::string filename = "uat_data/feedback/session_" + session_id + ".json";

    utils::Logger::get_instance().debug("Saving feedback data for session: " + session_id);

    // File saving logic would go here
    // This is a placeholder for the actual implementation
}

void FeedbackCollectionManager::check_for_immediate_actions(const std::string& session_id) {
    // Check for critical issues that require immediate attention
    auto session_bugs = bug_reports_[session_id];
    for (const auto& bug : session_bugs) {
        if (bug.priority == FeedbackPriority::CRITICAL) {
            utils::Logger::get_instance().error("CRITICAL BUG DETECTED: " + bug.title);
            // In a real implementation, this would trigger immediate alerts
        }
    }

    // Check for patterns indicating urgent issues
    auto session_features = feature_usage_[session_id];
    int total_errors = 0;
    int total_usage = 0;

    for (const auto& feature : session_features) {
        total_errors += feature.error_count;
        total_usage += feature.usage_count;
    }

    if (total_usage > 0 && static_cast<double>(total_errors) / total_usage > 0.2) {
        utils::Logger::get_instance().warning("High error rate in session: " + session_id);
    }
}

} // namespace uat
} // namespace turbo_snail