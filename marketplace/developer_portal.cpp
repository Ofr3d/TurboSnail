/**
 * @file developer_portal.cpp
 * @brief Implementation of developer portal
 */

#include "developer_portal.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <random>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace marketplace {

DeveloperPortal& DeveloperPortal::getInstance() {
    static DeveloperPortal instance;
    return instance;
}

DeveloperPortal::DeveloperPortal() {
    // Initialize with default paths
    m_base_path = "marketplace/portal";
    m_data_path = m_base_path / "data";
}

DeveloperPortal::~DeveloperPortal() {
    shutdown();
}

bool DeveloperPortal::initialize(const std::string& base_path) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_initialized) {
        return true;
    }

    m_base_path = base_path;
    m_data_path = m_base_path / "data";

    // Create data structure
    if (!createDataStructure()) {
        return false;
    }

    // Load data
    if (!loadData()) {
        return false;
    }

    // Initialize with sample data
    initializeSampleData();

    m_initialized = true;
    return true;
}

void DeveloperPortal::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_initialized) {
        return;
    }

    // Save data
    saveData();

    m_initialized = false;
}

bool DeveloperPortal::isInitialized() const {
    return m_initialized;
}

bool DeveloperPortal::createDataStructure() {
    try {
        std::filesystem::create_directories(m_base_path);
        std::filesystem::create_directories(m_data_path);
        std::filesystem::create_directories(m_base_path / "sdks");
        std::filesystem::create_directories(m_base_path / "documentation");
        std::filesystem::create_directories(m_base_path / "examples");
        std::filesystem::create_directories(m_base_path / "tutorials");
        std::filesystem::create_directories(m_base_path / "submissions");
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool DeveloperPortal::loadData() {
    std::lock_guard<std::mutex> lock(m_data_mutex);

    try {
        // Load configuration
        std::filesystem::path config_path = m_data_path / "config.json";
        if (std::filesystem::exists(config_path)) {
            std::ifstream file(config_path);
            json config_json;
            file >> config_json;

            for (auto& item : config_json.items()) {
                m_config[item.key()] = item.value().get<std::string>();
            }
        }

        // Load other data files would go here
        // For now, we'll use sample data

        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool DeveloperPortal::saveData() {
    std::lock_guard<std::mutex> lock(m_data_mutex);

    try {
        // Save configuration
        json config_json;
        for (const auto& pair : m_config) {
            config_json[pair.first] = pair.second;
        }

        std::filesystem::path config_path = m_data_path / "config.json";
        std::ofstream file(config_path);
        file << std::setw(4) << config_json << std::endl;

        // Save other data files would go here

        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

void DeveloperPortal::initializeSampleData() {
    // Create sample SDK
    DeveloperSDK sdk1;
    sdk1.version = "1.0.0";
    sdk1.download_url = "/api/portal/sdk/1.0.0/download";
    sdk1.documentation_url = "/docs/sdk/1.0.0";
    sdk1.release_notes = "Initial release of TurboSnail Plugin SDK";
    sdk1.minimum_turbosnail_version = "1.0.0";
    sdk1.supported_platforms = {"Windows", "Linux", "macOS"};
    sdk1.included_examples = {"HelloWorld", "BasicPlugin", "AdvancedPlugin"};
    sdk1.file_size = "15.5 MB";
    sdk1.checksum = "sha256:abc123...";
    sdk1.published_at = "2024-01-15T10:00:00Z";
    sdk1.is_latest = true;
    sdk1.is_beta = false;

    m_sdks[sdk1.version] = sdk1;

    // Create sample documentation
    DocumentationSection doc1;
    doc1.id = "getting-started";
    doc1.title = "Getting Started with Plugin Development";
    doc1.content = "Welcome to the TurboSnail Plugin Development Guide...";
    doc1.category = "Getting Started";
    doc1.reading_time_minutes = 15;
    doc1.difficulty_level = 1;
    doc1.tags = {"basics", "introduction", "setup"};
    doc1.prerequisites = {"C++ programming", "Basic understanding of 3D concepts"};
    doc1.last_updated = "2024-01-15T10:00:00Z";
    doc1.view_count = 1250;
    doc1.related_sections = {"plugin-architecture", "first-plugin"};

    m_documentation[doc1.id] = doc1;

    DocumentationSection doc2;
    doc2.id = "plugin-architecture";
    doc2.title = "Plugin Architecture Overview";
    doc2.content = "TurboSnail plugins are built on a modular architecture...";
    doc2.category = "Architecture";
    doc2.reading_time_minutes = 20;
    doc2.difficulty_level = 2;
    doc2.tags = {"architecture", "design", "patterns"};
    doc2.prerequisites = {"getting-started"};
    doc2.last_updated = "2024-01-16T14:30:00Z";
    doc2.view_count = 980;
    doc2.related_sections = {"getting-started", "interfaces", "lifecycle"};

    m_documentation[doc2.id] = doc2;

    // Create sample code example
    CodeExample example1;
    example1.id = "hello-world";
    example1.title = "Hello World Plugin";
    example1.description = "A simple 'Hello World' plugin that demonstrates the basic structure";
    example1.language = "C++";
    example1.code = "#include <turbo_snail/plugin_interface.hpp>\n\n// Plugin implementation...";
    example1.files = {"main.cpp", "CMakeLists.txt", "plugin.json"};
    example1.category = "Basic";
    example1.difficulty = "Beginner";
    example1.tags = {"hello-world", "basic", "introduction"};
    example1.last_updated = "2024-01-15T12:00:00Z";
    example1.view_count = 2100;
    example1.related_examples = {"basic-plugin", "advanced-plugin"};

    m_examples[example1.id] = example1;

    // Create sample tutorial
    DeveloperTutorial tutorial1;
    tutorial1.id = "first-plugin-tutorial";
    tutorial1.title = "Create Your First Plugin";
    tutorial1.description = "Learn how to create and publish your first TurboSnail plugin";
    tutorial1.category = "Getting Started";
    tutorial1.duration_minutes = 45;
    tutorial1.difficulty_level = 1;
    tutorial1.chapters = {"Introduction", "Setting up the environment", "Creating the plugin", "Testing", "Publishing"};
    tutorial1.prerequisites = {"C++ programming", "Basic command line knowledge"};
    tutorial1.outcomes = {"Understand plugin architecture", "Create a working plugin", "Submit to marketplace"};
    tutorial1.tags = {"beginner", "tutorial", "first-plugin"};
    tutorial1.thumbnail_url = "/tutorials/first-plugin/thumbnail.jpg";
    tutorial1.video_url = "/tutorials/first-plugin/video.mp4";
    tutorial1.author = "TurboSnail Team";
    tutorial1.published_at = "2024-01-15T10:00:00Z";
    tutorial1.last_updated = "2024-01-20T15:00:00Z";
    tutorial1.completion_count = 450;
    tutorial1.average_rating = 4.7;

    m_tutorials[tutorial1.id] = tutorial1;
}

// SDK Management
bool DeveloperPortal::publishSDK(const DeveloperSDK& sdk) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!validateSDK(sdk)) {
        return false;
    }

    // If this is marked as latest, unmark other SDKs
    if (sdk.is_latest) {
        for (auto& pair : m_sdks) {
            pair.second.is_latest = false;
        }
    }

    m_sdks[sdk.version] = sdk;
    saveData();

    if (m_sdk_published_callback) {
        m_sdk_published_callback(sdk);
    }

    return true;
}

bool DeveloperPortal::updateSDK(const std::string& version, const DeveloperSDK& sdk) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_sdks.find(version) == m_sdks.end()) {
        return false;
    }

    if (!validateSDK(sdk)) {
        return false;
    }

    // If this is marked as latest, unmark other SDKs
    if (sdk.is_latest) {
        for (auto& pair : m_sdks) {
            if (pair.first != version) {
                pair.second.is_latest = false;
            }
        }
    }

    m_sdks[version] = sdk;
    saveData();

    return true;
}

bool DeveloperPortal::deleteSDK(const std::string& version) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_sdks.find(version) == m_sdks.end()) {
        return false;
    }

    m_sdks.erase(version);
    saveData();

    return true;
}

DeveloperSDK DeveloperPortal::getSDK(const std::string& version) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_sdks.find(version);
    if (it == m_sdks.end()) {
        return DeveloperSDK();
    }

    return it->second;
}

DeveloperSDK DeveloperPortal::getLatestSDK() {
    std::lock_guard<std::mutex> lock(m_mutex);

    for (const auto& pair : m_sdks) {
        if (pair.second.is_latest) {
            return pair.second;
        }
    }

    return DeveloperSDK();
}

std::vector<DeveloperSDK> DeveloperPortal::getAllSDKs() {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<DeveloperSDK> sdks;
    for (const auto& pair : m_sdks) {
        sdks.push_back(pair.second);
    }

    // Sort by version (newest first)
    std::sort(sdks.begin(), sdks.end(),
             [](const DeveloperSDK& a, const DeveloperSDK& b) {
                 return a.version > b.version;
             });

    return sdks;
}

// Documentation Management
bool DeveloperPortal::publishDocumentation(const DocumentationSection& section) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!validateDocumentation(section)) {
        return false;
    }

    m_documentation[section.id] = section;
    saveData();

    return true;
}

bool DeveloperPortal::updateDocumentation(const std::string& id, const DocumentationSection& section) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_documentation.find(id) == m_documentation.end()) {
        return false;
    }

    if (!validateDocumentation(section)) {
        return false;
    }

    m_documentation[id] = section;
    saveData();

    return true;
}

bool DeveloperPortal::deleteDocumentation(const std::string& id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_documentation.find(id) == m_documentation.end()) {
        return false;
    }

    m_documentation.erase(id);
    saveData();

    return true;
}

DocumentationSection DeveloperPortal::getDocumentation(const std::string& id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_documentation.find(id);
    if (it == m_documentation.end()) {
        return DocumentationSection();
    }

    return it->second;
}

std::vector<DocumentationSection> DeveloperPortal::getAllDocumentation() {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<DocumentationSection> docs;
    for (const auto& pair : m_documentation) {
        docs.push_back(pair.second);
    }

    return docs;
}

std::vector<DocumentationSection> DeveloperPortal::getDocumentationByCategory(const std::string& category) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<DocumentationSection> docs;
    for (const auto& pair : m_documentation) {
        if (pair.second.category == category) {
            docs.push_back(pair.second);
        }
    }

    return docs;
}

std::vector<DocumentationSection> DeveloperPortal::searchDocumentation(const std::string& query) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<DocumentationSection> results;
    std::vector<std::string> tokens = tokenizeSearchQuery(query);

    for (const auto& pair : m_documentation) {
        const auto& doc = pair.second;

        // Search in title, description, and content
        std::string searchable_text = doc.title + " " + doc.description + " " + doc.content;
        for (const auto& tag : doc.tags) {
            searchable_text += " " + tag;
        }

        if (matchesSearchQuery(searchable_text, tokens)) {
            results.push_back(doc);
        }
    }

    // Sort by relevance
    std::sort(results.begin(), results.end(),
             [&tokens, this](const DocumentationSection& a, const DocumentationSection& b) {
                 double relevance_a = calculateSearchRelevance(a.title + " " + a.description, tokens);
                 double relevance_b = calculateSearchRelevance(b.title + " " + b.description, tokens);
                 return relevance_a > relevance_b;
             });

    return results;
}

// Code Examples Management
bool DeveloperPortal::publishExample(const CodeExample& example) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!validateExample(example)) {
        return false;
    }

    m_examples[example.id] = example;
    saveData();

    return true;
}

CodeExample DeveloperPortal::getExample(const std::string& id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_examples.find(id);
    if (it == m_examples.end()) {
        return CodeExample();
    }

    return it->second;
}

std::vector<CodeExample> DeveloperPortal::getAllExamples() {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<CodeExample> examples;
    for (const auto& pair : m_examples) {
        examples.push_back(pair.second);
    }

    return examples;
}

std::vector<CodeExample> DeveloperPortal::getExamplesByCategory(const std::string& category) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<CodeExample> examples;
    for (const auto& pair : m_examples) {
        if (pair.second.category == category) {
            examples.push_back(pair.second);
        }
    }

    return examples;
}

std::vector<CodeExample> DeveloperPortal::getExamplesByLanguage(const std::string& language) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<CodeExample> examples;
    for (const auto& pair : m_examples) {
        if (pair.second.language == language) {
            examples.push_back(pair.second);
        }
    }

    return examples;
}

std::vector<CodeExample> DeveloperPortal::searchExamples(const std::string& query) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<CodeExample> results;
    std::vector<std::string> tokens = tokenizeSearchQuery(query);

    for (const auto& pair : m_examples) {
        const auto& example = pair.second;

        // Search in title, description, code, and tags
        std::string searchable_text = example.title + " " + example.description + " " + example.code;
        for (const auto& tag : example.tags) {
            searchable_text += " " + tag;
        }

        if (matchesSearchQuery(searchable_text, tokens)) {
            results.push_back(example);
        }
    }

    // Sort by relevance
    std::sort(results.begin(), results.end(),
             [&tokens, this](const CodeExample& a, const CodeExample& b) {
                 double relevance_a = calculateSearchRelevance(a.title + " " + a.description, tokens);
                 double relevance_b = calculateSearchRelevance(b.title + " " + b.description, tokens);
                 return relevance_a > relevance_b;
             });

    return results;
}

// Tutorial Management
bool DeveloperPortal::publishTutorial(const DeveloperTutorial& tutorial) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!validateTutorial(tutorial)) {
        return false;
    }

    m_tutorials[tutorial.id] = tutorial;
    saveData();

    return true;
}

DeveloperTutorial DeveloperPortal::getTutorial(const std::string& id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_tutorials.find(id);
    if (it == m_tutorials.end()) {
        return DeveloperTutorial();
    }

    return it->second;
}

std::vector<DeveloperTutorial> DeveloperPortal::getAllTutorials() {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<DeveloperTutorial> tutorials;
    for (const auto& pair : m_tutorials) {
        tutorials.push_back(pair.second);
    }

    return tutorials;
}

std::vector<DeveloperTutorial> DeveloperPortal::getTutorialsByCategory(const std::string& category) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<DeveloperTutorial> tutorials;
    for (const auto& pair : m_tutorials) {
        if (pair.second.category == category) {
            tutorials.push_back(pair.second);
        }
    }

    return tutorials;
}

std::vector<DeveloperTutorial> DeveloperPortal::getTutorialsByDifficulty(int difficulty) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<DeveloperTutorial> tutorials;
    for (const auto& pair : m_tutorials) {
        if (pair.second.difficulty_level == difficulty) {
            tutorials.push_back(pair.second);
        }
    }

    return tutorials;
}

std::vector<DeveloperTutorial> DeveloperPortal::searchTutorials(const std::string& query) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<DeveloperTutorial> results;
    std::vector<std::string> tokens = tokenizeSearchQuery(query);

    for (const auto& pair : m_tutorials) {
        const auto& tutorial = pair.second;

        // Search in title, description, and tags
        std::string searchable_text = tutorial.title + " " + tutorial.description;
        for (const auto& tag : tutorial.tags) {
            searchable_text += " " + tag;
        }

        if (matchesSearchQuery(searchable_text, tokens)) {
            results.push_back(tutorial);
        }
    }

    // Sort by relevance
    std::sort(results.begin(), results.end(),
             [&tokens, this](const DeveloperTutorial& a, const DeveloperTutorial& b) {
                 double relevance_a = calculateSearchRelevance(a.title + " " + a.description, tokens);
                 double relevance_b = calculateSearchRelevance(b.title + " " + b.description, tokens);
                 return relevance_a > relevance_b;
             });

    return results;
}

// Plugin Submission Process
bool DeveloperPortal::createSubmission(const PluginSubmission& submission) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!validateSubmission(submission)) {
        return false;
    }

    PluginSubmission new_submission = submission;
    new_submission.id = generateSubmissionId();
    new_submission.submission_status = "draft";
    new_submission.submitted_at = getCurrentTimestamp();

    m_submissions[new_submission.id] = new_submission;
    saveData();

    if (m_submission_created_callback) {
        m_submission_created_callback(new_submission);
    }

    return true;
}

bool DeveloperPortal::submitForReview(const std::string& submission_id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_submissions.find(submission_id);
    if (it == m_submissions.end()) {
        return false;
    }

    it->second.submission_status = "submitted";
    saveData();

    // Start automated review process
    performAutomatedChecks(submission_id);

    return true;
}

bool DeveloperPortal::updateSubmission(const std::string& id, const PluginSubmission& submission) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_submissions.find(id) == m_submissions.end()) {
        return false;
    }

    if (!validateSubmission(submission)) {
        return false;
    }

    m_submissions[id] = submission;
    saveData();

    return true;
}

PluginSubmission DeveloperPortal::getSubmission(const std::string& id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_submissions.find(id);
    if (it == m_submissions.end()) {
        return PluginSubmission();
    }

    return it->second;
}

std::vector<PluginSubmission> DeveloperPortal::getDeveloperSubmissions(const std::string& developer_id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<PluginSubmission> submissions;
    for (const auto& pair : m_submissions) {
        if (pair.second.developer_id == developer_id) {
            submissions.push_back(pair.second);
        }
    }

    // Sort by submission date (newest first)
    std::sort(submissions.begin(), submissions.end(),
             [](const PluginSubmission& a, const PluginSubmission& b) {
                 return a.submitted_at > b.submitted_at;
             });

    return submissions;
}

// Developer Analytics
DeveloperAnalytics DeveloperPortal::getDeveloperAnalytics(const std::string& developer_id, const std::string& time_period) {
    std::lock_guard<std::mutex> lock(m_analytics_mutex);

    DeveloperAnalytics analytics;
    analytics.developer_id = developer_id;
    analytics.time_period = time_period;
    analytics.generated_at = getCurrentTimestamp();

    // Generate sample analytics data
    // In production, this would query actual usage data
    analytics.total_downloads = 1250;
    analytics.total_revenue = 2500.0;
    analytics.average_rating = 4.5;
    analytics.total_reviews = 45;

    // Plugin-specific analytics
    analytics.plugin_downloads["plugin_001"] = 800;
    analytics.plugin_downloads["plugin_002"] = 450;

    analytics.plugin_revenue["plugin_001"] = 1600.0;
    analytics.plugin_revenue["plugin_002"] = 900.0;

    analytics.plugin_views["plugin_001"] = 2500;
    analytics.plugin_views["plugin_002"] = 1800;

    analytics.plugin_ratings["plugin_001"] = 4.6;
    analytics.plugin_ratings["plugin_002"] = 4.3;

    analytics.review_counts["plugin_001"] = 28;
    analytics.review_counts["plugin_002"] = 17;

    // Geographic distribution
    analytics.top_countries = {{"US", 450}, {"DE", 280}, {"UK", 220}, {"FR", 180}, {"CA", 120}};

    // Referral sources
    analytics.top_referrers = {{"direct", 680}, {"search", 320}, {"social", 180}, {"email", 70}};

    return analytics;
}

// Developer Resources
std::string DeveloperPortal::generateSDKDownloadToken(const std::string& developer_id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::string token = generateSecureToken();
    m_sdk_tokens[token] = developer_id;

    return token;
}

bool DeveloperPortal::validateSDKDownloadToken(const std::string& token) {
    std::lock_guard<std::mutex> lock(m_mutex);

    return m_sdk_tokens.find(token) != m_sdk_tokens.end();
}

bool DeveloperPortal::incrementDocumentationViews(const std::string& section_id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_documentation.find(section_id);
    if (it == m_documentation.end()) {
        return false;
    }

    it->second.view_count++;
    saveData();

    return true;
}

bool DeveloperPortal::incrementExampleViews(const std::string& example_id) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_examples.find(example_id);
    if (it == m_examples.end()) {
        return false;
    }

    it->second.view_count++;
    saveData();

    return true;
}

// Validation Functions
bool DeveloperPortal::validateSDK(const DeveloperSDK& sdk) const {
    if (sdk.version.empty()) return false;
    if (sdk.download_url.empty()) return false;
    if (sdk.minimum_turbosnail_version.empty()) return false;
    if (sdk.supported_platforms.empty()) return false;
    if (sdk.file_size.empty()) return false;
    if (sdk.checksum.empty()) return false;
    if (sdk.published_at.empty()) return false;

    return true;
}

bool DeveloperPortal::validateDocumentation(const DocumentationSection& section) const {
    if (section.id.empty()) return false;
    if (section.title.empty()) return false;
    if (section.content.empty()) return false;
    if (section.category.empty()) return false;
    if (section.reading_time_minutes <= 0) return false;
    if (section.difficulty_level < 1 || section.difficulty_level > 5) return false;
    if (section.last_updated.empty()) return false;

    return true;
}

bool DeveloperPortal::validateExample(const CodeExample& example) const {
    if (example.id.empty()) return false;
    if (example.title.empty()) return false;
    if (example.description.empty()) return false;
    if (example.language.empty()) return false;
    if (example.code.empty()) return false;
    if (example.category.empty()) return false;
    if (example.difficulty.empty()) return false;
    if (example.last_updated.empty()) return false;

    return true;
}

bool DeveloperPortal::validateTutorial(const DeveloperTutorial& tutorial) const {
    if (tutorial.id.empty()) return false;
    if (tutorial.title.empty()) return false;
    if (tutorial.description.empty()) return false;
    if (tutorial.category.empty()) return false;
    if (tutorial.duration_minutes <= 0) return false;
    if (tutorial.difficulty_level < 1 || tutorial.difficulty_level > 5) return false;
    if (tutorial.chapters.empty()) return false;
    if (tutorial.author.empty()) return false;
    if (tutorial.published_at.empty()) return false;

    return true;
}

bool DeveloperPortal::validateSubmission(const PluginSubmission& submission) const {
    if (submission.developer_id.empty()) return false;
    if (submission.plugin_name.empty()) return false;
    if (submission.plugin_description.empty()) return false;
    if (submission.version.empty()) return false;
    if (submission.category.empty()) return false;
    if (submission.price < MIN_PLUGIN_PRICE || submission.price > MAX_PLUGIN_PRICE) return false;
    if (submission.plugin_file_path.empty()) return false;
    if (submission.license_type.empty()) return false;

    // Validate description length
    if (submission.plugin_description.length() < MIN_PLUGIN_DESCRIPTION_LENGTH ||
        submission.plugin_description.length() > MAX_PLUGIN_DESCRIPTION_LENGTH) {
        return false;
    }

    return true;
}

// Utility Functions
std::vector<std::string> DeveloperPortal::tokenizeSearchQuery(const std::string& query) const {
    std::vector<std::string> tokens;
    std::stringstream ss(query);
    std::string token;

    while (std::getline(ss, token, ' ')) {
        if (!token.empty()) {
            // Convert to lowercase
            std::transform(token.begin(), token.end(), token.begin(), ::tolower);
            tokens.push_back(token);
        }
    }

    return tokens;
}

bool DeveloperPortal::matchesSearchQuery(const std::string& text, const std::vector<std::string>& tokens) const {
    std::string lower_text = text;
    std::transform(lower_text.begin(), lower_text.end(), lower_text.begin(), ::tolower);

    for (const auto& token : tokens) {
        if (lower_text.find(token) != std::string::npos) {
            return true;
        }
    }

    return false;
}

double DeveloperPortal::calculateSearchRelevance(const std::string& text, const std::vector<std::string>& tokens) const {
    std::string lower_text = text;
    std::transform(lower_text.begin(), lower_text.end(), lower_text.begin(), ::tolower);

    double relevance = 0.0;
    for (const auto& token : tokens) {
        size_t pos = lower_text.find(token);
        if (pos != std::string::npos) {
            // Higher relevance for matches at the beginning
            if (pos < 50) {
                relevance += 2.0;
            } else {
                relevance += 1.0;
            }
        }
    }

    return relevance;
}

std::string DeveloperPortal::generateSubmissionId() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string id = "sub_";
    for (int i = 0; i < 16; ++i) {
        id += hex_chars[dis(gen)];
    }
    return id;
}

std::string DeveloperPortal::generateSecureToken() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex_chars = "0123456789abcdef";

    std::string token;
    for (int i = 0; i < 32; ++i) {
        token += hex_chars[dis(gen)];
    }
    return token;
}

std::string DeveloperPortal::getCurrentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

bool DeveloperPortal::performAutomatedChecks(const std::string& submission_id) {
    // Perform automated validation checks
    // This would include security scanning, code analysis, etc.
    return true;
}

// Configuration Management
void DeveloperPortal::setPortalConfig(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(m_mutex);

    m_config[key] = value;
    saveData();
}

std::string DeveloperPortal::getPortalConfig(const std::string& key) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_config.find(key);
    if (it == m_config.end()) {
        return "";
    }

    return it->second;
}

} // namespace marketplace
} // namespace turbo_snail