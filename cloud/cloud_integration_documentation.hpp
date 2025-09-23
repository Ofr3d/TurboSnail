#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <optional>
#include <variant>
#include <sstream>
#include <iomanip>
#include <fstream>

namespace TurboSnail {
namespace Cloud {

/**
 * @brief Documentation types
 */
enum class DocumentationType {
    API_REFERENCE,
    USER_GUIDE,
    DEVELOPER_GUIDE,
    DEPLOYMENT_GUIDE,
    TROUBLESHOOTING,
    BEST_PRACTICES,
    SECURITY_GUIDE,
    COMPLIANCE_GUIDE,
    INTEGRATION_GUIDE,
    RELEASE_NOTES,
    FAQ,
    TUTORIALS,
    EXAMPLES,
    ARCHITECTURE_OVERVIEW,
    PERFORMANCE_GUIDE
};

/**
 * @brief Documentation formats
 */
enum class DocumentationFormat {
    HTML,
    MARKDOWN,
    PDF,
    XML,
    JSON,
    PLAIN_TEXT
};

/**
 * @brief Documentation audience types
 */
enum class AudienceType {
    DEVELOPERS,
    SYSTEM_ADMINISTRATORS,
    END_USERS,
    SECURITY_TEAM,
    COMPLIANCE_OFFICERS,
    PRODUCT_MANAGERS,
    SUPPORT_TEAM,
    PARTNERS,
    INTEGRATORS
};

/**
 * @brief Documentation section structure
 */
struct DocumentationSection {
    std::string section_id;
    std::string title;
    std::string content;
    std::vector<std::string> subsections;
    std::map<std::string, std::string> metadata;
    std::vector<std::string> tags;
    std::chrono::system_clock::time_point last_updated;
    std::string last_updated_by;
    int reading_time_minutes = 0;
    std::vector<std::string> related_sections;
};

/**
 * @brief Documentation structure
 */
struct Documentation {
    std::string doc_id;
    std::string title;
    std::string version;
    DocumentationType type;
    DocumentationFormat format;
    AudienceType audience;
    std::vector<DocumentationSection> sections;
    std::map<std::string, std::string> metadata;
    std::vector<std::string> authors;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::string status; // DRAFT, REVIEW, PUBLISHED, ARCHIVED
    int total_pages = 0;
    std::string table_of_contents;
    std::vector<std::string> keywords;
    std::vector<std::string> references;
};

/**
 * @brief API endpoint documentation
 */
struct ApiEndpointDoc {
    std::string endpoint_id;
    std::string method; // GET, POST, PUT, DELETE, etc.
    std::string path;
    std::string description;
    std::vector<std::string> parameters;
    std::map<std::string, std::string> request_body;
    std::map<std::string, std::string> response_body;
    std::vector<std::string> error_codes;
    std::vector<std::string> examples;
    std::vector<std::string> authentication_requirements;
    std::vector<std::string> rate_limits;
    std::string version;
    bool is_deprecated = false;
    std::string deprecation_message;
    std::vector<std::string> related_endpoints;
};

/**
 * @brief Code example structure
 */
struct CodeExample {
    std::string example_id;
    std::string title;
    std::string description;
    std::string language;
    std::string code;
    std::vector<std::string> dependencies;
    std::vector<std::string> imports;
    std::map<std::string, std::string> configuration;
    std::vector<std::string> expected_output;
    std::vector<std::string> notes;
    std::string difficulty_level; // BEGINNER, INTERMEDIATE, ADVANCED
    std::chrono::system_clock::time_point created_at;
    std::string created_by;
    bool is_verified = false;
    std::string verification_notes;
};

/**
 * @brief Tutorial structure
 */
struct Tutorial {
    std::string tutorial_id;
    std::string title;
    std::string description;
    std::vector<std::string> prerequisites;
    std::vector<std::string> learning_objectives;
    std::vector<std::string> steps;
    std::vector<CodeExample> code_examples;
    std::vector<std::string> resources;
    std::string difficulty_level;
    int estimated_time_minutes = 0;
    std::vector<std::string> tags;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::string author;
    bool is_published = false;
    int completion_count = 0;
    double average_rating = 0.0;
};

/**
 * @brief Configuration documentation
 */
struct ConfigurationDoc {
    std::string config_id;
    std::string name;
    std::string description;
    std::map<std::string, std::string> parameters;
    std::map<std::string, std::string> default_values;
    std::map<std::string, std::string> validation_rules;
    std::vector<std::string> examples;
    std::vector<std::string> best_practices;
    std::vector<std::string> common_issues;
    std::string component;
    std::string version;
    bool is_required = false;
    std::vector<std::string> dependencies;
};

/**
 * @brief Troubleshooting guide structure
 */
struct TroubleshootingGuide {
    std::string guide_id;
    std::string title;
    std::string problem_description;
    std::vector<std::string> symptoms;
    std::vector<std::string> causes;
    std::vector<std::string> solutions;
    std::vector<std::string> prevention_steps;
    std::vector<std::string> related_problems;
    std::string severity_level; // LOW, MEDIUM, HIGH, CRITICAL
    std::vector<std::string> affected_components;
    std::string component;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::string author;
    bool is_verified = false;
    int usage_count = 0;
    double success_rate = 0.0;
};

/**
 * @brief Best practice structure
 */
struct BestPractice {
    std::string practice_id;
    std::string title;
    std::string description;
    std::string category;
    std::string implementation;
    std::vector<std::string> benefits;
    std::vector<std::string> considerations;
    std::vector<std::string> examples;
    std::vector<std::string> anti_patterns;
    std::string priority_level; // MUST, SHOULD, COULD, WON'T
    std::vector<std::string> related_practices;
    std::vector<std::string> tags;
    std::chrono::system_clock::time_point created_at;
    std::string author;
    bool is_enforced = false;
    std::string enforcement_mechanism;
};

/**
 * @brief Cloud Integration Documentation System
 *
 * Comprehensive documentation system for the TurboSnail cloud integration
 * with API references, user guides, tutorials, and troubleshooting.
 */
class CloudIntegrationDocumentation {
public:
    CloudIntegrationDocumentation();
    ~CloudIntegrationDocumentation();

    // Core Operations
    bool initialize();
    void shutdown();

    // Documentation Management
    bool createDocumentation(const Documentation& doc);
    bool updateDocumentation(const std::string& doc_id,
                           const Documentation& updated_doc);
    bool deleteDocumentation(const std::string& doc_id);
    Documentation getDocumentation(const std::string& doc_id);
    std::vector<Documentation> getAllDocumentation();
    std::vector<Documentation> getDocumentationByType(DocumentationType type);
    std::vector<Documentation> getDocumentationByAudience(AudienceType audience);

    // Section Management
    bool addSection(const std::string& doc_id, const DocumentationSection& section);
    bool updateSection(const std::string& doc_id, const std::string& section_id,
                      const DocumentationSection& updated_section);
    bool deleteSection(const std::string& doc_id, const std::string& section_id);
    std::vector<DocumentationSection> getSections(const std::string& doc_id);

    // API Documentation
    bool addApiEndpoint(const ApiEndpointDoc& endpoint);
    bool updateApiEndpoint(const std::string& endpoint_id,
                          const ApiEndpointDoc& updated_endpoint);
    bool deleteApiEndpoint(const std::string& endpoint_id);
    ApiEndpointDoc getApiEndpoint(const std::string& endpoint_id);
    std::vector<ApiEndpointDoc> getAllApiEndpoints();
    std::vector<ApiEndpointDoc> getApiEndpointsByMethod(const std::string& method);

    // Code Examples
    bool addCodeExample(const CodeExample& example);
    bool updateCodeExample(const std::string& example_id,
                          const CodeExample& updated_example);
    bool deleteCodeExample(const std::string& example_id);
    CodeExample getCodeExample(const std::string& example_id);
    std::vector<CodeExample> getAllCodeExamples();
    std::vector<CodeExample> getCodeExamplesByLanguage(const std::string& language);

    // Tutorials
    bool createTutorial(const Tutorial& tutorial);
    bool updateTutorial(const std::string& tutorial_id,
                        const Tutorial& updated_tutorial);
    bool deleteTutorial(const std::string& tutorial_id);
    Tutorial getTutorial(const std::string& tutorial_id);
    std::vector<Tutorial> getAllTutorials();
    std::vector<Tutorial> getTutorialsByDifficulty(const std::string& difficulty);

    // Configuration Documentation
    bool addConfigurationDoc(const ConfigurationDoc& config);
    bool updateConfigurationDoc(const std::string& config_id,
                                const ConfigurationDoc& updated_config);
    bool deleteConfigurationDoc(const std::string& config_id);
    ConfigurationDoc getConfigurationDoc(const std::string& config_id);
    std::vector<ConfigurationDoc> getAllConfigurationDocs();
    std::vector<ConfigurationDoc> getConfigurationsByComponent(const std::string& component);

    // Troubleshooting Guides
    bool addTroubleshootingGuide(const TroubleshootingGuide& guide);
    bool updateTroubleshootingGuide(const std::string& guide_id,
                                   const TroubleshootingGuide& updated_guide);
    bool deleteTroubleshootingGuide(const std::string& guide_id);
    TroubleshootingGuide getTroubleshootingGuide(const std::string& guide_id);
    std::vector<TroubleshootingGuide> getAllTroubleshootingGuides();
    std::vector<TroubleshootingGuide> getGuidesByComponent(const std::string& component);

    // Best Practices
    bool addBestPractice(const BestPractice& practice);
    bool updateBestPractice(const std::string& practice_id,
                           const BestPractice& updated_practice);
    bool deleteBestPractice(const std::string& practice_id);
    BestPractice getBestPractice(const std::string& practice_id);
    std::vector<BestPractice> getAllBestPractices();
    std::vector<BestPractice> getPracticesByCategory(const std::string& category);

    // Search and Discovery
    std::vector<Documentation> searchDocumentation(const std::string& query);
    std::vector<DocumentationSection> searchSections(const std::string& query);
    std::vector<CodeExample> searchCodeExamples(const std::string& query);
    std::vector<Tutorial> searchTutorials(const std::string& query);

    // Content Generation
    bool generateApiReference();
    bool generateUserGuide();
    bool generateDeveloperGuide();
    bool generateDeploymentGuide();
    bool generateSecurityGuide();
    bool generateComplianceGuide();
    bool generateBestPracticesGuide();
    bool generateTroubleshootingGuide();
    bool generateReleaseNotes();

    // Content Validation
    bool validateDocumentation(const std::string& doc_id);
    bool validateCodeExample(const std::string& example_id);
    bool validateTutorial(const std::string& tutorial_id);
    bool validateApiEndpoint(const std::string& endpoint_id);
    std::vector<std::string> getValidationIssues(const std::string& doc_id);

    // Content Export
    bool exportDocumentation(const std::string& doc_id,
                            DocumentationFormat format,
                            const std::string& output_file);
    bool exportAllDocumentation(DocumentationFormat format,
                               const std::string& output_directory);
    bool exportApiReference(DocumentationFormat format,
                           const std::string& output_file);
    bool exportTutorials(DocumentationFormat format,
                        const std::string& output_file);

    // Content Import
    bool importDocumentation(const std::string& filename);
    bool importMarkdownDocumentation(const std::string& directory);
    bool importOpenApiSpec(const std::string& spec_file);

    // Version Management
    bool createVersion(const std::string& doc_id, const std::string& version);
    bool revertToVersion(const std::string& doc_id, const std::string& version);
    std::vector<std::string> getVersions(const std::string& doc_id);
    bool compareVersions(const std::string& doc_id,
                        const std::string& version1,
                        const std::string& version2);

    // Collaboration Features
    bool addComment(const std::string& doc_id, const std::string& section_id,
                   const std::string& comment);
    bool addReviewRequest(const std::string& doc_id, const std::string& reviewer);
    bool approveDocumentation(const std::string& doc_id, const std::string& reviewer);
    bool rejectDocumentation(const std::string& doc_id, const std::string& reviewer,
                            const std::string& reason);
    std::vector<std::string> getComments(const std::string& doc_id,
                                       const std::string& section_id);
    std::vector<std::string> getReviewers(const std::string& doc_id);

    // Analytics and Metrics
    std::map<std::string, int> getDocumentationMetrics();
    std::map<std::string, int> getUsageStatistics();
    std::vector<std::string> getPopularDocumentation();
    std::vector<std::string> getOutdatedDocumentation();
    std::vector<std::string> getIncompleteDocumentation();

    // Content Recommendations
    std::vector<Documentation> getRecommendedDocumentation(const std::string& user_id);
    std::vector<Tutorial> getRecommendedTutorials(const std::string& user_id);
    std::vector<CodeExample> getRecommendedCodeExamples(const std::string& user_id);

    // Content Scheduling
    bool scheduleContentUpdate(const std::string& doc_id,
                              const std::chrono::system_clock::time_point& schedule_time);
    bool scheduleContentReview(const std::string& doc_id,
                              const std::chrono::system_clock::time_point& review_time);
    std::vector<std::string> getScheduledUpdates();
    std::vector<std::string> getPendingReviews();

    // Content Localization
    bool translateDocumentation(const std::string& doc_id, const std::string& language);
    std::vector<std::string> getSupportedLanguages();
    std::vector<std::string> getAvailableTranslations(const std::string& doc_id);

    // Content Quality Assurance
    bool runGrammarCheck(const std::string& doc_id);
    bool runSpellCheck(const std::string& doc_id);
    bool runAccessibilityCheck(const std::string& doc_id);
    std::vector<std::string> getQualityIssues(const std::string& doc_id);

    // Integration with Development Tools
    bool generateMarkdownFiles(const std::string& output_directory);
    bool generateOpenApiSpec(const std::string& output_file);
    bool generateSwaggerUi(const std::string& output_directory);
    bool generateTypeScriptTypes(const std::string& output_file);
    bool generatePythonClient(const std::string& output_directory);

    // Notifications and Alerts
    bool setupDocumentationAlerts(const std::map<std::string, std::string>& config);
    bool sendDocumentationUpdateNotification(const std::string& doc_id);
    bool sendDocumentationExpirationAlert(const std::string& doc_id);
    bool sendDocumentationQualityAlert(const std::string& doc_id);

    // Backup and Recovery
    bool createDocumentationBackup(const std::string& backup_id);
    bool restoreDocumentationBackup(const std::string& backup_id);
    std::vector<std::string> getAvailableBackups();
    bool scheduleAutomaticBackups(const std::string& schedule);

private:
    std::atomic<bool> is_initialized_;
    std::mutex doc_mutex_;

    // Storage for documentation
    std::map<std::string, Documentation> documents_;
    std::map<std::string, ApiEndpointDoc> api_endpoints_;
    std::map<std::string, CodeExample> code_examples_;
    std::map<std::string, Tutorial> tutorials_;
    std::map<std::string, ConfigurationDoc> configurations_;
    std::map<std::string, TroubleshootingGuide> troubleshooting_guides_;
    std::map<std::string, BestPractice> best_practices_;

    // Version control
    std::map<std::string, std::map<std::string, Documentation>> document_versions_;

    // Comments and reviews
    std::map<std::string, std::map<std::string, std::vector<std::string>>> comments_;
    std::map<std::string, std::vector<std::string>> reviewers_;
    std::map<std::string, std::map<std::string, bool>> approvals_;

    // Analytics data
    std::map<std::string, int> view_counts_;
    std::map<std::string, int> download_counts_;
    std::map<std::string, std::chrono::system_clock::time_point> last_accessed_;

    // Scheduled tasks
    std::map<std::string, std::chrono::system_clock::time_point> scheduled_updates_;
    std::map<std::string, std::chrono::system_clock::time_point> scheduled_reviews_;

    // Internal methods
    bool validateDocumentationStructure(const Documentation& doc);
    bool validateSectionContent(const DocumentationSection& section);
    bool validateApiEndpointStructure(const ApiEndpointDoc& endpoint);
    bool validateCodeExampleSyntax(const CodeExample& example);

    std::string generateDocumentationId();
    std::string generateSectionId();
    std::string generateApiEndpointId();
    std::string generateCodeExampleId();
    std::string generateTutorialId();

    std::string formatDocumentationContent(const Documentation& doc,
                                          DocumentationFormat format);
    std::string formatSectionContent(const DocumentationSection& section,
                                    DocumentationFormat format);
    std::string formatApiEndpointContent(const ApiEndpointDoc& endpoint,
                                        DocumentationFormat format);

    bool createOutputDirectory(const std::string& path);
    bool writeContentToFile(const std::string& filename, const std::string& content);

    std::string generateTableOfContents(const Documentation& doc);
    std::string generateApiReferenceHtml();
    std::string generateUserGuideHtml();
    std::string generateDeveloperGuideHtml();

    void initializeDefaultContent();
    void createApiReference();
    void createUserGuides();
    void createDeveloperGuides();
    void createTroubleshootingGuides();
    void createBestPractices();
    void createTutorials();

    std::vector<std::string> extractKeywords(const std::string& content);
    int calculateReadingTime(const std::string& content);
    bool isDocumentationOutdated(const Documentation& doc);
    bool hasValidationIssues(const Documentation& doc);

    // Search utilities
    std::vector<std::string> tokenizeQuery(const std::string& query);
    double calculateRelevanceScore(const std::string& content,
                                  const std::vector<std::string>& tokens);
    bool matchesQuery(const std::string& content, const std::string& query);

    // Template generation
    std::string generateHtmlTemplate(const std::string& title, const std::string& content);
    std::string generateMarkdownTemplate(const std::string& title, const std::string& content);
    std::string generateJsonTemplate(const std::map<std::string, std::string>& data);

    // Utility methods
    std::string getCurrentTimestamp();
    std::string sanitizeFilename(const std::string& filename);
    std::string escapeHtml(const std::string& input);
    std::string escapeMarkdown(const std::string& input);
    std::string truncateText(const std::string& text, int max_length);

    // Thread-safe operations
    template<typename T>
    void threadSafeStore(const std::string& key, const T& value,
                        std::map<std::string, T>& storage);

    template<typename T>
    std::optional<T> threadSafeRetrieve(const std::string& key,
                                       const std::map<std::string, T>& storage);

    template<typename T>
    bool threadSafeRemove(const std::string& key, std::map<std::string, T>& storage);
};

} // namespace Cloud
} // namespace TurboSnail