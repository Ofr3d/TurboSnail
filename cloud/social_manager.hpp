/**
 * @file social_manager.hpp
 * @brief Social Features and Community Integration System
 *
 * Provides comprehensive social and community features including:
 * - User profiles and networking
 * - Community forums and discussions
 * - Social sharing and interactions
 * - Events and meetups
 * - Achievement and reputation systems
 * - Community moderation
 * - Content discovery and curation
 *
 * @author TurboSnail Cloud Integration Team
 */

#pragma once

#include "cloud_integration_framework.hpp"
#include <unordered_map>
#include <unordered_set>
#include <atomic>
#include <mutex>
#include <vector>
#include <chrono>
#include <functional>

namespace TurboSnail {
namespace Cloud {

// Forward declarations
class UserProfileManager;
class CommunityForumManager;
class SocialInteractionManager;
class AchievementManager;

/**
 * @brief User profile levels and tiers
 */
enum class UserLevel {
    BEGINNER,        // New user
    INTERMEDIATE,    // Active user
    ADVANCED,        // Experienced user
    EXPERT,          // Expert user
    MASTER,          // Master user
    LEGEND           // Legendary contributor
};

/**
 * @brief Privacy settings for user profiles
 */
enum class PrivacyLevel {
    PUBLIC,          // Fully public profile
    FRIENDS_ONLY,    // Visible to friends only
    PRIVATE,         // Private profile
    CUSTOM           // Custom privacy settings
};

/**
 * @brief Social interaction types
 */
enum class InteractionType {
    LIKE,            // Like content
    COMMENT,         // Comment on content
    SHARE,           // Share content
    FOLLOW,          // Follow user
    MENTION,         // Mention user
    TAG,             // Tag user
    MESSAGE,         // Private message
    INVITE           // Invite to group/event
};

/**
 * @brief Content moderation actions
 */
enum class ModerationAction {
    APPROVE,         // Approve content
    REJECT,          // Reject content
    DELETE,          // Delete content
    WARNING,         // Issue warning
    SUSPEND,         // Suspend user
    BAN,             // Ban user
    FLAG             // Flag for review
};

/**
 * @brief User profile with comprehensive social features
 */
struct UserProfile {
    std::string user_id;
    std::string username;
    std::string display_name;
    std::string email;

    // Profile information
    std::string bio;
    std::string avatar_url;
    std::string cover_image_url;
    std::string location;
    std::string website;
    std::string company;
    std::string job_title;
    std::vector<std::string> skills;
    std::vector<std::string> interests;

    // Social connections
    std::vector<std::string> followers;
    std::vector<std::string> following;
    std::vector<std::string> friends;
    size_t follower_count = 0;
    size_t following_count = 0;

    // User level and reputation
    UserLevel user_level = UserLevel::BEGINNER;
    double reputation_score = 0.0;
    size_t contribution_count = 0;
    std::chrono::system_clock::time_point join_date;

    // Activity and engagement
    struct ActivityStats {
        size_t posts_count = 0;
        size_t comments_count = 0;
        size_t likes_given = 0;
        size_t likes_received = 0;
        size_t shares_count = 0;
        std::chrono::system_clock::time_point last_activity;
        double engagement_rate = 0.0;
    } activity_stats;

    // Privacy settings
    PrivacyLevel privacy_level = PrivacyLevel::PUBLIC;
    bool show_activity = true;
    bool show_followers = true;
    bool allow_messages = true;
    std::vector<std::string> blocked_users;

    // Notification preferences
    struct NotificationPreferences {
        bool email_notifications = true;
        bool push_notifications = true;
        bool social_notifications = true;
        bool community_notifications = true;
        bool achievement_notifications = true;
        std::vector<std::string> muted_notifications;
    } notification_preferences;

    // Profile customization
    struct ProfileCustomization {
        std::string theme_preference;
        std::string language_preference;
        std::map<std::string, std::string> profile_sections;
        std::vector<std::string> featured_projects;
        std::vector<std::string> featured_achievements;
    } customization;

    // Social links
    std::map<std::string, std::string> social_links; // "twitter", "github", "linkedin", etc.

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
};

/**
 * @brief Community forum post
 */
struct ForumPost {
    std::string post_id;
    std::string title;
    std::string content;
    std::string author_id;
    std::string author_username;

    // Post categorization
    std::string category_id;
    std::string category_name;
    std::vector<std::string> tags;
    std::string post_type; // "discussion", "question", "announcement", "showcase"

    // Post engagement
    size_t view_count = 0;
    size_t like_count = 0;
    size_t comment_count = 0;
    size_t share_count = 0;
    std::vector<std::string> liked_by;
    std::vector<std::string> saved_by;

    // Post status
    bool is_pinned = false;
    bool is_featured = false;
    bool is_locked = false;
    bool is_deleted = false;
    std::string status; // "published", "draft", "under_review"

    // Post metadata
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::chrono::system_clock::time_point last_activity;

    // Attachments
    std::vector<std::string> image_urls;
    std::vector<std::string> file_attachments;
    std::vector<std::string> linked_projects;
    std::vector<std::string> linked_models;

    // Moderation
    bool is_approved = true;
    std::string approved_by;
    std::vector<std::string> reports;
    std::string moderation_notes;
};

/**
 * @brief Forum comment
 */
struct ForumComment {
    std::string comment_id;
    std::string post_id;
    std::string parent_comment_id; // For nested comments
    std::string content;
    std::string author_id;
    std::string author_username;

    // Comment engagement
    size_t like_count = 0;
    std::vector<std::string> liked_by;
    bool is_author_reply = false;

    // Comment status
    bool is_deleted = false;
    bool is_hidden = false;
    bool is_flagged = false;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
};

/**
 * @brief Community group
 */
struct CommunityGroup {
    std::string group_id;
    std::string group_name;
    std::string group_description;
    std::string group_avatar_url;
    std::string group_cover_url;

    // Group management
    std::string creator_id;
    std::vector<std::string> moderators;
    std::vector<std::string> members;
    size_t member_count = 0;

    // Group settings
    bool is_public = true;
    bool is_closed = false; // Requires approval to join
    bool allow_invites = true;
    bool allow_posts = true;
    std::string group_type; // "general", "project", "location", "interest"

    // Group content
    std::vector<std::string> post_ids;
    std::vector<std::string> event_ids;
    std::string rules;
    std::vector<std::string> tags;

    // Group analytics
    struct GroupStats {
        size_t total_posts = 0;
        size_t total_members = 0;
        double engagement_rate = 0.0;
        std::chrono::system_clock::time_point last_activity;
    } stats;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
};

/**
 * @brief Community event
 */
struct CommunityEvent {
    std::string event_id;
    std::string event_name;
    std::string event_description;
    std::string event_image_url;

    // Event details
    std::string organizer_id;
    std::string organizer_name;
    std::string location;
    std::string location_url;
    bool is_virtual = false;
    std::string virtual_url;

    // Event timing
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::string timezone;

    // Event capacity
    int max_attendees = 0;
    int current_attendees = 0;
    bool waitlist_enabled = false;
    int waitlist_count = 0;

    // Event settings
    bool is_public = true;
    bool requires_approval = false;
    double ticket_price = 0.0;
    std::string ticket_url;

    // Event engagement
    size_t interested_count = 0;
    std::vector<std::string> attendees;
    std::vector<std::string> interested_users;
    std::vector<std::string> speakers;
    std::vector<std::string> sponsors;

    // Event status
    std::string event_status; // "upcoming", "ongoing", "completed", "cancelled"
    bool is_featured = false;
    std::vector<std::string> tags;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
};

/**
 * @brief Achievement and badge system
 */
struct Achievement {
    std::string achievement_id;
    std::string achievement_name;
    std::string achievement_description;
    std::string icon_url;

    // Achievement criteria
    std::string achievement_type; // "milestone", "skill", "social", "contribution"
    std::map<std::string, std::variant<int, double, std::string>> requirements;
    bool is_secret = false; // Hidden until unlocked

    // Achievement rewards
    int points = 0;
    std::string badge_url;
    std::vector<std::string> unlocked_permissions;

    // Achievement rarity
    double unlock_rate = 0.0; // Percentage of users who have unlocked
    std::string rarity; // "common", "uncommon", "rare", "epic", "legendary"

    std::chrono::system_clock::time_point created_at;
};

/**
 * @brief User achievement progress
 */
struct UserAchievement {
    std::string user_id;
    std::string achievement_id;
    std::string achievement_name;
    std::string achievement_description;
    std::string icon_url;

    // Progress tracking
    std::map<std::string, std::variant<int, double>> current_progress;
    std::map<std::string, std::variant<int, double>> required_progress;
    double completion_percentage = 0.0;

    // Achievement status
    bool is_unlocked = false;
    std::chrono::system_clock::time_point unlocked_at;
    std::string unlock_message;
    bool is_displayed = true; // Show on profile

    std::chrono::system_clock::time_point started_at;
};

/**
 * @brief Social Manager
 *
 * Manages social features and community integration.
 */
class SocialManager {
public:
    struct SocialConfig {
        // User profiles
        bool enable_profiles = true;
        int max_skills = 20;
        int max_interests = 20;
        bool enable_custom_themes = true;

        // Community features
        bool enable_forums = true;
        bool enable_groups = true;
        bool enable_events = true;
        bool enable_achievements = true;

        // Content moderation
        bool enable_moderation = true;
        bool enable_auto_moderation = true;
        bool enable_user_reports = true;
        std::chrono::hours moderation_response_time{24};

        // Social interactions
        bool enable_likes = true;
        bool enable_comments = true;
        bool enable_sharing = true;
        bool enable_following = true;
        bool enable_messaging = true;

        // Notifications
        bool enable_notifications = true;
        bool enable_email_notifications = true;
        bool enable_push_notifications = true;
        std::chrono::seconds notification_debounce{300};

        // Discovery features
        bool enable_content_discovery = true;
        bool enable_trending_content = true;
        bool enable_recommendations = true;
        bool enable_search = true;

        // Privacy and security
        bool enable_privacy_controls = true;
        bool enable_content_filtering = true;
        bool enable_spam_detection = true;
    };

    explicit SocialManager(const SocialConfig& config);
    ~SocialManager();

    bool initialize();
    bool shutdown();
    bool is_initialized() const { return initialized_; }

    // User profiles
    std::string create_user_profile(const UserProfile& profile);
    bool update_user_profile(const std::string& user_id, const UserProfile& updates);
    bool delete_user_profile(const std::string& user_id);

    std::optional<UserProfile> get_user_profile(const std::string& user_id);
    std::optional<UserProfile> get_user_by_username(const std::string& username);
    std::vector<UserProfile> search_users(const std::string& query, int limit = 20);

    // Privacy settings
    bool update_privacy_settings(const std::string& user_id, PrivacyLevel level);
    bool update_notification_preferences(const std::string& user_id, const UserProfile::NotificationPreferences& preferences);
    bool block_user(const std::string& user_id, const std::string& blocked_user_id);
    bool unblock_user(const std::string& user_id, const std::string& blocked_user_id);

    // Social connections
    bool follow_user(const std::string& follower_id, const std::string& followed_id);
    bool unfollow_user(const std::string& follower_id, const std::string& followed_id);
    bool send_friend_request(const std::string& sender_id, const std::string& receiver_id);
    bool accept_friend_request(const std::string& user_id, const std::string& requester_id);
    bool reject_friend_request(const std::string& user_id, const std::string& requester_id);
    bool remove_friend(const std::string& user_id, const std::string& friend_id);

    std::vector<std::string> get_followers(const std::string& user_id);
    std::vector<std::string> get_following(const std::string& user_id);
    std::vector<std::string> get_friends(const std::string& user_id);
    std::vector<std::string> get_friend_requests(const std::string& user_id);

    // Forum posts
    std::string create_forum_post(const ForumPost& post);
    bool update_forum_post(const std::string& post_id, const ForumPost& updates);
    bool delete_forum_post(const std::string& post_id);

    std::optional<ForumPost> get_forum_post(const std::string& post_id);
    std::vector<ForumPost> get_forum_posts(const std::string& category_id, int limit = 20);
    std::vector<ForumPost> get_user_posts(const std::string& user_id, int limit = 20);
    std::vector<ForumPost> get_trending_posts(int limit = 20);

    // Forum comments
    std::string create_comment(const ForumComment& comment);
    bool update_comment(const std::string& comment_id, const ForumComment& updates);
    bool delete_comment(const std::string& comment_id);

    std::optional<ForumComment> get_comment(const std::string& comment_id);
    std::vector<ForumComment> get_post_comments(const std::string& post_id);
    std::vector<ForumComment> get_user_comments(const std::string& user_id);

    // Social interactions
    bool like_post(const std::string& user_id, const std::string& post_id);
    bool unlike_post(const std::string& user_id, const std::string& post_id);
    bool like_comment(const std::string& user_id, const std::string& comment_id);
    bool unlike_comment(const std::string& user_id, const std::string& comment_id);
    bool save_post(const std::string& user_id, const std::string& post_id);
    bool unsave_post(const std::string& user_id, const std::string& post_id);

    std::vector<std::string> get_post_likes(const std::string& post_id);
    std::vector<std::string> get_comment_likes(const std::string& comment_id);
    std::vector<std::string> get_saved_posts(const std::string& user_id);

    // Community groups
    std::string create_group(const CommunityGroup& group);
    bool update_group(const std::string& group_id, const CommunityGroup& updates);
    bool delete_group(const std::string& group_id);

    bool join_group(const std::string& user_id, const std::string& group_id);
    bool leave_group(const std::string& user_id, const std::string& group_id);
    bool invite_to_group(const std::string& inviter_id, const std::string& invitee_id, const std::string& group_id);
    bool promote_to_moderator(const std::string& group_id, const std::string& user_id);
    bool demote_from_moderator(const std::string& group_id, const std::string& user_id);

    std::optional<CommunityGroup> get_group(const std::string& group_id);
    std::vector<CommunityGroup> get_user_groups(const std::string& user_id);
    std::vector<CommunityGroup> get_public_groups(int limit = 20);
    std::vector<CommunityGroup> search_groups(const std::string& query);

    // Community events
    std::string create_event(const CommunityEvent& event);
    bool update_event(const std::string& event_id, const CommunityEvent& updates);
    bool delete_event(const std::string& event_id);

    bool attend_event(const std::string& user_id, const std::string& event_id);
    bool unattend_event(const std::string& user_id, const std::string& event_id);
    bool show_interest_in_event(const std::string& user_id, const std::string& event_id);
    bool remove_interest_from_event(const std::string& user_id, const std::string& event_id);

    std::optional<CommunityEvent> get_event(const std::string& event_id);
    std::vector<CommunityEvent> get_upcoming_events(const std::string& location = "", int limit = 20);
    std::vector<CommunityEvent> get_user_events(const std::string& user_id);
    std::vector<CommunityEvent> get_group_events(const std::string& group_id);

    // Achievements
    std::string create_achievement(const Achievement& achievement);
    bool update_achievement(const std::string& achievement_id, const Achievement& updates);
    bool delete_achievement(const std::string& achievement_id);

    std::optional<Achievement> get_achievement(const std::string& achievement_id);
    std::vector<Achievement> get_all_achievements();
    std::vector<Achievement> get_achievements_by_type(const std::string& type);

    // User achievements
    bool unlock_achievement(const std::string& user_id, const std::string& achievement_id);
    bool update_achievement_progress(const std::string& user_id, const std::string& achievement_id,
                                     const std::map<std::string, std::variant<int, double>>& progress);
    bool display_achievement(const std::string& user_id, const std::string& achievement_id, bool display);

    std::vector<UserAchievement> get_user_achievements(const std::string& user_id);
    std::vector<UserAchievement> get_achievement_progress(const std::string& user_id);
    std::vector<std::string> get_users_with_achievement(const std::string& achievement_id);

    // Content discovery
    std::vector<ForumPost> get_recommended_posts(const std::string& user_id, int limit = 10);
    std::vector<CommunityGroup> get_recommended_groups(const std::string& user_id, int limit = 10);
    std::vector<UserProfile> get_suggested_users(const std::string& user_id, int limit = 10);
    std::vector<std::string> get_trending_hashtags(int limit = 20);

    // Content search
    std::vector<ForumPost> search_posts(const std::string& query, int limit = 20);
    std::vector<CommunityGroup> search_groups(const std::string& query, int limit = 20);
    std::vector<UserProfile> search_users_by_interest(const std::string& interest, int limit = 20);

    // Moderation
    bool moderate_content(const std::string& content_id, ModerationAction action, const std::string& moderator_id,
                         const std::string& reason);
    bool report_content(const std::string> content_id, const std::string> reporter_id, const std::string> reason);
    std::vector<std::map<std::string, std::string>> get_pending_reports();

    // Analytics and insights
    struct CommunityAnalytics {
        size_t total_users = 0;
        size_t active_users = 0;
        size_t total_posts = 0;
        size_t total_comments = 0;
        double engagement_rate = 0.0;
        std::map<std::string, size_t> popular_categories;
        std::map<std::string, size_t> growth_metrics;
        std::chrono::system_clock::time_point period_start;
        std::chrono::system_clock::time_point period_end;
    };

    CommunityAnalytics get_community_analytics(const std::chrono::system_clock::time_point& start_time,
                                               const std::chrono::system_clock::time_point& end_time);

    // Notifications
    struct Notification {
        std::string notification_id;
        std::string user_id;
        std::string notification_type; // "like", "comment", "follow", "mention", "achievement"
        std::string title;
        std::string message;
        std::string actor_id; // User who triggered the notification
        std::string actor_name;
        std::string content_id; // Post, comment, etc.
        std::string content_type;

        bool is_read = false;
        bool is_deleted = false;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point read_at;
    };

    std::vector<Notification> get_user_notifications(const std::string& user_id);
    bool mark_notification_read(const std::string& notification_id);
    bool delete_notification(const std::string& notification_id);
    std::vector<Notification> get_unread_notifications(const std::string& user_id);

    // Messaging
    struct Message {
        std::string message_id;
        std::string sender_id;
        std::string receiver_id;
        std::string content;
        std::vector<std::string> attachments;

        bool is_read = false;
        bool is_deleted_by_sender = false;
        bool is_deleted_by_receiver = false;
        std::chrono::system_clock::time_point sent_at;
        std::chrono::system_clock::time_point read_at;
    };

    std::string send_message(const Message& message);
    std::vector<Message> get_conversation(const std::string& user_id, const std::string& other_user_id);
    std::vector<std::string> get_conversation_partners(const std::string& user_id);
    bool mark_message_read(const std::string& message_id);

    // Callback system
    using ProfileUpdateCallback = std::function<void(const UserProfile&)>;
    using PostUpdateCallback = std::function<void(const ForumPost&)>;
    using AchievementCallback = std::function<void(const UserAchievement&)>;
    using NotificationCallback = std::function<void(const Notification&)>;

    void set_profile_update_callback(const ProfileUpdateCallback& callback);
    void set_post_update_callback(const PostUpdateCallback& callback);
    void set_achievement_callback(const AchievementCallback& callback);
    void set_notification_callback(const NotificationCallback& callback);

private:
    SocialConfig config_;
    std::atomic<bool> initialized_{false};

    // Core components
    std::unique_ptr<UserProfileManager> profile_manager_;
    std::unique_ptr<CommunityForumManager> forum_manager_;
    std::unique_ptr<SocialInteractionManager> interaction_manager_;
    std::unique_ptr<AchievementManager> achievement_manager_;

    // Data storage
    std::unordered_map<std::string, UserProfile> user_profiles_;
    std::unordered_map<std::string, ForumPost> forum_posts_;
    std::unordered_map<std::string, ForumComment> forum_comments_;
    std::unordered_map<std::string, CommunityGroup> community_groups_;
    std::unordered_map<std::string, CommunityEvent> community_events_;
    std::unordered_map<std::string, Achievement> achievements_;
    std::unordered_map<std::string, UserAchievement> user_achievements_;
    std::unordered_map<std::string, Notification> notifications_;
    std::unordered_map<std::string, Message> messages_;

    // Social connections
    std::unordered_map<std::string, std::unordered_set<std::string>> user_followers_;
    std::unordered_map<std::string, std::unordered_set<std::string>> user_following_;
    std::unordered_map<std::string, std::unordered_set<std::string>> user_friends_;
    std::unordered_map<std::string, std::unordered_set<std::string>> blocked_users_;

    // Content interactions
    std::unordered_map<std::string, std::unordered_set<std::string>> post_likes_;
    std::unordered_map<std::string, std::unordered_set<std::string>> comment_likes_;
    std::unordered_map<std::string, std::unordered_set<std::string>> saved_posts_;

    // Moderation
    std::vector<std::map<std::string, std::string>> pending_reports_;

    // Callbacks
    ProfileUpdateCallback profile_update_callback_;
    PostUpdateCallback post_update_callback_;
    AchievementCallback achievement_callback_;
    NotificationCallback notification_callback_;

    // Thread management
    std::thread notification_processor_thread_;
    std::thread achievement_processor_thread_;
    std::thread analytics_processor_thread_;
    std::atomic<bool> running_{false};

    // Synchronization
    mutable std::mutex profiles_mutex_;
    mutable std::mutex posts_mutex_;
    mutable std::mutex comments_mutex_;
    mutable std::mutex groups_mutex_;
    mutable std::mutex events_mutex_;
    mutable std::mutex achievements_mutex_;
    mutable std::mutex notifications_mutex_;
    mutable std::mutex messages_mutex_;
    mutable std::mutex connections_mutex_;
    mutable std::mutex interactions_mutex_;
    mutable std::mutex moderation_mutex_;

    // Private methods
    void start_background_threads();
    void stop_background_threads();
    void notification_processor_worker();
    void achievement_processor_worker();
    void analytics_processor_worker();

    // User profile helpers
    void update_user_level(const std::string& user_id);
    void calculate_reputation_score(const std::string& user_id);
    void check_achievement_criteria(const std::string& user_id);

    // Social interaction helpers
    void send_interaction_notification(const std::string& actor_id, const std::string& target_id,
                                    const std::string& interaction_type, const std::string& content_id);
    void update_engagement_metrics(const std::string& user_id);

    // Content discovery helpers
    std::vector<ForumPost> get_content_based_recommendations(const std::string& user_id);
    std::vector<UserProfile> get_collaborative_recommendations(const std::string& user_id);
    std::vector<std::string> extract_trending_topics();

    // Moderation helpers
    bool auto_moderate_content(const std::string& content);
    bool detect_spam_content(const std::string& content);
    bool detect_inappropriate_content(const std::string& content);

    // Achievement helpers
    void process_achievement_unlocks(const std::string& user_id);
    void update_achievement_statistics();
    void generate_achievement_recommendations(const std::string& user_id);

    // Notification helpers
    void send_notification(const std::string& user_id, const Notification& notification);
    void debounce_notifications(const std::string& user_id);
    void cleanup_old_notifications();

    // Analytics helpers
    void update_community_analytics();
    void track_user_engagement(const std::string& user_id);
    void generate_trending_content();

    // Validation
    bool validate_user_profile(const UserProfile& profile);
    bool validate_forum_post(const ForumPost& post);
    bool validate_comment(const ForumComment& comment);
    bool validate_community_group(const CommunityGroup& group);
    bool validate_community_event(const CommunityEvent& event);
    bool validate_achievement(const Achievement& achievement);
};

} // namespace Cloud
} // namespace TurboSnail