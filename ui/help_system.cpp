/**
 * @file help_system.cpp
 * @brief Interactive help system for TurboSnail
 *
 * This file implements a comprehensive help system with context-sensitive help,
 * interactive tutorials, and feature discovery tools.
 */

#include "help_system.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <thread>

namespace turbo_snail {

// HelpTopic Implementation

HelpTopic::HelpTopic(const std::string& id, const std::string& title,
                    const std::string& content, HelpCategory category,
                    const std::vector<std::string>& keywords)
    : m_id(id), m_title(title), m_content(content), m_category(category),
      m_keywords(keywords), m_views(0), m_rating(0.0), m_rating_count(0) {

    // Extract search terms from title and content
    extractSearchTerms();
}

void HelpTopic::addRelatedTopic(const std::string& topic_id) {
    m_related_topics.push_back(topic_id);
}

void HelpTopic::addScreenshot(const std::string& screenshot_path) {
    m_screenshots.push_back(screenshot_path);
}

void HelpTopic::addVideoLink(const std::string& video_url) {
    m_video_links.push_back(video_url);
}

bool HelpTopic::matchesQuery(const std::string& query) const {
    std::string lower_query = toLower(query);

    // Search in ID
    if (toLower(m_id).find(lower_query) != std::string::npos) {
        return true;
    }

    // Search in title
    if (toLower(m_title).find(lower_query) != std::string::npos) {
        return true;
    }

    // Search in content
    if (toLower(m_content).find(lower_query) != std::string::npos) {
        return true;
    }

    // Search in keywords
    for (const auto& keyword : m_keywords) {
        if (toLower(keyword).find(lower_query) != std::string::npos) {
            return true;
        }
    }

    // Search in search terms
    for (const auto& term : m_search_terms) {
        if (term.find(lower_query) != std::string::npos) {
            return true;
        }
    }

    return false;
}

double HelpTopic::getRelevanceScore(const std::string& query) const {
    std::string lower_query = toLower(query);
    double score = 0.0;

    // Title matches are most important
    if (toLower(m_title).find(lower_query) != std::string::npos) {
        score += 10.0;
    }

    // Keyword matches are important
    for (const auto& keyword : m_keywords) {
        if (toLower(keyword).find(lower_query) != std::string::npos) {
            score += 5.0;
        }
    }

    // ID matches
    if (toLower(m_id).find(lower_query) != std::string::npos) {
        score += 3.0;
    }

    // Content matches
    size_t content_matches = 0;
    std::string lower_content = toLower(m_content);
    size_t pos = lower_content.find(lower_query);
    while (pos != std::string::npos) {
        content_matches++;
        pos = lower_content.find(lower_query, pos + 1);
    }
    score += content_matches * 0.1;

    // Boost based on popularity
    score += std::log(m_views + 1) * 0.1;

    // Boost based on rating
    score += m_rating * 0.5;

    return score;
}

void HelpTopic::incrementViews() {
    m_views++;
}

void HelpTopic::setRating(double rating) {
    if (rating >= 1.0 && rating <= 5.0) {
        m_rating_count++;
        m_rating = ((m_rating * (m_rating_count - 1)) + rating) / m_rating_count;
    }
}

std::string HelpTopic::toLower(const std::string& str) const {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

void HelpTopic::extractSearchTerms() {
    // Extract words from title and content
    std::istringstream iss(m_title + " " + m_content);
    std::string word;

    while (iss >> word) {
        // Clean up word
        std::string clean_word;
        for (char c : word) {
            if (std::isalnum(c)) {
                clean_word += std::tolower(c);
            }
        }

        if (clean_word.length() > 2) { // Skip very short words
            m_search_terms.insert(clean_word);
        }
    }
}

// HelpSystem Implementation

HelpSystem::HelpSystem() {
    Logger::info("Initializing Help System");

    // Initialize default help topics
    initializeDefaultTopics();

    // Load help content
    loadHelpContent();

    Logger::info("Help System initialized with {} topics", m_topics.size());
}

HelpSystem::~HelpSystem() {
    saveHelpContent();
    Logger::info("Help System shutdown");
}

bool HelpSystem::initialize() {
    PerformanceTimer timer;
    timer.start();

    try {
        // Load help content from files
        loadHelpContent();

        // Build search index
        buildSearchIndex();

        // Initialize tutorials
        initializeTutorials();

        // Initialize feature discovery
        initializeFeatureDiscovery();

        timer.stop();
        Logger::info("Help System initialized in {} ms", timer.elapsedMilliseconds());
        return true;

    } catch (const std::exception& e) {
        Logger::error("Failed to initialize Help System: {}", e.what());
        return false;
    }
}

std::vector<HelpTopic> HelpSystem::searchTopics(const std::string& query,
                                               int max_results) {
    std::vector<HelpTopic> results;

    if (query.empty()) {
        return results;
    }

    // Score all topics
    std::vector<std::pair<double, HelpTopic>> scored_topics;
    for (const auto& topic : m_topics) {
        if (topic.matchesQuery(query)) {
            double score = topic.getRelevanceScore(query);
            scored_topics.emplace_back(score, topic);
        }
    }

    // Sort by relevance score (descending)
    std::sort(scored_topics.begin(), scored_topics.end(),
              [](const auto& a, const auto& b) {
                  return a.first > b.first;
              });

    // Return top results
    int count = std::min(max_results, static_cast<int>(scored_topics.size()));
    for (int i = 0; i < count; ++i) {
        results.push_back(scored_topics[i].second);
        // Update view count
        getTopic(scored_topics[i].second.getId())->incrementViews();
    }

    return results;
}

HelpTopic* HelpSystem::getTopic(const std::string& topic_id) {
    auto it = m_topics_map.find(topic_id);
    if (it != m_topics_map.end()) {
        return &(it->second);
    }
    return nullptr;
}

std::vector<HelpTopic> HelpSystem::getTopicsByCategory(HelpCategory category) {
    std::vector<HelpTopic> result;
    for (const auto& topic : m_topics) {
        if (topic.getCategory() == category) {
            result.push_back(topic);
        }
    }
    return result;
}

std::vector<HelpTopic> HelpSystem::getPopularTopics(int max_count) {
    std::vector<HelpTopic> sorted_topics = m_topics;

    // Sort by view count (descending)
    std::sort(sorted_topics.begin(), sorted_topics.end(),
              [](const HelpTopic& a, const HelpTopic& b) {
                  return a.getViews() > b.getViews();
              });

    // Return top results
    int count = std::min(max_count, static_cast<int>(sorted_topics.size()));
    return std::vector<HelpTopic>(sorted_topics.begin(), sorted_topics.begin() + count);
}

std::vector<HelpTopic> HelpSystem::getRelatedTopics(const std::string& topic_id) {
    std::vector<HelpTopic> result;

    HelpTopic* topic = getTopic(topic_id);
    if (!topic) {
        return result;
    }

    // Get related topics
    for (const auto& related_id : topic->getRelatedTopics()) {
        HelpTopic* related = getTopic(related_id);
        if (related) {
            result.push_back(*related);
        }
    }

    return result;
}

bool HelpSystem::addTopic(const HelpTopic& topic) {
    try {
        m_topics.push_back(topic);
        m_topics_map[topic.getId()] = topic;
        buildSearchIndex();
        Logger::info("Added help topic: {}", topic.getId());
        return true;
    } catch (const std::exception& e) {
        Logger::error("Failed to add help topic: {}", e.what());
        return false;
    }
}

bool HelpSystem::removeTopic(const std::string& topic_id) {
    auto it = m_topics_map.find(topic_id);
    if (it == m_topics_map.end()) {
        return false;
    }

    // Remove from vector
    m_topics.erase(std::remove_if(m_topics.begin(), m_topics.end(),
                                   [&topic_id](const HelpTopic& topic) {
                                       return topic.getId() == topic_id;
                                   }), m_topics.end());

    // Remove from map
    m_topics_map.erase(it);

    // Rebuild search index
    buildSearchIndex();

    Logger::info("Removed help topic: {}", topic_id);
    return true;
}

bool HelpSystem::updateTopic(const std::string& topic_id, const HelpTopic& updated_topic) {
    auto it = m_topics_map.find(topic_id);
    if (it == m_topics_map.end()) {
        return false;
    }

    // Update topic
    it->second = updated_topic;

    // Update in vector
    for (auto& topic : m_topics) {
        if (topic.getId() == topic_id) {
            topic = updated_topic;
            break;
        }
    }

    // Rebuild search index
    buildSearchIndex();

    Logger::info("Updated help topic: {}", topic_id);
    return true;
}

void HelpSystem::setRating(const std::string& topic_id, double rating) {
    HelpTopic* topic = getTopic(topic_id);
    if (topic) {
        topic->setRating(rating);
        saveHelpContent();
    }
}

// Context-Sensitive Help

std::vector<HelpTopic> HelpSystem::getContextHelp(const std::string& context_id) {
    std::vector<HelpTopic> result;

    auto it = m_context_map.find(context_id);
    if (it != m_context_map.end()) {
        for (const auto& topic_id : it->second) {
            HelpTopic* topic = getTopic(topic_id);
            if (topic) {
                result.push_back(*topic);
            }
        }
    }

    return result;
}

bool HelpSystem::registerContext(const std::string& context_id,
                               const std::vector<std::string>& topic_ids) {
    try {
        m_context_map[context_id] = topic_ids;
        Logger::debug("Registered context: {} with {} topics",
                     context_id, topic_ids.size());
        return true;
    } catch (const std::exception& e) {
        Logger::error("Failed to register context {}: {}", context_id, e.what());
        return false;
    }
}

bool HelpSystem::showContextHelp(const std::string& context_id) {
    auto topics = getContextHelp(context_id);
    if (topics.empty()) {
        Logger::warning("No help topics found for context: {}", context_id);
        return false;
    }

    // Show the first (most relevant) topic
    return showHelpTopic(topics[0].getId());
}

// Interactive Tutorials

std::vector<Tutorial> HelpSystem::getAvailableTutorials() {
    return m_tutorials;
}

bool HelpSystem::startTutorial(const std::string& tutorial_id) {
    auto it = m_tutorial_map.find(tutorial_id);
    if (it == m_tutorial_map.end()) {
        Logger::error("Tutorial not found: {}", tutorial_id);
        return false;
    }

    m_current_tutorial = tutorial_id;
    m_tutorial_progress[tutorial_id] = 0;

    // Notify tutorial started
    if (m_tutorial_callback) {
        m_tutorial_callback(tutorial_id, TutorialEvent::STARTED, 0);
    }

    Logger::info("Started tutorial: {}", tutorial_id);
    return true;
}

bool HelpSystem::completeTutorialStep(const std::string& tutorial_id) {
    auto it = m_tutorial_map.find(tutorial_id);
    if (it == m_tutorial_map.end()) {
        return false;
    }

    int& progress = m_tutorial_progress[tutorial_id];
    int total_steps = it->second.getStepCount();

    if (progress < total_steps) {
        progress++;

        // Notify step completed
        if (m_tutorial_callback) {
            m_tutorial_callback(tutorial_id, TutorialEvent::STEP_COMPLETED, progress);
        }

        Logger::info("Tutorial step completed: {} ({}/{})",
                     tutorial_id, progress, total_steps);

        // Check if tutorial is completed
        if (progress >= total_steps) {
            completeTutorial(tutorial_id);
        }

        return true;
    }

    return false;
}

bool HelpSystem::completeTutorial(const std::string& tutorial_id) {
    auto it = m_tutorial_map.find(tutorial_id);
    if (it == m_tutorial_map.end()) {
        return false;
    }

    // Mark as completed
    m_completed_tutorials.insert(tutorial_id);

    // Notify completion
    if (m_tutorial_callback) {
        m_tutorial_callback(tutorial_id, TutorialEvent::COMPLETED,
                          it->second.getStepCount());
    }

    Logger::info("Tutorial completed: {}", tutorial_id);
    return true;
}

bool HelpSystem::isTutorialCompleted(const std::string& tutorial_id) const {
    return m_completed_tutorials.find(tutorial_id) != m_completed_tutorials.end();
}

int HelpSystem::getTutorialProgress(const std::string& tutorial_id) const {
    auto it = m_tutorial_progress.find(tutorial_id);
    if (it != m_tutorial_progress.end()) {
        return it->second;
    }
    return 0;
}

void HelpSystem::setTutorialCallback(TutorialCallback callback) {
    m_tutorial_callback = callback;
}

// Feature Discovery

std::vector<FeatureTip> HelpSystem::getFeaturedFeatures() {
    std::vector<FeatureTip> result;

    // Get features that haven't been discovered yet
    for (const auto& tip : m_feature_tips) {
        if (m_discovered_features.find(tip.getId()) == m_discovered_features.end()) {
            result.push_back(tip);
        }
    }

    // Sort by priority
    std::sort(result.begin(), result.end(),
              [](const FeatureTip& a, const FeatureTip& b) {
                  return a.getPriority() > b.getPriority();
              });

    return result;
}

bool HelpSystem::markFeatureDiscovered(const std::string& feature_id) {
    try {
        m_discovered_features.insert(feature_id);
        Logger::info("Feature discovered: {}", feature_id);
        return true;
    } catch (const std::exception& e) {
        Logger::error("Failed to mark feature as discovered: {}", e.what());
        return false;
    }
}

bool HelpSystem::showFeatureTip(const std::string& feature_id) {
    auto it = m_feature_tip_map.find(feature_id);
    if (it == m_feature_tip_map.end()) {
        return false;
    }

    // Show the feature tip
    return showHelpTopic(it->second.getHelpTopicId());
}

void HelpSystem::setFeatureDiscoveryCallback(FeatureDiscoveryCallback callback) {
    m_feature_callback = callback;
}

// Help UI Integration

bool HelpSystem::showHelpTopic(const std::string& topic_id) {
    HelpTopic* topic = getTopic(topic_id);
    if (!topic) {
        Logger::error("Help topic not found: {}", topic_id);
        return false;
    }

    // This would integrate with the actual UI system
    // For now, just log the action
    Logger::info("Showing help topic: {} - {}", topic_id, topic->getTitle());

    // Notify UI callback
    if (m_ui_callback) {
        m_ui_callback(UiEvent::SHOW_TOPIC, topic_id);
    }

    return true;
}

bool HelpSystem::showHelpSearch(const std::string& query) {
    if (query.empty()) {
        return showHelpTopic("help_index"); // Show help index
    }

    // Search for topics
    auto results = searchTopics(query, 10);

    if (results.empty()) {
        Logger::info("No help topics found for query: {}", query);
        return false;
    }

    // Show first result
    return showHelpTopic(results[0].getId());
}

bool HelpSystem::showTutorialList() {
    // This would show a list of available tutorials in the UI
    Logger::info("Showing tutorial list");

    if (m_ui_callback) {
        m_ui_callback(UiEvent::SHOW_TUTORIALS, "");
    }

    return true;
}

void HelpSystem::setUiCallback(UiCallback callback) {
    m_ui_callback = callback;
}

// Help Content Management

void HelpSystem::loadHelpContent() {
    try {
        // Load help topics from JSON files
        loadTopicsFromFile("help/topics/getting_started.json");
        loadTopicsFromFile("help/topics/basic_usage.json");
        loadTopicsFromFile("help/topics/advanced_features.json");
        loadTopicsFromFile("help/topics/troubleshooting.json");

        // Load tutorials
        loadTutorialsFromFile("help/tutorials.json");

        // Load feature tips
        loadFeatureTipsFromFile("help/feature_tips.json");

        // Load context mappings
        loadContextMappingsFromFile("help/context_mappings.json");

        Logger::info("Loaded help content successfully");

    } catch (const std::exception& e) {
        Logger::error("Failed to load help content: {}", e.what());
        // Initialize with default content
        initializeDefaultTopics();
    }
}

void HelpSystem::saveHelpContent() {
    try {
        // Save help topics to JSON
        saveTopicsToFile("help/topics/getting_started.json",
                         HelpCategory::GETTING_STARTED);
        saveTopicsToFile("help/topics/basic_usage.json",
                         HelpCategory::BASIC_USAGE);
        saveTopicsToFile("help/topics/advanced_features.json",
                         HelpCategory::ADVANCED_FEATURES);
        saveTopicsToFile("help/topics/troubleshooting.json",
                         HelpCategory::TROUBLESHOOTING);

        Logger::info("Saved help content successfully");

    } catch (const std::exception& e) {
        Logger::error("Failed to save help content: {}", e.what());
    }
}

// Private Implementation Methods

void HelpSystem::initializeDefaultTopics() {
    // Create default help topics
    HelpTopic getting_started(
        "getting_started",
        "Getting Started with TurboSnail",
        "Welcome to TurboSnail! This guide will help you get started with "
        "the world's most advanced 3D slicing software. Learn how to load models, "
        "configure settings, and generate high-quality G-code.",
        HelpCategory::GETTING_STARTED,
        {"welcome", "introduction", "beginner", "first steps"}
    );

    HelpTopic model_loading(
        "model_loading",
        "Loading 3D Models",
        "Learn how to load various 3D model formats including STL, OBJ, 3MF, "
        "and STEP files. TurboSnail supports multiple formats and provides "
        "advanced model validation and repair tools.",
        HelpCategory::BASIC_USAGE,
        {"load", "import", "STL", "OBJ", "3MF", "STEP"}
    );

    HelpTopic slicing_basics(
        "slicing_basics",
        "Slicing Basics",
        "Master the fundamentals of 3D model slicing. Understand layer height, "
        "infill patterns, support generation, and how to optimize your settings "
        "for different printing scenarios.",
        HelpCategory::BASIC_USAGE,
        {"slice", "layers", "infill", "support", "settings"}
    );

    HelpTopic advanced_optimization(
        "advanced_optimization",
        "Advanced Optimization",
        "Discover TurboSnail's powerful optimization features including AI-powered "
        "orientation, GPU acceleration, adaptive layer height, and advanced "
        "algorithms for production-quality results.",
        HelpCategory::ADVANCED_FEATURES,
        {"optimization", "AI", "GPU", "performance", "algorithms"}
    );

    HelpTopic troubleshooting(
        "troubleshooting",
        "Troubleshooting Common Issues",
        "Find solutions to common 3D printing problems including poor adhesion, "
        "stringing, warping, and failed prints. Learn diagnostic techniques and "
        "optimization strategies.",
        HelpCategory::TROUBLESHOOTING,
        {"troubleshooting", "problems", "issues", "solutions", "debug"}
    );

    // Add topics to the system
    addTopic(getting_started);
    addTopic(model_loading);
    addTopic(slicing_basics);
    addTopic(advanced_optimization);
    addTopic(troubleshooting);

    // Register context mappings
    registerContext("file_dialog", {"model_loading"});
    registerContext("slice_button", {"slicing_basics"});
    registerContext("settings_panel", {"slicing_basics", "advanced_optimization"});
    registerContext("error_dialog", {"troubleshooting"});

    Logger::info("Initialized {} default help topics", m_topics.size());
}

void HelpSystem::initializeTutorials() {
    // Create interactive tutorials
    Tutorial first_print(
        "first_print",
        "Your First Print",
        "A step-by-step guide to creating your first 3D print with TurboSnail",
        TutorialCategory::BEGINNER,
        15
    );

    Tutorial advanced_slicing(
        "advanced_slicing",
        "Advanced Slicing Techniques",
        "Master advanced slicing features for professional-quality results",
        TutorialCategory::INTERMEDIATE,
        12
    );

    Tutorial optimization_master(
        "optimization_master",
        "Optimization Master Class",
        "Learn professional optimization techniques for maximum performance",
        TutorialCategory::ADVANCED,
        20
    );

    // Add tutorials
    m_tutorials.push_back(first_print);
    m_tutorials.push_back(advanced_slicing);
    m_tutorials.push_back(optimization_master);

    // Build tutorial map
    for (const auto& tutorial : m_tutorials) {
        m_tutorial_map[tutorial.getId()] = tutorial;
    }

    Logger::info("Initialized {} tutorials", m_tutorials.size());
}

void HelpSystem::initializeFeatureDiscovery() {
    // Create feature tips
    FeatureTip ai_orientation(
        "ai_orientation",
        "AI-Powered Orientation",
        "Try our AI-powered orientation tool to automatically find the best "
        "printing orientation for your model!",
        FeaturePriority::HIGH,
        "advanced_optimization"
    );

    FeatureTip gpu_acceleration(
        "gpu_acceleration",
        "GPU Acceleration",
        "Enable GPU acceleration for up to 10x faster slicing on compatible hardware!",
        FeaturePriority::HIGH,
        "advanced_optimization"
    );

    FeatureTip adaptive_layers(
        "adaptive_layers",
        "Adaptive Layer Height",
        "Use adaptive layer height to balance speed and detail automatically!",
        FeaturePriority::MEDIUM,
        "advanced_optimization"
    );

    // Add feature tips
    m_feature_tips.push_back(ai_orientation);
    m_feature_tips.push_back(gpu_acceleration);
    m_feature_tips.push_back(adaptive_layers);

    // Build feature tip map
    for (const auto& tip : m_feature_tips) {
        m_feature_tip_map[tip.getId()] = tip;
    }

    Logger::info("Initialized {} feature tips", m_feature_tips.size());
}

void HelpSystem::buildSearchIndex() {
    m_search_index.clear();

    // Build index from topics
    for (const auto& topic : m_topics) {
        SearchIndexEntry entry;
        entry.topic_id = topic.getId();
        entry.title = topic.getTitle();
        entry.category = static_cast<int>(topic.getCategory());
        entry.popularity = topic.getViews();
        entry.rating = topic.getRating();

        // Add search terms
        for (const auto& keyword : topic.getKeywords()) {
            entry.search_terms.push_back(toLower(keyword));
        }

        m_search_index.push_back(entry);
    }

    Logger::debug("Built search index with {} entries", m_search_index.size());
}

// File I/O Helper Methods

void HelpSystem::loadTopicsFromFile(const std::string& filename) {
    // Implementation would load topics from JSON file
    // For now, this is a placeholder
    Logger::debug("Loading topics from: {}", filename);
}

void HelpSystem::saveTopicsToFile(const std::string& filename, HelpCategory category) {
    // Implementation would save topics to JSON file
    // For now, this is a placeholder
    Logger::debug("Saving topics to: {}", filename);
}

void HelpSystem::loadTutorialsFromFile(const std::string& filename) {
    // Implementation would load tutorials from JSON file
    // For now, this is a placeholder
    Logger::debug("Loading tutorials from: {}", filename);
}

void HelpSystem::loadFeatureTipsFromFile(const std::string& filename) {
    // Implementation would load feature tips from JSON file
    // For now, this is a placeholder
    Logger::debug("Loading feature tips from: {}", filename);
}

void HelpSystem::loadContextMappingsFromFile(const std::string& filename) {
    // Implementation would load context mappings from JSON file
    // For now, this is a placeholder
    Logger::debug("Loading context mappings from: {}", filename);
}

} // namespace turbo_snail