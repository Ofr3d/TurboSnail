#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <fstream>
#include "../types.hpp"
#include "../config/gcode/print_config.hpp"
#include "../multimat/multi_material_mesh.hpp"
#include "../config/materials/material_profile.hpp"
#include "../config/printers/printer_profile.hpp"

namespace turbo_snail {
namespace project_management {

// Project item types
enum class ProjectItemType {
    MODEL_3D,                           // 3D model file
    MATERIAL_PROFILE,                    // Material configuration
    PRINTER_PROFILE,                     // Printer configuration
    SLICE_CONFIG,                        // Slicing configuration
    GCODE_FILE,                          // Generated G-code
    CALIBRATION_DATA,                    // Calibration results
    QUEUE_ITEM,                          // Print queue item
    GROUP_FOLDER,                        // Project folder/organization
    SUPPORT_FILE,                        // Support structures
    MODIFIER,                            // Model modifiers
    SCRIPT,                              // Automation scripts
    CUSTOM                               // Custom project item
};

// Project status
enum class ProjectStatus {
    DRAFT,                              // Project in development
    READY,                              // Ready for printing
    QUEUED,                             // In print queue
    PRINTING,                           // Currently printing
    COMPLETED,                          // Successfully completed
    FAILED,                             // Print failed
    PAUSED,                             // Print paused
    CANCELLED,                          // Print cancelled
    ARCHIVED,                           // Archived project
    TEMPLATE                            // Project template
};

// Print priority levels
enum class PrintPriority {
    LOW,                                // Low priority
    NORMAL,                             // Normal priority
    HIGH,                               // High priority
    URGENT                              // Urgent priority
};

// Project item structure
struct ProjectItem {
    std::string item_id;                  // Unique item identifier
    std::string item_name;                // Human-readable name
    ProjectItemType item_type;             // Type of project item
    std::string file_path;                // File system path (if applicable)
    std::string item_description;         // Item description

    // Item metadata
    std::chrono::system_clock::time_point created_at;    // Creation timestamp
    std::chrono::system_clock::time_point modified_at;   // Last modified timestamp
    std::string created_by;               // Creator username
    std::string modified_by;              // Last modifier username

    // Item properties
    std::map<std::string, std::string> properties;       // Custom properties
    std::map<std::string, double> numeric_properties;    // Numeric properties
    std::vector<std::string> tags;                        // Item tags
    std::vector<std::string> dependencies;                // Item dependencies

    // Item state
    bool is_locked = false;               // Item is locked for editing
    bool is_hidden = false;               // Item is hidden from view
    bool is_read_only = false;            // Item is read-only
    int version = 1;                      // Item version number

    // Validation
    bool is_valid = true;                 // Item is valid
    std::vector<std::string> validation_errors;         // Validation errors
    std::vector<std::string> validation_warnings;       // Validation warnings

    // File information (for file-based items)
    size_t file_size = 0;                // File size in bytes
    std::string file_hash;                // File hash for integrity checking
    std::string mime_type;                // MIME type

    // Methods
    bool validate() const;
    std::string get_status_string() const;
    std::map<std::string, std::string> get_summary() const;
};

// Project structure
struct Project {
    std::string project_id;                // Unique project identifier
    std::string project_name;             // Human-readable project name
    std::string project_description;      // Project description
    ProjectStatus project_status;          // Current project status
    PrintPriority print_priority;          // Print priority

    // Project metadata
    std::chrono::system_clock::time_point created_at;     // Project creation time
    std::chrono::system_clock::time_point modified_at;    // Last modified time
    std::string created_by;               // Project creator
    std::string modified_by;              // Last modifier
    std::string project_location;          // File system location

    // Project items
    std::vector<ProjectItem> items;                        // All project items
    std::map<std::string, std::vector<std::string>> item_groups; // Item organization
    std::vector<std::string> main_models;                  // Main 3D models
    std::vector<std::string> support_files;                // Support files

    // Print configuration
    config::PrintConfig print_config;                        // Slicing configuration
    config::printers::PrinterProfile printer_profile;       // Printer configuration
    std::vector<config::materials::MaterialProfile> material_profiles; // Material profiles

    // Print queue information
    int queue_position = -1;            // Position in print queue (-1 = not queued)
    std::chrono::system_clock::time_point estimated_start_time; // Estimated start time
    double estimated_print_time = 0.0;   // Estimated print time (hours)
    double estimated_material_usage = 0.0; // Estimated material usage (grams)

    // Project statistics
    int total_items = 0;                 // Total number of items
    size_t total_file_size = 0;          // Total file size
    int dependency_count = 0;            // Number of dependencies
    double completion_percentage = 0.0;  // Project completion percentage

    // Project tags and categorization
    std::vector<std::string> tags;        // Project tags
    std::string category;                 // Project category
    std::vector<std::string> keywords;    // Search keywords

    // Version control
    int version = 1;                      // Project version
    std::string parent_project_id;         // Parent project (for templates/forks)
    std::vector<std::string> child_projects; // Child projects

    // Collaboration
    std::vector<std::string> collaborators; // Project collaborators
    std::map<std::string, std::string> permissions; // User permissions

    // Backup and recovery
    std::vector<std::string> backup_locations; // Backup locations
    std::chrono::system_clock::time_point last_backup_time; // Last backup time
    bool auto_backup_enabled = true;      // Auto-backup enabled

    // Methods
    bool validate() const;
    std::string get_status_string() const;
    double calculate_completion_percentage() const;
    std::map<std::string, std::string> get_summary() const;
    std::vector<ProjectItem> get_items_by_type(ProjectItemType type) const;
    ProjectItem* find_item(const std::string& item_id);
    const ProjectItem* find_item(const std::string& item_id) const;
};

// Print queue item
struct QueueItem {
    std::string queue_id;                 // Queue item identifier
    std::string project_id;               // Associated project ID
    std::string project_name;             // Project name
    PrintPriority priority;               // Print priority

    // Queue status
    enum class QueueStatus {
        PENDING,                          // Pending in queue
        READY,                            // Ready to print
        PRINTING,                         // Currently printing
        PAUSED,                           // Paused
        COMPLETED,                        // Completed successfully
        FAILED,                           // Failed to print
        CANCELLED,                        // Cancelled by user
        HOLD                              // On hold
    } queue_status = QueueStatus::PENDING;

    // Timing information
    std::chrono::system_clock::time_point added_to_queue;  // When added to queue
    std::chrono::system_clock::time_point estimated_start; // Estimated start time
    std::chrono::system_clock::time_point actual_start;    // Actual start time
    std::chrono::system_clock::time_point estimated_completion; // Estimated completion
    std::chrono::system_clock::time_point actual_completion; // Actual completion

    // Print information
    double estimated_duration = 0.0;      // Estimated duration (hours)
    double actual_duration = 0.0;         // Actual duration (hours)
    double estimated_material_usage = 0.0; // Estimated material usage
    double actual_material_usage = 0.0;    // Actual material usage
    std::string printer_id;               // Assigned printer
    std::string gcode_file_path;          // G-code file path

    // Progress tracking
    double progress_percentage = 0.0;      // Print progress (0.0-1.0)
    std::string current_layer;             // Current layer being printed
    int current_layer_number = 0;         // Current layer number
    int total_layers = 0;                 // Total layers
    std::string status_message;           // Current status message

    // Error handling
    bool has_errors = false;              // Print has errors
    std::vector<std::string> error_messages;       // Error messages
    std::vector<std::string> warning_messages;     // Warning messages

    // Retry information
    int retry_count = 0;                  // Number of retry attempts
    int max_retries = 3;                  // Maximum retry attempts
    std::chrono::system_clock::time_point next_retry_time; // Next retry time

    // Methods
    std::string get_status_string() const;
    bool can_retry() const;
    void mark_for_retry();
    double calculate_efficiency() const;
};

// Project template
struct ProjectTemplate {
    std::string template_id;              // Template identifier
    std::string template_name;            // Template name
    std::string template_description;     // Template description
    std::string category;                 // Template category
    std::vector<std::string> tags;        // Template tags

    // Template content
    std::vector<ProjectItem> template_items;             // Template items
    config::PrintConfig default_print_config;             // Default print config
    config::printers::PrinterProfile default_printer_profile; // Default printer profile
    std::vector<config::materials::MaterialProfile> default_materials; // Default materials

    // Template metadata
    std::string created_by;               // Template creator
    std::chrono::system_clock::time_point created_at;     // Creation time
    int usage_count = 0;                 // Number of times used
    double average_rating = 0.0;          // Average user rating

    // Template properties
    bool is_built_in = true;              // Built-in template
    bool requires_materials = true;       // Requires material configuration
    bool requires_printer_setup = true;    // Requires printer setup
    std::map<std::string, std::string> custom_properties; // Custom properties

    // Preview
    std::string preview_image_path;        // Preview image path
    std::string thumbnail_path;           // Thumbnail path
};

// Project statistics
struct ProjectStatistics {
    // General statistics
    int total_projects = 0;                // Total number of projects
    int active_projects = 0;              // Currently active projects
    int completed_projects = 0;            // Completed projects
    int failed_projects = 0;               // Failed projects

    // Queue statistics
    int total_queue_items = 0;            // Total queue items
    int currently_printing = 0;           // Currently printing
    int waiting_in_queue = 0;             // Waiting in queue
    double average_queue_time = 0.0;      // Average time in queue (hours)

    // Performance statistics
    double average_print_time = 0.0;      // Average print time (hours)
    double success_rate = 0.0;           // Print success rate (0.0-1.0)
    double material_efficiency = 0.0;      // Material efficiency (0.0-1.0)

    // Time-based statistics
    std::chrono::system_clock::time_point period_start;    // Statistics period start
    std::chrono::system_clock::time_point period_end;      // Statistics period end
    std::map<std::string, double> daily_activity;        // Daily activity data

    // Storage statistics
    size_t total_storage_used = 0;       // Total storage used (bytes)
    size_t total_gcode_size = 0;         // Total G-code size (bytes)
    size_t total_model_size = 0;          // Total model size (bytes)

    // User statistics
    std::map<std::string, int> user_project_counts; // Projects per user
    std::map<std::string, double> user_success_rates; // Success rates per user
};

/**
 * @brief Project management system for professional multi-material printing workflows
 */
class ProjectManagementSystem {
public:
    ProjectManagementSystem();
    ~ProjectManagementSystem() = default;

    // Project lifecycle management
    std::string create_project(const std::string& name, const std::string& description = "");
    bool delete_project(const std::string& project_id);
    bool duplicate_project(const std::string& source_id, const std::string& new_name);
    bool archive_project(const std::string& project_id);
    bool restore_project(const std::string& project_id);

    // Project loading and saving
    bool load_project(const std::string& project_id);
    bool save_project(const std::string& project_id);
    bool save_project_as(const std::string& project_id, const std::string& new_path);
    bool export_project(const std::string& project_id, const std::string& export_path);
    bool import_project(const std::string& import_path);

    // Project access and management
    Project* get_project(const std::string& project_id);
    const Project* get_project(const std::string& project_id) const;
    std::vector<Project*> get_all_projects();
    std::vector<Project*> get_projects_by_status(ProjectStatus status);
    std::vector<Project*> get_projects_by_user(const std::string& username);
    std::vector<Project*> search_projects(const std::string& query);

    // Project item management
    std::string add_item_to_project(const std::string& project_id, const ProjectItem& item);
    bool remove_item_from_project(const std::string& project_id, const std::string& item_id);
    bool update_item_in_project(const std::string& project_id, const ProjectItem& updated_item);
    ProjectItem* get_item_from_project(const std::string& project_id, const std::string& item_id);
    std::vector<ProjectItem*> get_items_from_project(const std::string& project_id, ProjectItemType type);

    // File operations
    bool add_file_to_project(const std::string& project_id, const std::string& file_path, ProjectItemType type);
    bool remove_file_from_project(const std::string& project_id, const std::string& item_id);
    bool validate_project_files(const std::string& project_id);
    std::vector<std::string> find_missing_files(const std::string& project_id);

    // Configuration management
    bool set_project_config(const std::string& project_id, const config::PrintConfig& config);
    bool set_printer_profile(const std::string& project_id, const config::printers::PrinterProfile& profile);
    bool add_material_profile(const std::string& project_id, const config::materials::MaterialProfile& material);
    bool remove_material_profile(const std::string& project_id, const std::string& material_name);

    // Print queue management
    std::string add_to_print_queue(const std::string& project_id, PrintPriority priority = PrintPriority::NORMAL);
    bool remove_from_queue(const std::string& queue_id);
    bool update_queue_priority(const std::string& queue_id, PrintPriority new_priority);
    bool pause_queue_item(const std::string& queue_id);
    bool resume_queue_item(const std::string& queue_id);
    bool cancel_queue_item(const std::string& queue_id);

    // Queue operations
    QueueItem* get_queue_item(const std::string& queue_id);
    std::vector<QueueItem*> get_queue_items();
    std::vector<QueueItem*> get_queue_items_by_status(QueueItem::QueueStatus status);
    QueueItem* get_next_queue_item();
    bool process_next_queue_item();

    // Project templates
    std::string create_project_from_template(const std::string& template_id, const std::string& project_name);
    std::vector<ProjectTemplate> get_available_templates();
    bool create_template_from_project(const std::string& project_id, const std::string& template_name, const std::string& template_description);
    bool delete_template(const std::string& template_id);

    // Project validation and analysis
    bool validate_project(const std::string& project_id);
    std::vector<std::string> get_project_issues(const std::string& project_id);
    double calculate_project_readiness(const std::string& project_id);
    std::map<std::string, double> get_project_metrics(const std::string& project_id);

    // Collaboration and sharing
    bool add_collaborator(const std::string& project_id, const std::string& username, const std::string& permissions);
    bool remove_collaborator(const std::string& project_id, const std::string& username);
    bool update_permissions(const std::string& project_id, const std::string& username, const std::string& permissions);
    std::vector<std::string> get_collaborators(const std::string& project_id);

    // Backup and recovery
    bool create_backup(const std::string& project_id);
    bool restore_from_backup(const std::string& project_id, const std::string& backup_path);
    std::vector<std::string> get_available_backups(const std::string& project_id);
    bool enable_auto_backup(const std::string& project_id, bool enable);

    // Statistics and reporting
    ProjectStatistics get_project_statistics();
    std::map<std::string, double> get_user_statistics(const std::string& username);
    std::string generate_project_report(const std::string& project_id);
    std::string generate_queue_report();

    // Event callbacks
    void set_project_created_callback(std::function<void(const Project&)> callback);
    void set_project_modified_callback(std::function<void(const Project&)> callback);
    void set_queue_item_added_callback(std::function<void(const QueueItem&)> callback);
    void set_queue_item_updated_callback(std::function<void(const QueueItem&)> callback);
    void set_queue_item_completed_callback(std::function<void(const QueueItem&)> callback);

    // Configuration
    void set_default_project_location(const std::string& path);
    void set_auto_save_interval(int seconds);
    void set_max_backup_count(int count);
    void enable_project_validation(bool enable);

private:
    std::map<std::string, std::unique_ptr<Project>> projects_;
    std::map<std::string, std::unique_ptr<QueueItem>> print_queue_;
    std::map<std::string, ProjectTemplate> templates_;
    std::map<std::string, std::vector<std::string>> user_projects_;

    // System configuration
    std::string default_project_location_ = "./projects";
    int auto_save_interval_ = 300; // 5 minutes
    int max_backup_count_ = 10;
    bool enable_validation_ = true;

    // Event callbacks
    std::function<void(const Project&)> on_project_created_;
    std::function<void(const Project&)> on_project_modified_;
    std::function<void(const QueueItem&)> on_queue_item_added_;
    std::function<void(const QueueItem&)> on_queue_item_updated_;
    std::function<void(const QueueItem&)> on_queue_item_completed_;

    // Auto-save timer
    std::chrono::system_clock::time_point last_auto_save_;

    // Internal methods
    std::string generate_project_id();
    std::string generate_item_id();
    std::string generate_queue_id();
    std::string generate_template_id();

    bool validate_project_structure(const Project& project) const;
    bool validate_item_dependencies(const Project& project) const;
    bool validate_file_paths(const Project& project) const;

    void update_project_modification_time(const std::string& project_id);
    void auto_save_projects();
    void cleanup_old_backups();

    // File operations
    bool copy_file_to_project(const std::string& source_path, const std::string& project_id, std::string& destination_path);
    bool create_project_directory(const std::string& project_id);
    std::string get_project_path(const std::string& project_id) const;

    // Queue management
    void update_queue_order();
    void assign_printer_to_queue_item(QueueItem& item);
    void estimate_queue_item_timing(QueueItem& item);

    // Template management
    void initialize_default_templates();
    ProjectTemplate create_default_template(const std::string& name, const std::string& category);
    void save_template(const ProjectTemplate& template_data);
    ProjectTemplate load_template(const std::string& template_id);

    // Serialization
    bool serialize_project(const Project& project, const std::string& filepath) const;
    bool deserialize_project(const std::string& filepath, Project& project) const;
    bool serialize_queue_item(const QueueItem& item, const std::string& filepath) const;
    bool deserialize_queue_item(const std::string& filepath, QueueItem& item) const;

    // Utility methods
    void notify_project_created(const Project& project);
    void notify_project_modified(const Project& project);
    void notify_queue_item_added(const QueueItem& item);
    void notify_queue_item_updated(const QueueItem& item);
    void notify_queue_item_completed(const QueueItem& item);

    std::string get_file_hash(const std::string& filepath) const;
    std::string get_mime_type(const std::string& filepath) const;
    size_t get_file_size(const std::string& filepath) const;
};

/**
 * @brief Project automation and scripting system
 */
class ProjectAutomation {
public:
    ProjectAutomation(ProjectManagementSystem& project_system);
    ~ProjectAutomation() = default;

    // Script execution
    bool execute_script(const std::string& script_path, const std::string& project_id);
    bool execute_command(const std::string& command, const std::string& project_id, std::map<std::string, std::string>& results);

    // Automation workflows
    bool create_automation_workflow(const std::string& workflow_name, const std::vector<std::string>& commands);
    bool execute_workflow(const std::string& workflow_name, const std::string& project_id);
    std::vector<std::string> get_available_workflows();

    // Scheduled tasks
    bool schedule_task(const std::string& task_name, const std::string& project_id, const std::chrono::system_clock::time_point& schedule_time);
    bool cancel_scheduled_task(const std::string& task_id);
    std::vector<std::string> get_scheduled_tasks();

    // Event triggers
    bool add_event_trigger(const std::string& event_name, const std::string& script_path);
    bool remove_event_trigger(const std::string& event_name);
    bool trigger_event(const std::string& event_name, const std::string& project_id);

private:
    ProjectManagementSystem& project_system_;
    std::map<std::string, std::vector<std::string>> workflows_;
    std::map<std::string, std::string> event_triggers_;
    std::map<std::string, std::chrono::system_clock::time_point> scheduled_tasks_;

    // Script execution environment
    bool execute_project_command(const std::string& command, const std::string& project_id, std::map<std::string, std::string>& results);
    bool execute_file_command(const std::string& command, const std::string& project_id, std::map<std::string, std::string>& results);
    bool execute_queue_command(const std::string& command, const std::string& project_id, std::map<std::string, std::string>& results);

    // Event handling
    void handle_project_created(const Project& project);
    void handle_project_modified(const Project& project);
    void handle_queue_item_added(const QueueItem& item);
    void handle_queue_item_completed(const QueueItem& item);
};

/**
 * @brief Project analytics and insights
 */
class ProjectAnalytics {
public:
    ProjectAnalytics(const ProjectManagementSystem& project_system);
    ~ProjectAnalytics() = default;

    // Project insights
    std::map<std::string, double> analyze_project_efficiency(const std::string& project_id);
    std::map<std::string, double> analyze_resource_usage(const std::string& project_id);
    std::vector<std::string> generate_project_recommendations(const std::string& project_id);

    // System-wide analytics
    std::map<std::string, double> get_system_efficiency_metrics();
    std::map<std::string, double> get_resource_utilization_metrics();
    std::map<std::string, double> get_user_productivity_metrics();

    // Predictive analytics
    double predict_print_success_probability(const std::string& project_id);
    std::chrono::system_clock::time_point predict_project_completion(const std::string& project_id);
    double predict_material_requirements(const std::string& project_id);

    // Trend analysis
    std::map<std::string, std::vector<double>> analyze_usage_trends(int days = 30);
    std::map<std::string, double> analyze_success_rate_trends(int days = 30);
    std::map<std::string, double> analyze_efficiency_trends(int days = 30);

    // Reporting
    std::string generate_analytics_report();
    std::string generate_user_report(const std::string& username);
    std::string generate_system_health_report();

private:
    const ProjectManagementSystem& project_system_;

    // Analysis algorithms
    double calculate_project_complexity_score(const Project& project) const;
    double calculate_project_efficiency_score(const Project& project) const;
    double calculate_user_efficiency_score(const std::string& username) const;

    // Predictive algorithms
    std::vector<double> calculate_success_probability_factors(const Project& project) const;
    double calculate_completion_time_estimate(const Project& project) const;

    // Trend analysis
    std::vector<double> calculate_moving_average(const std::vector<double>& data, int window_size) const;
    double calculate_trend_slope(const std::vector<double>& data) const;
    double calculate_seasonal_pattern(const std::vector<double>& data) const;
};

} // namespace project_management
} // namespace turbo_snail