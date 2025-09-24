/**
 * @file help_system.hpp
 * @brief Interactive help system for TurboSnail
 *
 * This file defines the help system interface, including context-sensitive help,
 * interactive tutorials, and feature discovery tools.
 */

#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <set>

namespace turbo_snail {

// Forward declarations
class HelpSystem;
class Tutorial;

// Enums

/**
 * @enum HelpCategory
 * @brief Categories for help topics
 */
enum class HelpCategory {
    GETTING_STARTED,    ///< Basic introduction and setup
    BASIC_USAGE,        ///< Everyday usage scenarios
    ADVANCED_FEATURES,  ///< Advanced functionality
    TROUBLESHOOTING,    ///< Problem solving
    REFERENCE,          ///< Technical reference
    TUTORIALS,          ///< Step-by-step guides
    API_REFERENCE,      ///< Programming interface
    PLUGIN_DEVELOPMENT, ///< Plugin creation
    PERFORMANCE,        ///< Performance optimization
    CONFIGURATION,      ///< Settings and configuration
    KEYBOARD_SHORTCUTS, ///< Keyboard shortcuts
    MOUSE_GESTURES,     ///< Mouse controls
    FILE_FORMATS,       ///< Supported file formats
    PRINTER_PROFILES,   ///< Printer configurations
    MATERIAL_PROFILES,  ///< Material configurations
    TIPS_AND_TRICKS,    ///< Usage tips
    BEST_PRACTICES,     ///< Recommended practices
    KNOWN_ISSUES,       ///< Known problems and solutions
    RELEASE_NOTES,       ///< Version release information
    FAQ                 ///< Frequently asked questions
};

/**
 * @enum TutorialCategory
 * @brief Categories for tutorials
 */
enum class TutorialCategory {
    BEGINNER,       ///< For new users
    INTERMEDIATE,   ///< For users with basic experience
    ADVANCED,       ///< For experienced users
    EXPERT,         ///< For power users and developers
    FEATURE_SPECIFIC, ///< Focused on specific features
    WORKFLOW,       ///< Complete workflow examples
    TROUBLESHOOTING ///< Problem-solving tutorials
};

/**
 * @enum FeaturePriority
 * @brief Priority levels for feature discovery
 */
enum class FeaturePriority {
    LOW,      ///< Low priority, can be shown later
    MEDIUM,   ///< Medium priority, important but not critical
    HIGH,      ///< High priority, should be shown soon
    CRITICAL   ///< Critical priority, should be shown immediately
};

/**
 * @enum TutorialEvent
 * @brief Events that can occur during tutorial execution
 */
enum class TutorialEvent {
    STARTED,         ///< Tutorial has started
    STEP_COMPLETED,  ///< A tutorial step was completed
    PAUSED,          ///< Tutorial was paused
    RESUMED,         ///< Tutorial was resumed
    COMPLETED,       ///< Tutorial was completed
    CANCELLED,       ///< Tutorial was cancelled
    ERROR            ///< Tutorial encountered an error
};

/**
 * @enum UiEvent
 * @brief UI events for help system integration
 */
enum class UiEvent {
    SHOW_TOPIC,      ///< Show a specific help topic
    SHOW_SEARCH,      ///< Show search results
    SHOW_TUTORIALS,   ///< Show tutorial list
    SHOW_FEATURE_TIP, ///< Show a feature tip
    HIDE_HELP,        ///< Hide help interface
    UPDATE_CONTENT    ///< Update help content
};

// Structures

/**
 * @struct HelpTopic
 * @brief Represents a help topic with content and metadata
 */
class HelpTopic {
public:
    /**
     * @brief Construct a new Help Topic
     * @param id Unique identifier for the topic
     * @param title Display title
     * @param content Help content
     * @param category Topic category
     * @param keywords Search keywords
     */
    HelpTopic(const std::string& id, const std::string& title,
             const std::string& content, HelpCategory category,
             const std::vector<std::string>& keywords = {});

    // Getters
    const std::string& getId() const { return m_id; }
    const std::string& getTitle() const { return m_title; }
    const std::string& getContent() const { return m_content; }
    HelpCategory getCategory() const { return m_category; }
    const std::vector<std::string>& getKeywords() const { return m_keywords; }
    const std::vector<std::string>& getRelatedTopics() const { return m_related_topics; }
    const std::vector<std::string>& getScreenshots() const { return m_screenshots; }
    const std::vector<std::string>& getVideoLinks() const { return m_video_links; }
    int getViews() const { return m_views; }
    double getRating() const { return m_rating; }
    int getRatingCount() const { return m_rating_count; }

    // Content management
    void addRelatedTopic(const std::string& topic_id);
    void addScreenshot(const std::string& screenshot_path);
    void addVideoLink(const std::string& video_url);

    // Search functionality
    bool matchesQuery(const std::string& query) const;
    double getRelevanceScore(const std::string& query) const;

    // Analytics
    void incrementViews();
    void setRating(double rating);

private:
    std::string m_id;
    std::string m_title;
    std::string m_content;
    HelpCategory m_category;
    std::vector<std::string> m_keywords;
    std::vector<std::string> m_related_topics;
    std::vector<std::string> m_screenshots;
    std::vector<std::string> m_video_links;

    // Analytics
    int m_views;
    double m_rating;
    int m_rating_count;

    // Search optimization
    std::set<std::string> m_search_terms;

    // Helper methods
    std::string toLower(const std::string& str) const;
    void extractSearchTerms();
};

/**
 * @struct Tutorial
 * @brief Represents an interactive tutorial
 */
class Tutorial {
public:
    /**
     * @struct TutorialStep
     * @brief Individual step in a tutorial
     */
    struct TutorialStep {
        std::string id;
        std::string title;
        std::string description;
        std::string action_required;
        std::string help_topic_id;
        std::string screenshot_path;
        int estimated_time_minutes;
        bool is_optional;
    };

    /**
     * @brief Construct a new Tutorial
     * @param id Unique identifier
     * @param title Display title
     * @param description Tutorial description
     * @param category Tutorial category
     * @param estimated_time_minutes Estimated completion time
     */
    Tutorial(const std::string& id, const std::string& title,
            const std::string& description, TutorialCategory category,
            int estimated_time_minutes)
        : m_id(id), m_title(title), m_description(description),
          m_category(category), m_estimated_time_minutes(estimated_time_minutes) {}

    // Getters
    const std::string& getId() const { return m_id; }
    const std::string& getTitle() const { return m_title; }
    const std::string& getDescription() const { return m_description; }
    TutorialCategory getCategory() const { return m_category; }
    int getEstimatedTimeMinutes() const { return m_estimated_time_minutes; }
    const std::vector<TutorialStep>& getSteps() const { return m_steps; }
    const std::vector<std::string>& getPrerequisites() const { return m_prerequisites; }
    const std::vector<std::string>& getOutcomes() const { return m_outcomes; }

    // Step management
    void addStep(const TutorialStep& step) { m_steps.push_back(step); }
    void addPrerequisite(const std::string& prerequisite) { m_prerequisites.push_back(prerequisite); }
    void addOutcome(const std::string& outcome) { m_outcomes.push_back(outcome); }
    int getStepCount() const { return static_cast<int>(m_steps.size()); }

    // Step access
    const TutorialStep* getStep(int index) const;
    const TutorialStep* getStep(const std::string& step_id) const;

private:
    std::string m_id;
    std::string m_title;
    std::string m_description;
    TutorialCategory m_category;
    int m_estimated_time_minutes;
    std::vector<TutorialStep> m_steps;
    std::vector<std::string> m_prerequisites;
    std::vector<std::string> m_outcomes;
};

/**
 * @struct FeatureTip
 * @brief Represents a feature discovery tip
 */
class FeatureTip {
public:
    /**
     * @brief Construct a new Feature Tip
     * @param id Unique identifier
     * @param title Display title
     * @param description Tip description
     * @param priority Discovery priority
     * @param help_topic_id Associated help topic
     */
    FeatureTip(const std::string& id, const std::string& title,
              const std::string& description, FeaturePriority priority,
              const std::string& help_topic_id)
        : m_id(id), m_title(title), m_description(description),
          m_priority(priority), m_help_topic_id(help_topic_id) {}

    // Getters
    const std::string& getId() const { return m_id; }
    const std::string& getTitle() const { return m_title; }
    const std::string& getDescription() const { return m_description; }
    FeaturePriority getPriority() const { return m_priority; }
    const std::string& getHelpTopicId() const { return m_help_topic_id; }

private:
    std::string m_id;
    std::string m_title;
    std::string m_description;
    FeaturePriority m_priority;
    std::string m_help_topic_id;
};

// Callback Types

/**
 * @brief Callback for tutorial events
 * @param tutorial_id ID of the tutorial
 * @param event Type of event
 * @param progress Current progress (step number or percentage)
 */
using TutorialCallback = std::function<void(const std::string& tutorial_id,
                                             TutorialEvent event, int progress)>;

/**
 * @brief Callback for feature discovery events
 * @param feature_id ID of the feature
 * @param priority Priority level
 * @param tip Feature tip content
 */
using FeatureDiscoveryCallback = std::function<void(const std::string& feature_id,
                                                     FeaturePriority priority,
                                                     const std::string& tip)>;

/**
 * @brief Callback for UI events
 * @param event Type of UI event
 * @param data Event-specific data
 */
using UiCallback = std::function<void(UiEvent event, const std::string& data)>;

// Main Help System Class

/**
 * @class HelpSystem
 * @brief Comprehensive help system with context-sensitive help, tutorials, and feature discovery
 *
 * The HelpSystem provides:
 * - Searchable help topics with relevance scoring
 * - Context-sensitive help based on current UI state
 * - Interactive tutorials with progress tracking
 * - Feature discovery for unused features
 * - Analytics for help usage and effectiveness
 */
class HelpSystem {
public:
    /**
     * @brief Construct a new Help System
     */
    HelpSystem();

    /**
     * @brief Destroy the Help System
     */
    ~HelpSystem();

    /**
     * @brief Initialize the help system
     * @return true if initialization successful
     */
    bool initialize();

    // Topic Management

    /**
     * @brief Search for help topics
     * @param query Search query
     * @param max_results Maximum number of results to return
     * @return Vector of matching topics sorted by relevance
     */
    std::vector<HelpTopic> searchTopics(const std::string& query, int max_results = 10);

    /**
     * @brief Get a specific help topic
     * @param topic_id Topic identifier
     * @return Pointer to topic, or nullptr if not found
     */
    HelpTopic* getTopic(const std::string& topic_id);

    /**
     * @brief Get topics by category
     * @param category Topic category
     * @return Vector of topics in the specified category
     */
    std::vector<HelpTopic> getTopicsByCategory(HelpCategory category);

    /**
     * @brief Get popular help topics
     * @param max_count Maximum number of topics to return
     * @return Vector of popular topics sorted by view count
     */
    std::vector<HelpTopic> getPopularTopics(int max_count = 10);

    /**
     * @brief Get topics related to a specific topic
     * @param topic_id Topic identifier
     * @return Vector of related topics
     */
    std::vector<HelpTopic> getRelatedTopics(const std::string& topic_id);

    /**
     * @brief Add a new help topic
     * @param topic Help topic to add
     * @return true if added successfully
     */
    bool addTopic(const HelpTopic& topic);

    /**
     * @brief Remove a help topic
     * @param topic_id Topic identifier
     * @return true if removed successfully
     */
    bool removeTopic(const std::string& topic_id);

    /**
     * @brief Update an existing help topic
     * @param topic_id Topic identifier
     * @param updated_topic Updated topic data
     * @return true if updated successfully
     */
    bool updateTopic(const std::string& topic_id, const HelpTopic& updated_topic);

    /**
     * @brief Set rating for a help topic
     * @param topic_id Topic identifier
     * @param rating Rating from 1.0 to 5.0
     */
    void setRating(const std::string& topic_id, double rating);

    // Context-Sensitive Help

    /**
     * @brief Get help topics for a specific context
     * @param context_id Context identifier
     * @return Vector of relevant help topics
     */
    std::vector<HelpTopic> getContextHelp(const std::string& context_id);

    /**
     * @brief Register a context with associated help topics
     * @param context_id Context identifier
     * @param topic_ids Vector of topic identifiers
     * @return true if registered successfully
     */
    bool registerContext(const std::string& context_id,
                         const std::vector<std::string>& topic_ids);

    /**
     * @brief Show context-sensitive help
     * @param context_id Context identifier
     * @return true if help was shown
     */
    bool showContextHelp(const std::string& context_id);

    // Interactive Tutorials

    /**
     * @brief Get available tutorials
     * @return Vector of available tutorials
     */
    std::vector<Tutorial> getAvailableTutorials();

    /**
     * @brief Start a tutorial
     * @param tutorial_id Tutorial identifier
     * @return true if tutorial started successfully
     */
    bool startTutorial(const std::string& tutorial_id);

    /**
     * @brief Complete the current tutorial step
     * @param tutorial_id Tutorial identifier
     * @return true if step was completed
     */
    bool completeTutorialStep(const std::string& tutorial_id);

    /**
     * @brief Mark a tutorial as completed
     * @param tutorial_id Tutorial identifier
     * @return true if marked as completed
     */
    bool completeTutorial(const std::string& tutorial_id);

    /**
     * @brief Check if a tutorial has been completed
     * @param tutorial_id Tutorial identifier
     * @return true if tutorial is completed
     */
    bool isTutorialCompleted(const std::string& tutorial_id) const;

    /**
     * @brief Get tutorial progress
     * @param tutorial_id Tutorial identifier
     * @return Current progress (completed steps)
     */
    int getTutorialProgress(const std::string& tutorial_id) const;

    /**
     * @brief Set tutorial event callback
     * @param callback Callback function
     */
    void setTutorialCallback(TutorialCallback callback);

    // Feature Discovery

    /**
     * @brief Get features that haven't been discovered yet
     * @return Vector of undiscovered features
     */
    std::vector<FeatureTip> getFeaturedFeatures();

    /**
     * @brief Mark a feature as discovered
     * @param feature_id Feature identifier
     * @return true if marked successfully
     */
    bool markFeatureDiscovered(const std::string& feature_id);

    /**
     * @brief Show a feature tip
     * @param feature_id Feature identifier
     * @return true if tip was shown
     */
    bool showFeatureTip(const std::string& feature_id);

    /**
     * @brief Set feature discovery callback
     * @param callback Callback function
     */
    void setFeatureDiscoveryCallback(FeatureDiscoveryCallback callback);

    // Help UI Integration

    /**
     * @brief Show a specific help topic
     * @param topic_id Topic identifier
     * @return true if topic was shown
     */
    bool showHelpTopic(const std::string& topic_id);

    /**
     * @brief Show help search results
     * @param query Search query
     * @return true if search was shown
     */
    bool showHelpSearch(const std::string& query);

    /**
     * @brief Show tutorial list
     * @return true if list was shown
     */
    bool showTutorialList();

    /**
     * @brief Set UI event callback
     * @param callback Callback function
     */
    void setUiCallback(UiCallback callback);

    // Analytics and Statistics

    /**
     * @brief Get help system statistics
     * @return JSON string with statistics
     */
    std::string getStatistics() const;

    /**
     * @brief Export usage data
     * @param filename Output filename
     * @return true if exported successfully
     */
    bool exportUsageData(const std::string& filename) const;

    /**
     * @brief Import usage data
     * @param filename Input filename
     * @return true if imported successfully
     */
    bool importUsageData(const std::string& filename);

private:
    // Help topics
    std::vector<HelpTopic> m_topics;
    std::unordered_map<std::string, HelpTopic> m_topics_map;

    // Context mappings
    std::unordered_map<std::string, std::vector<std::string>> m_context_map;

    // Tutorials
    std::vector<Tutorial> m_tutorials;
    std::unordered_map<std::string, Tutorial> m_tutorial_map;
    std::unordered_map<std::string, int> m_tutorial_progress;
    std::unordered_set<std::string> m_completed_tutorials;

    // Feature discovery
    std::vector<FeatureTip> m_feature_tips;
    std::unordered_map<std::string, FeatureTip> m_feature_tip_map;
    std::unordered_set<std::string> m_discovered_features;

    // Search index
    struct SearchIndexEntry {
        std::string topic_id;
        std::string title;
        int category;
        int popularity;
        double rating;
        std::vector<std::string> search_terms;
    };
    std::vector<SearchIndexEntry> m_search_index;

    // Callbacks
    TutorialCallback m_tutorial_callback;
    FeatureDiscoveryCallback m_feature_callback;
    UiCallback m_ui_callback;

    // Current state
    std::string m_current_tutorial;

    // Private methods
    void initializeDefaultTopics();
    void initializeTutorials();
    void initializeFeatureDiscovery();
    void buildSearchIndex();

    void loadHelpContent();
    void saveHelpContent();

    void loadTopicsFromFile(const std::string& filename);
    void saveTopicsToFile(const std::string& filename, HelpCategory category);
    void loadTutorialsFromFile(const std::string& filename);
    void loadFeatureTipsFromFile(const std::string& filename);
    void loadContextMappingsFromFile(const std::string& filename);
};

// Global Help System Instance

/**
 * @brief Get the global help system instance
 * @return Reference to the help system
 */
HelpSystem& getHelpSystem();

/**
 * @brief Initialize the global help system
 * @return true if initialization successful
 */
bool initializeHelpSystem();

} // namespace turbo_snail