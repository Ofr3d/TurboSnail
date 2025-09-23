/**
 * @file collaboration_manager.hpp
 * @brief Collaborative Project Sharing and Versioning System
 *
 * Provides comprehensive collaboration features including:
 * - Real-time collaborative editing
 * - Advanced version control with branching
 * - Project sharing and permissions
 * - Team management and workflows
 * - Code review and approval processes
 * - Conflict resolution for concurrent edits
 * - Project templates and standards
 *
 * @author TurboSnail Cloud Integration Team
 */

#pragma once

#include "cloud_integration_framework.hpp"
#include <unordered_map>
#include <unordered_set>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <deque>

namespace TurboSnail {
namespace Cloud {

// Forward declarations
class VersionControlSystem;
class ProjectAccessManager;
class WorkflowManager;
class RealTimeCollaborationEngine;

/**
 * @brief Collaboration roles and permissions
 */
enum class CollaborationRole {
    OWNER,          // Full control over the project
    ADMIN,          // Administrative access
    EDITOR,         // Can edit project files
    REVIEWER,       // Can review and comment
    VIEWER,         // Read-only access
    GUEST           // Temporary limited access
};

/**
 * @brief Project visibility settings
 */
enum class ProjectVisibility {
    PRIVATE,        // Only accessible to team members
    TEAM,           // Accessible to organization
    PUBLIC,         // Publicly viewable
    UNLISTED        // Not searchable but accessible with link
    RESTRICTED      // Restricted access with approval
};

/**
 * @brief Version control operations
 */
enum class VersionOperation {
    CREATE,         // Create new version
    UPDATE,         // Update existing version
    MERGE,          // Merge branches
    REVERT,         // Revert to previous version
    BRANCH,         // Create new branch
    TAG,            // Create tag/release
    LOCK,           // Lock version for editing
    UNLOCK          // Unlock version
};

/**
 * @brief Workflow states
 */
enum class WorkflowState {
    DRAFT,          // Work in progress
    REVIEW,         // Under review
    APPROVED,       // Approved
    REJECTED,       // Rejected
    PUBLISHED,      // Published/Released
    ARCHIVED        // Archived project
};

/**
 * @brief Collaborative project with comprehensive metadata
 */
struct CollaborativeProject {
    std::string project_id;
    std::string name;
    std::string description;

    // Project structure
    std::string root_directory;
    std::vector<std::string> project_files;
    std::map<std::string, std::string> file_dependencies;
    std::vector<std::string> required_software;
    std::vector<std::string> supported_materials;

    // Access and sharing
    ProjectVisibility visibility = ProjectVisibility::PRIVATE;
    std::string owner_id;
    std::vector<std::string> team_members;
    std::map<std::string, CollaborationRole> user_roles;

    // Version control
    std::string main_branch_id;
    std::string current_version_id;
    std::vector<std::string> available_versions;
    std::vector<std::string> active_branches;

    // Workflow
    WorkflowState workflow_state = WorkflowState::DRAFT;
    std::vector<std::string> pending_reviews;
    std::vector<std::string> approved_by;
    std::string current_reviewer_id;

    // Templates and standards
    std::string project_template_id;
    std::map<std::string, std::string> quality_standards;
    std::map<std::string, double> design_constraints;

    // Analytics and metrics
    struct ProjectMetrics {
        size_t total_contributors = 0;
        size_t total_versions = 0;
        size_t total_commits = 0;
        double collaboration_score = 0.0;
        std::chrono::system_clock::time_point last_activity;
        std::map<std::string, size_t> contributor_activity;
    } metrics;

    // Cloud metadata
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    std::string location;
    std::vector<std::string> tags;
    std::map<std::string, std::string> custom_metadata;
};

/**
 * @brief Version control system with advanced features
 */
struct ProjectVersion {
    std::string version_id;
    std::string project_id;
    std::string version_name;
    std::string version_description;

    // Version metadata
    std::string parent_version_id;
    std::string branch_name;
    std::string author_id;
    std::vector<std::string> committer_ids;

    // Version state
    bool is_locked = false;
    bool is_tagged = false;
    std::string tag_name;
    WorkflowState workflow_state = WorkflowState::DRAFT;

    // Changes in this version
    struct FileChange {
        std::string file_path;
        std::string change_type; // "added", "modified", "deleted", "moved"
        std::string old_path; // For moved files
        std::string change_description;
        std::string file_id; // Cloud file ID
        std::string file_hash;
        size_t file_size = 0;
    };

    std::vector<FileChange> changes;
    std::map<std::string, std::string> file_hashes;

    // Review and approval
    std::vector<std::string> reviewers;
    std::map<std::string, std::string> review_comments;
    std::vector<std::string> approvals;
    std::vector<std::string> rejections;

    // Quality metrics
    struct VersionQuality {
        double code_quality_score = 0.0;
        double test_coverage = 0.0;
        double documentation_coverage = 0.0;
        std::vector<std::string> quality_issues;
        std::vector<std::string> suggestions;
    } quality;

    // Build and validation
    bool build_successful = false;
    std::string build_log;
    std::vector<std::string> validation_results;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
};

/**
 * @brief Real-time collaboration session
 */
struct CollaborationSession {
    std::string session_id;
    std::string project_id;
    std::string file_id;
    std::string initiated_by;

    // Session participants
    std::vector<std::string> participants;
    std::map<std::string, std::chrono::system_clock::time_point> join_times;
    std::map<std::string, CollaborationRole> participant_roles;

    // Session state
    bool is_active = false;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::string current_document_state;

    // Real-time editing
    std::vector<std::string> pending_operations;
    std::map<std::string, std::string> user_cursors;
    std::map<std::string, std::vector<std::string>> user_selections;

    // Communication
    std::vector<std::string> chat_messages;
    std::vector<std::string> voice_messages;
    bool voice_chat_enabled = false;

    // Version control integration
    std::string base_version_id;
    std::string working_branch_id;
    bool auto_save_enabled = true;
    std::chrono::seconds auto_save_interval{30};
};

/**
 * @brief Team management structure
 */
struct Team {
    std::string team_id;
    std::string team_name;
    std::string team_description;
    std::string organization_id;

    // Team members
    std::string team_owner;
    std::vector<std::string> team_members;
    std::map<std::string, CollaborationRole> member_roles;

    // Team settings
    ProjectVisibility default_visibility = ProjectVisibility::PRIVATE;
    std::vector<std::string> allowed_project_types;
    std::map<std::string, bool> feature_permissions;

    // Team metrics
    struct TeamMetrics {
        size_t active_projects = 0;
        size_t total_members = 0;
        double average_collaboration_score = 0.0;
        std::chrono::system_clock::time_point last_activity;
        std::map<std::string, size_t> member_contributions;
    } metrics;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
};

/**
 * @brief Workflow definition
 */
struct WorkflowDefinition {
    std::string workflow_id;
    std::string workflow_name;
    std::string workflow_description;

    // Workflow stages
    struct WorkflowStage {
        std::string stage_id;
        std::string stage_name;
        std::string stage_description;
        WorkflowState state;
        std::vector<std::string> required_roles;
        std::vector<std::string> approver_roles;
        std::vector<std::string> auto_transition_conditions;
        int timeout_hours = 0;
        std::string timeout_action; // "auto_approve", "auto_reject", "escalate"
    };

    std::vector<WorkflowStage> stages;
    std::map<std::string, std::vector<std::string>> stage_transitions;

    // Workflow rules
    std::vector<std::string> required_checklists;
    std::vector<std::string> automated_checks;
    std::map<std::string, std::string> quality_gates;

    // Notification settings
    std::map<std::string, std::vector<std::string>> stage_notifications;

    std::chrono::system_clock::time_point created_at;
};

/**
 * @brief Collaboration Manager
 *
 * Manages collaborative project sharing, version control, and team workflows.
 */
class CollaborationManager {
public:
    struct CollaborationConfig {
        // Version control settings
        bool enable_auto_save = true;
        std::chrono::seconds auto_save_interval{60}; // 1 minute
        int max_versions_kept = 100;
        bool enable_branching = true;
        bool enable_merging = true;

        // Real-time collaboration
        bool enable_real_time_collaboration = true;
        std::chrono::seconds session_timeout{300}; // 5 minutes
        int max_collaborators_per_session = 10;
        bool enable_voice_chat = true;
        bool enable_video_chat = false;

        // Workflow settings
        bool enable_workflows = true;
        std::string default_workflow_id;
        bool enable_auto_workflow_transitions = true;
        bool enable_quality_gates = true;

        // Access control
        bool enable_access_control = true;
        bool enable_request_access = true;
        bool enable_audit_logging = true;

        // Team management
        bool enable_team_features = true;
        int max_team_size = 100;
        bool enable_team_templates = true;
    };

    explicit CollaborationManager(const CollaborationConfig& config);
    ~CollaborationManager();

    bool initialize();
    bool shutdown();
    bool is_initialized() const { return initialized_; }

    // Project management
    std::string create_project(const CollaborativeProject& project);
    bool update_project(const std::string& project_id, const CollaborativeProject& updates);
    bool delete_project(const std::string& project_id);

    std::optional<CollaborativeProject> get_project(const std::string& project_id);
    std::vector<CollaborativeProject> get_user_projects(const std::string& user_id);
    std::vector<CollaborativeProject> get_team_projects(const std::string& team_id);
    std::vector<CollaborativeProject> search_projects(const std::string& query);

    // Version control
    std::string create_version(const std::string& project_id, const ProjectVersion& version);
    bool update_version(const std::string& version_id, const ProjectVersion& updates);
    bool delete_version(const std::string& version_id);

    std::optional<ProjectVersion> get_version(const std::string& version_id);
    std::vector<ProjectVersion> get_project_versions(const std::string& project_id);
    std::vector<ProjectVersion> get_branch_versions(const std::string& project_id, const std::string& branch_name);

    // Branching operations
    std::string create_branch(const std::string& project_id, const std::string& branch_name,
                             const std::string& base_version_id);
    bool delete_branch(const std::string& project_id, const std::string& branch_name);
    bool merge_branch(const std::string& project_id, const std::string& branch_name,
                     const std::string& target_branch, const std::string& merge_message);

    // File operations with version control
    std::string add_file_to_project(const std::string& project_id, const std::string& file_path,
                                   const std::string& file_id, const std::string& description);
    bool update_project_file(const std::string& project_id, const std::string& file_path,
                           const std::string& new_file_id, const std::string& description);
    bool delete_project_file(const std::string& project_id, const std::string& file_path,
                           const std::string& description);

    std::vector<std::string> get_project_files(const std::string& project_id, const std::string& version_id = "");
    std::string get_file_version(const std::string& project_id, const std::string& file_path,
                               const std::string& version_id);

    // Real-time collaboration
    std::string start_collaboration_session(const std::string& project_id, const std::string& file_id,
                                          const std::vector<std::string>& participants);
    bool join_collaboration_session(const std::string& session_id, const std::string& user_id);
    bool leave_collaboration_session(const std::string& session_id, const std::string& user_id);

    bool send_collaboration_operation(const std::string& session_id, const std::string& operation);
    bool send_chat_message(const std::string& session_id, const std::string& message);
    bool update_cursor_position(const std::string& session_id, const std::string& user_id,
                               const std::string& cursor_data);

    std::optional<CollaborationSession> get_collaboration_session(const std::string& session_id);
    std::vector<CollaborationSession> get_active_sessions(const std::string& project_id);

    // Team management
    std::string create_team(const Team& team);
    bool update_team(const std::string& team_id, const Team& updates);
    bool delete_team(const std::string& team_id);

    bool add_team_member(const std::string& team_id, const std::string& user_id,
                        CollaborationRole role);
    bool remove_team_member(const std::string& team_id, const std::string& user_id);
    bool update_member_role(const std::string& team_id, const std::string& user_id,
                          CollaborationRole new_role);

    std::optional<Team> get_team(const std::string& team_id);
    std::vector<Team> get_user_teams(const std::string& user_id);
    std::vector<std::string> get_team_members(const std::string& team_id);

    // Access control
    bool grant_project_access(const std::string& project_id, const std::string& user_id,
                             CollaborationRole role);
    bool revoke_project_access(const std::string& project_id, const std::string& user_id);
    bool update_access_role(const std::string& project_id, const std::string& user_id,
                           CollaborationRole new_role);

    CollaborationRole get_user_access_level(const std::string& project_id, const std::string& user_id);
    std::vector<std::string> get_project_users(const std::string& project_id);

    bool request_project_access(const std::string& project_id, const std::string& user_id,
                               const std::string& message);
    std::vector<std::map<std::string, std::string>> get_access_requests(const std::string& project_id);

    // Workflow management
    std::string create_workflow(const WorkflowDefinition& workflow);
    bool update_workflow(const std::string& workflow_id, const WorkflowDefinition& updates);
    bool delete_workflow(const std::string& workflow_id);

    std::optional<WorkflowDefinition> get_workflow(const std::string& workflow_id);
    std::vector<WorkflowDefinition> get_workflows();

    bool assign_workflow_to_project(const std::string& project_id, const std::string& workflow_id);
    bool transition_workflow_state(const std::string& project_id, const std::string& new_state_id,
                                  const std::string& comment);

    // Code review and approval
    struct Review {
        std::string review_id;
        std::string version_id;
        std::string reviewer_id;
        std::string review_comment;
        std::string review_status; // "pending", "approved", "rejected", "changes_requested"
        std::vector<std::string> line_comments;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point completed_at;
    };

    std::string submit_review(const std::string& version_id, const Review& review);
    bool update_review(const std::string& review_id, const Review& updates);
    std::optional<Review> get_review(const std::string& review_id);
    std::vector<Review> get_version_reviews(const std::string& version_id);

    // Project templates
    struct ProjectTemplate {
        std::string template_id;
        std::string template_name;
        std::string template_description;
        std::string category;

        // Template structure
        std::vector<std::string> template_files;
        std::map<std::string, std::string> default_settings;
        std::vector<std::string> required_plugins;
        std::string default_workflow_id;

        // Template metadata
        std::string created_by;
        std::vector<std::string> tags;
        int usage_count = 0;
        double rating = 0.0;

        std::chrono::system_clock::time_point created_at;
    };

    std::string create_project_template(const ProjectTemplate& template_def);
    std::optional<ProjectTemplate> get_project_template(const std::string& template_id);
    std::vector<ProjectTemplate> get_project_templates(const std::string& category = "");

    std::string create_project_from_template(const std::string& template_id,
                                            const std::string& project_name,
                                            const std::string& owner_id);

    // Analytics and reporting
    struct CollaborationAnalytics {
        size_t total_projects = 0;
        size_t total_versions = 0;
        size_t active_collaborators = 0;
        double average_review_time = 0.0;
        double merge_success_rate = 0.0;
        std::map<std::string, size_t> workflow_states;
        std::map<std::string, size_t> contributor_activity;
        std::chrono::system_clock::time_point period_start;
        std::chrono::system_clock::time_point period_end;
    };

    CollaborationAnalytics get_collaboration_analytics(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time);

    // Conflict resolution
    struct Conflict {
        std::string conflict_id;
        std::string project_id;
        std::string file_path;
        std::string conflict_type; // "edit_conflict", "merge_conflict", "delete_conflict"
        std::string local_version;
        std::string remote_version;
        std::string base_version;
        std::string user_id;
        std::chrono::system_clock::time_point detected_at;
    };

    std::vector<Conflict> detect_conflicts(const std::string& project_id);
    bool resolve_conflict(const std::string& conflict_id, const std::string& resolution,
                         const std::string& resolved_by);

    // Notifications
    bool send_collaboration_notification(const std::string& user_id, const std::string& message,
                                        const std::string& notification_type);
    bool set_notification_preferences(const std::string& user_id,
                                     const std::map<std::string, bool>& preferences);

    // Callback system
    using ProjectUpdateCallback = std::function<void(const CollaborativeProject&)>;
    using VersionUpdateCallback = std::function<void(const ProjectVersion&)>;
    using CollaborationSessionCallback = std::function<void(const CollaborationSession&)>;

    void set_project_update_callback(const ProjectUpdateCallback& callback);
    void set_version_update_callback(const VersionUpdateCallback& callback);
    void set_collaboration_session_callback(const CollaborationSessionCallback& callback);

private:
    CollaborationConfig config_;
    std::atomic<bool> initialized_{false};

    // Core components
    std::unique_ptr<VersionControlSystem> version_control_;
    std::unique_ptr<ProjectAccessManager> access_manager_;
    std::unique_ptr<WorkflowManager> workflow_manager_;
    std::unique_ptr<RealTimeCollaborationEngine> collaboration_engine_;

    // Data storage
    std::unordered_map<std::string, CollaborativeProject> projects_;
    std::unordered_map<std::string, ProjectVersion> versions_;
    std::unordered_map<std::string, Team> teams_;
    std::unordered_map<std::string, CollaborationSession> active_sessions_;
    std::unordered_map<std::string, WorkflowDefinition> workflows_;
    std::unordered_map<std::string, ProjectTemplate> project_templates_;

    // Callbacks
    ProjectUpdateCallback project_update_callback_;
    VersionUpdateCallback version_update_callback_;
    CollaborationSessionCallback session_callback_;

    // Thread management
    std::thread session_monitor_thread_;
    std::thread auto_save_thread_;
    std::thread conflict_detection_thread_;
    std::atomic<bool> running_{false};

    // Synchronization
    mutable std::mutex projects_mutex_;
    mutable std::mutex versions_mutex_;
    mutable std::mutex teams_mutex_;
    mutable std::mutex sessions_mutex_;

    // Private methods
    void start_background_threads();
    void stop_background_threads();
    void session_monitor_worker();
    void auto_save_worker();
    void conflict_detection_worker();

    // Version control helpers
    std::string generate_version_id();
    bool validate_version_changes(const ProjectVersion& version);
    bool apply_version_changes(const std::string& project_id, const ProjectVersion& version);

    // Real-time collaboration helpers
    void broadcast_session_update(const std::string& session_id);
    void handle_collaboration_conflict(const std::string& session_id,
                                      const std::string& operation);

    // Workflow helpers
    bool validate_workflow_transition(const std::string& project_id,
                                     const std::string& current_state,
                                     const std::string& new_state);
    bool execute_workflow_actions(const std::string& project_id,
                                 const std::string& workflow_stage_id);

    // Access control helpers
    bool validate_user_access(const std::string& project_id, const std::string& user_id,
                            CollaborationRole required_role);
    bool validate_team_access(const std::string& team_id, const std::string& user_id);

    // Validation
    bool validate_project_structure(const CollaborativeProject& project);
    bool validate_team_configuration(const Team& team);
    bool validate_workflow_definition(const WorkflowDefinition& workflow);
};

} // namespace Cloud
} // namespace TurboSnail