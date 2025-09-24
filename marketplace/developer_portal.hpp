/**
 * @file developer_portal.hpp
 * @brief Developer portal for TurboSnail plugin marketplace
 *
 * This file implements the developer portal which provides resources,
 * documentation, and tools for plugin developers.
 */

#ifndef TURBOSNAIL_DEVELOPER_PORTAL_HPP
#define TURBOSNAIL_DEVELOPER_PORTAL_HPP

#include "marketplace_web_interface.hpp"
#include "plugin_store.hpp"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <filesystem>

namespace turbo_snail {
namespace marketplace {

/**
 * @brief Developer SDK information
 */
struct DeveloperSDK {
    std::string version;
    std::string download_url;
    std::string documentation_url;
    std::string release_notes;
    std::string minimum_turbosnail_version;
    std::vector<std::string> supported_platforms;
    std::vector<std::string> included_examples;
    std::string file_size;
    std::string checksum;
    std::string published_at;
    bool is_latest;
    bool is_beta;
};

/**
 * @brief Developer documentation section
 */
struct DocumentationSection {
    std::string id;
    std::string title;
    std::string content;
    std::string category;
    int reading_time_minutes;
    int difficulty_level; // 1-5
    std::vector<std::string> tags;
    std::vector<std::string> prerequisites;
    std::string last_updated;
    int view_count;
    std::vector<std::string> related_sections;
};

/**
 * @brief Code example
 */
struct CodeExample {
    std::string id;
    std::string title;
    std::string description;
    std::string language;
    std::string code;
    std::vector<std::string> files;
    std::string category;
    std::string difficulty;
    std::vector<std::string> tags;
    std::string last_updated;
    int view_count;
    std::vector<std::string> related_examples;
};

/**
 * @brief Developer tutorial
 */
struct DeveloperTutorial {
    std::string id;
    std::string title;
    std::string description;
    std::string category;
    int duration_minutes;
    int difficulty_level;
    std::vector<std::string> chapters;
    std::vector<std::string> prerequisites;
    std::vector<std::string> outcomes;
    std::vector<std::string> tags;
    std::string thumbnail_url;
    std::string video_url;
    std::string author;
    std::string published_at;
    std::string last_updated;
    int completion_count;
    double average_rating;
};

/**
 * @brief Developer analytics data
 */
struct DeveloperAnalytics {
    std::string developer_id;
    std::string time_period; // "day", "week", "month", "year"
    std::unordered_map<std::string, int> plugin_downloads;
    std::unordered_map<std::string, double> plugin_revenue;
    std::unordered_map<std::string, int> plugin_views;
    std::unordered_map<std::string, double> plugin_ratings;
    std::unordered_map<std::string, std::vector<int>> rating_distribution;
    std::unordered_map<std::string, int> review_counts;
    std::unordered_map<std::string, std::vector<std::pair<std::string, int>>> daily_downloads;
    std::unordered_map<std::string, std::vector<std::pair<std::string, double>>> daily_revenue;
    std::vector<std::pair<std::string, int>> top_countries;
    std::vector<std::pair<std::string, int>> top_referrers;
    int total_downloads;
    double total_revenue;
    double average_rating;
    int total_reviews;
    std::string generated_at;
};

/**
 * @brief Developer submission data
 */
struct PluginSubmission {
    std::string id;
    std::string developer_id;
    std::string plugin_name;
    std::string plugin_description;
    std::string version;
    std::string category;
    double price;
    std::string currency;
    std::vector<std::string> tags;
    std::vector<std::string> screenshots;
    std::string plugin_file_path;
    std::string thumbnail_path;
    std::string release_notes;
    std::string documentation_url;
    std::string support_url;
    std::string license_type;
    std::vector<std::string> compatible_versions;
    std::string submission_status; // "draft", "submitted", "under_review", "approved", "rejected"
    std::string submitted_at;
    std::string reviewed_at;
    std::string reviewer_notes;
    std::string rejection_reason;
    bool is_update;
    std::string original_plugin_id;
};

/**
 * @brief Developer review process
 */
struct ReviewProcess {
    std::string id;
    std::string submission_id;
    std::string reviewer_id;
    std::string status; // "pending", "in_progress", "completed", "escalated"
    std::vector<std::string> review_steps;
    std::unordered_map<std::string, bool> step_results;
    std::unordered_map<std::string, std::string> step_notes;
    std::string overall_notes;
    std::string started_at;
    std::string completed_at;
    std::string decision; // "approve", "reject", "request_changes"
    std::vector<std::string> required_changes;
    std::vector<std::string> recommendations;
    int score;
    int max_score;
};

/**
 * @brief Developer portal class
 */
class DeveloperPortal {
public:
    static DeveloperPortal& getInstance();

    // Portal lifecycle
    bool initialize(const std::string& base_path);
    void shutdown();
    bool isInitialized() const;

    // SDK management
    bool publishSDK(const DeveloperSDK& sdk);
    bool updateSDK(const std::string& version, const DeveloperSDK& sdk);
    bool deleteSDK(const std::string& version);
    DeveloperSDK getSDK(const std::string& version);
    DeveloperSDK getLatestSDK();
    std::vector<DeveloperSDK> getAllSDKs();
    std::vector<DeveloperSDK> getSDKHistory();

    // Documentation management
    bool publishDocumentation(const DocumentationSection& section);
    bool updateDocumentation(const std::string& id, const DocumentationSection& section);
    bool deleteDocumentation(const std::string& id);
    DocumentationSection getDocumentation(const std::string& id);
    std::vector<DocumentationSection> getAllDocumentation();
    std::vector<DocumentationSection> getDocumentationByCategory(const std::string& category);
    std::vector<DocumentationSection> searchDocumentation(const std::string& query);
    std::vector<DocumentationSection> getRelatedDocumentation(const std::string& section_id);

    // Code examples management
    bool publishExample(const CodeExample& example);
    bool updateExample(const std::string& id, const CodeExample& example);
    bool deleteExample(const std::string& id);
    CodeExample getExample(const std::string& id);
    std::vector<CodeExample> getAllExamples();
    std::vector<CodeExample> getExamplesByCategory(const std::string& category);
    std::vector<CodeExample> getExamplesByLanguage(const std::string& language);
    std::vector<CodeExample> searchExamples(const std::string& query);

    // Tutorial management
    bool publishTutorial(const DeveloperTutorial& tutorial);
    bool updateTutorial(const std::string& id, const DeveloperTutorial& tutorial);
    bool deleteTutorial(const std::string& id);
    DeveloperTutorial getTutorial(const std::string& id);
    std::vector<DeveloperTutorial> getAllTutorials();
    std::vector<DeveloperTutorial> getTutorialsByCategory(const std::string& category);
    std::vector<DeveloperTutorial> getTutorialsByDifficulty(int difficulty);
    std::vector<DeveloperTutorial> searchTutorials(const std::string& query);

    // Developer analytics
    DeveloperAnalytics getDeveloperAnalytics(const std::string& developer_id, const std::string& time_period = "month");
    std::vector<std::pair<std::string, int>> getDownloadHistory(const std::string& plugin_id, const std::string& time_period = "month");
    std::vector<std::pair<std::string, double>> getRevenueHistory(const std::string& plugin_id, const std::string& time_period = "month");
    std::unordered_map<std::string, int> getGeographicDistribution(const std::string& plugin_id);
    std::unordered_map<std::string, int> getReferralSources(const std::string& plugin_id);

    // Plugin submission process
    bool createSubmission(const PluginSubmission& submission);
    bool updateSubmission(const std::string& id, const PluginSubmission& submission);
    bool deleteSubmission(const std::string& id);
    PluginSubmission getSubmission(const std::string& id);
    std::vector<PluginSubmission> getDeveloperSubmissions(const std::string& developer_id);
    bool submitForReview(const std::string& submission_id);
    bool withdrawSubmission(const std::string& submission_id);
    bool resubmitSubmission(const std::string& submission_id, const PluginSubmission& updated_submission);

    // Review process management
    bool startReview(const std::string& submission_id, const std::string& reviewer_id);
    bool updateReviewProgress(const std::string& review_id, const std::string& step_id, bool result, const std::string& notes);
    bool completeReview(const std::string& review_id, const std::string& decision, const std::string& notes);
    bool escalateReview(const std::string& review_id, const std::string& reason);
    ReviewProcess getReview(const std::string& review_id);
    std::vector<ReviewProcess> getSubmissionReviews(const std::string& submission_id);
    std::vector<ReviewProcess> getReviewerReviews(const std::string& reviewer_id);

    // Developer resources
    std::string generateSDKDownloadToken(const std::string& developer_id);
    bool validateSDKDownloadToken(const std::string& token);
    std::string getSDKDownloadUrl(const std::string& version, const std::string& token);
    bool incrementDocumentationViews(const std::string& section_id);
    bool incrementExampleViews(const std::string& example_id);
    bool incrementTutorialCompletions(const std::string& tutorial_id);

    // Developer support
    bool createSupportTicket(const std::string& developer_id, const std::string& subject, const std::string& message);
    bool updateSupportTicket(const std::string& ticket_id, const std::string& status, const std::string& response);
    std::vector<std::pair<std::string, std::string>> getDeveloperTickets(const std::string& developer_id);
    bool scheduleDeveloperCall(const std::string& developer_id, const std::string& preferred_time);
    bool cancelDeveloperCall(const std::string& call_id);

    // Community features
    bool joinDeveloperCommunity(const std::string& developer_id);
    bool leaveDeveloperCommunity(const std::string& developer_id);
    std::vector<DeveloperInfo> getCommunityMembers();
    bool postToCommunityForum(const std::string& developer_id, const std::string& title, const std::string& content);
    std::vector<std::pair<std::string, std::string>> getCommunityPosts();

    // Configuration
    void setPortalConfig(const std::string& key, const std::string& value);
    std::string getPortalConfig(const std::string& key) const;
    bool loadPortalConfig(const std::string& config_path);
    bool savePortalConfig(const std::string& config_path) const;

    // Event callbacks
    void setSubmissionCreatedCallback(std::function<void(const PluginSubmission&)> callback);
    void setSubmissionReviewedCallback(std::function<void(const PluginSubmission&, const ReviewProcess&)> callback);
    void setSDKPublishedCallback(std::function<void(const DeveloperSDK&)> callback);

private:
    DeveloperPortal();
    ~DeveloperPortal();
    DeveloperPortal(const DeveloperPortal&) = delete;
    DeveloperPortal& operator=(const DeveloperPortal&) = delete;

    // Data management
    bool loadData();
    bool saveData();
    bool createDataStructure();

    // Validation
    bool validateSDK(const DeveloperSDK& sdk) const;
    bool validateDocumentation(const DocumentationSection& section) const;
    bool validateExample(const CodeExample& example) const;
    bool validateTutorial(const DeveloperTutorial& tutorial) const;
    bool validateSubmission(const PluginSubmission& submission) const;

    // Search utilities
    std::vector<std::string> tokenizeSearchQuery(const std::string& query) const;
    bool matchesSearchQuery(const std::string& text, const std::vector<std::string>& tokens) const;
    double calculateSearchRelevance(const std::string& text, const std::vector<std::string>& tokens) const;

    // Analytics generation
    DeveloperAnalytics generateAnalytics(const std::string& developer_id, const std::string& time_period);
    std::vector<std::pair<std::string, int>> generateTimeSeriesData(const std::string& plugin_id, const std::string& metric, const std::string& time_period);

    // Review process automation
    bool performAutomatedChecks(const std::string& submission_id);
    bool runStaticAnalysis(const std::string& plugin_path);
    bool runSecurityScan(const std::string& plugin_path);
    bool runPerformanceTest(const std::string& plugin_path);
    bool validatePluginMetadata(const std::string& plugin_path);

    // File operations
    bool saveSDKFile(const std::string& version, const std::vector<uint8_t>& data);
    std::vector<uint8_t> loadSDKFile(const std::string& version);
    bool saveDocumentationFile(const std::string& id, const std::string& content);
    std::string loadDocumentationFile(const std::string& id);
    bool saveExampleFile(const std::string& id, const std::string& code);
    std::string loadExampleFile(const std::string& id);

    // Token management
    std::string generateSecureToken();
    bool isTokenValid(const std::string& token) const;
    void cleanupExpiredTokens();

    // Threading
    mutable std::mutex m_mutex;
    mutable std::mutex m_data_mutex;
    mutable std::mutex m_analytics_mutex;

    // Portal state
    bool m_initialized = false;
    std::filesystem::path m_base_path;
    std::filesystem::path m_data_path;

    // Data storage
    std::unordered_map<std::string, DeveloperSDK> m_sdks;
    std::unordered_map<std::string, DocumentationSection> m_documentation;
    std::unordered_map<std::string, CodeExample> m_examples;
    std::unordered_map<std::string, DeveloperTutorial> m_tutorials;
    std::unordered_map<std::string, PluginSubmission> m_submissions;
    std::unordered_map<std::string, ReviewProcess> m_reviews;
    std::unordered_map<std::string, std::string> m_sdk_tokens;
    std::unordered_map<std::string, std::string> m_config;

    // Callbacks
    std::function<void(const PluginSubmission&)> m_submission_created_callback;
    std::function<void(const PluginSubmission&, const ReviewProcess&)> m_submission_reviewed_callback;
    std::function<void(const DeveloperSDK&)> m_sdk_published_callback;

    // Constants
    static constexpr int SDK_TOKEN_EXPIRY_HOURS = 24;
    static constexpr int MAX_TOKEN_GENERATIONS_PER_DAY = 10;
    static constexpr int MIN_PLUGIN_DESCRIPTION_LENGTH = 50;
    static constexpr int MAX_PLUGIN_DESCRIPTION_LENGTH = 5000;
    static constexpr double MIN_PLUGIN_PRICE = 0.0;
    static constexpr double MAX_PLUGIN_PRICE = 999.99;
};

} // namespace marketplace
} // namespace turbo_snail

#endif // TURBOSNAIL_DEVELOPER_PORTAL_HPP