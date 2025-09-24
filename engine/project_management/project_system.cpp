#include "project_system.hpp"
#include <fstream>
#include <chrono>
#include <algorithm>
#include <filesystem>
#include <random>
#include <sstream>

namespace turbo_snail {
namespace project_management {

// Project Implementation
Project::Project(const std::string& name, const std::string& description)
    : name_(name), description_(description), status_(ProjectStatus::CREATED) {

    // Generate unique ID
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999);

    std::stringstream ss;
    ss << "PROJ_" << timestamp << "_" << dis(gen);
    id_ = ss.str();

    // Set creation time
    creation_time_ = now;
    last_modified_ = now;

    // Initialize default settings
    settings_.print_quality = PrintQuality::STANDARD;
    settings_.layer_height = 0.2;
    settings_.infill_density = 20.0;
    settings_.support_enabled = false;
    settings_.brim_enabled = false;
    settings_.raft_enabled = false;

    // Initialize statistics
    stats_.total_print_time = 0.0;
    stats_.estimated_material_usage = 0.0;
    stats_.success_rate = 100.0;
    stats_.print_count = 0;
}

void Project::add_model(const std::string& model_path, const ModelProperties& props) {
    ModelFile model;
    model.path = model_path;
    model.properties = props;
    model.id = "MODEL_" + std::to_string(models_.size() + 1);
    model.added_time = std::chrono::system_clock::now();

    models_.push_back(model);
    update_modification_time();
}

bool Project::remove_model(const std::string& model_id) {
    auto it = std::find_if(models_.begin(), models_.end(),
        [&model_id](const ModelFile& model) { return model.id == model_id; });

    if (it != models_.end()) {
        models_.erase(it);
        update_modification_time();
        return true;
    }
    return false;
}

void Project::update_model_properties(const std::string& model_id, const ModelProperties& props) {
    auto it = std::find_if(models_.begin(), models_.end(),
        [&model_id](const ModelFile& model) { return model.id == model_id; });

    if (it != models_.end()) {
        it->properties = props;
        update_modification_time();
    }
}

void Project::set_print_settings(const PrintSettings& settings) {
    settings_ = settings;
    update_modification_time();
}

void Project::add_tag(const std::string& tag) {
    if (std::find(tags_.begin(), tags_.end(), tag) == tags_.end()) {
        tags_.push_back(tag);
        update_modification_time();
    }
}

bool Project::remove_tag(const std::string& tag) {
    auto it = std::find(tags_.begin(), tags_.end(), tag);
    if (it != tags_.end()) {
        tags_.erase(it);
        update_modification_time();
        return true;
    }
    return false;
}

void Project::add_note(const std::string& note) {
    Note new_note;
    new_note.content = note;
    new_note.timestamp = std::chrono::system_clock::now();

    notes_.push_back(new_note);
    update_modification_time();
}

void Project::update_statistics(const ProjectStatistics& stats) {
    stats_ = stats;
    update_modification_time();
}

void Project::set_status(ProjectStatus status) {
    status_ = status;
    update_modification_time();
}

std::string Project::get_status_string() const {
    switch (status_) {
        case ProjectStatus::CREATED: return "Created";
        case ProjectStatus::READY_TO_PRINT: return "Ready to Print";
        case ProjectStatus::PRINTING: return "Printing";
        case ProjectStatus::COMPLETED: return "Completed";
        case ProjectStatus::FAILED: return "Failed";
        case ProjectStatus::ON_HOLD: return "On Hold";
        case ProjectStatus::ARCHIVED: return "Archived";
        default: return "Unknown";
    }
}

void Project::update_modification_time() {
    last_modified_ = std::chrono::system_clock::now();
}

// PrintQueue Implementation
PrintQueue::PrintQueue() {
    // Initialize queue with default settings
    settings_.max_queue_size = 50;
    settings_.auto_process = true;
    settings_.pause_on_failure = true;
    settings_.retry_attempts = 3;
    settings_.priority_weight_high = 3.0;
    settings_.priority_weight_normal = 1.0;
    settings_.priority_weight_low = 0.5;
}

std::string PrintQueue::add_job(const PrintJob& job) {
    if (queue_.size() >= settings_.max_queue_size) {
        throw std::runtime_error("Queue is full");
    }

    // Add job to queue
    queue_.push_back(job);
    job_added_signal(job.id);

    // Auto-process if enabled
    if (settings_.auto_process && !is_processing_) {
        process_next_job();
    }

    return job.id;
}

bool PrintQueue::remove_job(const std::string& job_id) {
    auto it = std::find_if(queue_.begin(), queue_.end(),
        [&job_id](const PrintJob& job) { return job.id == job_id; });

    if (it != queue_.end()) {
        if (it->status == PrintJobStatus::PROCESSING) {
            // Cannot remove processing job
            return false;
        }

        queue_.erase(it);
        job_removed_signal(job_id);
        return true;
    }

    return false;
}

bool PrintQueue::prioritize_job(const std::string& job_id, PrintPriority priority) {
    auto it = std::find_if(queue_.begin(), queue_.end(),
        [&job_id](const PrintJob& job) { return job.id == job_id; });

    if (it != queue_.end() && it->status == PrintJobStatus::QUEUED) {
        it->priority = priority;
        it->last_modified = std::chrono::system_clock::now();

        // Re-sort queue by priority
        sort_queue();
        return true;
    }

    return false;
}

bool PrintQueue::pause_job(const std::string& job_id) {
    auto it = std::find_if(queue_.begin(), queue_.end(),
        [&job_id](const PrintJob& job) { return job.id == job_id; });

    if (it != queue_.end()) {
        if (it->status == PrintJobStatus::PROCESSING) {
            it->status = PrintJobStatus::PAUSED;
            it->paused_time = std::chrono::system_clock::now();
            job_paused_signal(job_id);
            return true;
        } else if (it->status == PrintJobStatus::QUEUED) {
            it->status = PrintJobStatus::PAUSED;
            it->paused_time = std::chrono::system_clock::now();
            job_paused_signal(job_id);
            return true;
        }
    }

    return false;
}

bool PrintQueue::resume_job(const std::string& job_id) {
    auto it = std::find_if(queue_.begin(), queue_.end(),
        [&job_id](const PrintJob& job) { return job.id == job_id; });

    if (it != queue_.end()) {
        if (it->status == PrintJobStatus::PAUSED) {
            it->status = PrintJobStatus::QUEUED;
            it->resumed_time = std::chrono::system_clock::now();
            job_resumed_signal(job_id);

            // Auto-process if enabled
            if (settings_.auto_process && !is_processing_) {
                process_next_job();
            }
            return true;
        }
    }

    return false;
}

bool PrintQueue::cancel_job(const std::string& job_id) {
    auto it = std::find_if(queue_.begin(), queue_.end(),
        [&job_id](const PrintJob& job) { return job.id == job_id; });

    if (it != queue_.end()) {
        if (it->status == PrintJobStatus::PROCESSING) {
            it->status = PrintJobStatus::CANCELLED;
            it->completed_time = std::chrono::system_clock::now();
            is_processing_ = false;
        } else {
            it->status = PrintJobStatus::CANCELLED;
            it->completed_time = std::chrono::system_clock::now();
        }

        job_cancelled_signal(job_id);
        return true;
    }

    return false;
}

void PrintQueue::set_queue_settings(const QueueSettings& settings) {
    settings_ = settings;
}

std::vector<PrintJob> PrintQueue::get_queued_jobs() const {
    std::vector<PrintJob> queued;
    for (const auto& job : queue_) {
        if (job.status == PrintJobStatus::QUEUED) {
            queued.push_back(job);
        }
    }
    return queued;
}

std::vector<PrintJob> PrintQueue::get_processing_jobs() const {
    std::vector<PrintJob> processing;
    for (const auto& job : queue_) {
        if (job.status == PrintJobStatus::PROCESSING) {
            processing.push_back(job);
        }
    }
    return processing;
}

std::vector<PrintJob> PrintQueue::get_completed_jobs() const {
    std::vector<PrintJob> completed;
    for (const auto& job : queue_) {
        if (job.status == PrintJobStatus::COMPLETED || job.status == PrintJobStatus::FAILED) {
            completed.push_back(job);
        }
    }
    return completed;
}

PrintJob* PrintQueue::get_current_job() {
    auto it = std::find_if(queue_.begin(), queue_.end(),
        [](const PrintJob& job) { return job.status == PrintJobStatus::PROCESSING; });

    return it != queue_.end() ? &(*it) : nullptr;
}

void PrintQueue::process_next_job() {
    if (is_processing_) {
        return;
    }

    // Find next job to process
    for (auto& job : queue_) {
        if (job.status == PrintJobStatus::QUEUED) {
            job.status = PrintJobStatus::PROCESSING;
            job.started_time = std::chrono::system_clock::now();
            is_processing_ = true;

            job_started_signal(job.id);
            break;
        }
    }
}

void PrintQueue::complete_job(const std::string& job_id, bool success) {
    auto it = std::find_if(queue_.begin(), queue_.end(),
        [&job_id](const PrintJob& job) { return job.id == job_id; });

    if (it != queue_.end() && it->status == PrintJobStatus::PROCESSING) {
        it->status = success ? PrintJobStatus::COMPLETED : PrintJobStatus::FAILED;
        it->completed_time = std::chrono::system_clock::now();
        is_processing_ = false;

        if (success) {
            job_completed_signal(job_id);
        } else {
            job_failed_signal(job_id);

            // Retry logic
            if (it->retry_count < settings_.retry_attempts) {
                it->retry_count++;
                it->status = PrintJobStatus::QUEUED;
                job_retried_signal(job_id);
            } else if (settings_.pause_on_failure) {
                // Pause queue on failure
                settings_.auto_process = false;
            }
        }

        // Process next job
        if (settings_.auto_process) {
            process_next_job();
        }
    }
}

void PrintQueue::sort_queue() {
    std::sort(queue_.begin(), queue_.end(),
        [](const PrintJob& a, const PrintJob& b) {
            if (a.status != b.status) {
                return a.status < b.status;
            }

            // Sort by priority within same status
            if (a.priority != b.priority) {
                return a.priority > b.priority;
            }

            // Sort by creation time
            return a.created_time < b.created_time;
        });
}

// ProjectTemplate Implementation
ProjectTemplate::ProjectTemplate(const std::string& name, const std::string& description)
    : name_(name), description_(description) {

    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();

    id_ = "TEMPLATE_" + std::to_string(timestamp);
    created_time_ = now;
}

void ProjectTemplate::add_model_template(const ModelTemplate& model_template) {
    model_templates_.push_back(model_template);
}

void ProjectTemplate::set_default_settings(const PrintSettings& settings) {
    default_settings_ = settings;
}

void ProjectTemplate::add_required_tag(const std::string& tag) {
    if (std::find(required_tags_.begin(), required_tags_.end(), tag) == required_tags_.end()) {
        required_tags_.push_back(tag);
    }
}

Project ProjectTemplate::create_project(const std::string& project_name) const {
    Project project(project_name, "Created from template: " + name_);

    // Apply template settings
    project.set_print_settings(default_settings_);

    // Add required tags
    for (const auto& tag : required_tags_) {
        project.add_tag(tag);
    }

    // Add model templates
    for (const auto& model_template : model_templates_) {
        project.add_model(model_template.default_path, model_template.properties);
    }

    return project;
}

// ProjectAutomation Implementation
ProjectAutomation::ProjectAutomation() {
    auto now = std::chrono::system_clock::now();
    settings_.auto_save_interval = 300; // 5 minutes
    settings_.auto_backup_count = 10;
    settings_.auto_archive_completed = true;
    settings_.auto_cleanup_old_projects = true;
    settings_.cleanup_threshold_days = 30;
    last_auto_save_ = now;
    last_backup_ = now;
    last_cleanup_ = now;
}

void ProjectAutomation::set_automation_settings(const AutomationSettings& settings) {
    settings_ = settings;
}

void ProjectAutomation::add_automation_rule(const AutomationRule& rule) {
    rules_.push_back(rule);
}

bool ProjectAutomation::remove_automation_rule(const std::string& rule_id) {
    auto it = std::find_if(rules_.begin(), rules_.end(),
        [&rule_id](const AutomationRule& rule) { return rule.id == rule_id; });

    if (it != rules_.end()) {
        rules_.erase(it);
        return true;
    }
    return false;
}

void ProjectAutomation::process_auto_save(ProjectManagementSystem& manager) {
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        now - last_auto_save_).count();

    if (elapsed >= settings_.auto_save_interval) {
        for (const auto& project : manager.get_all_projects()) {
            if (project.get_status() == ProjectStatus::PRINTING ||
                project.get_status() == ProjectStatus::READY_TO_PRINT) {
                manager.save_project(project.get_id());
            }
        }
        last_auto_save_ = now;
    }
}

void ProjectAutomation::process_auto_backup(ProjectManagementSystem& manager) {
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::hours>(
        now - last_backup_).count();

    if (elapsed >= 24) { // Daily backup
        manager.backup_all_projects();
        last_backup_ = now;
    }
}

void ProjectAutomation::process_auto_cleanup(ProjectManagementSystem& manager) {
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::hours>(
        now - last_cleanup_).count();

    if (elapsed >= 24 * 7) { // Weekly cleanup
        if (settings_.auto_cleanup_old_projects) {
            manager.cleanup_old_projects(settings_.cleanup_threshold_days);
        }
        last_cleanup_ = now;
    }
}

void ProjectAutomation::apply_automation_rules(ProjectManagementSystem& manager, const Project& project) {
    for (const auto& rule : rules_) {
        if (rule.condition(project)) {
            rule.action(manager, project.get_id());
        }
    }
}

// ProjectCollaboration Implementation
ProjectCollaboration::ProjectCollaboration() {
    settings_.enable_real_time_sync = true;
    settings_.enable_conflict_resolution = true;
    settings_.enable_change_notifications = true;
    settings_.max_collaborators_per_project = 10;
}

void ProjectCollaboration::set_collaboration_settings(const CollaborationSettings& settings) {
    settings_ = settings;
}

std::string ProjectCollaboration::invite_collaborator(
    const std::string& project_id,
    const Collaborator& collaborator,
    CollaborationRole role) {

    // Generate invitation
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();

    std::string invitation_id = "INV_" + std::to_string(timestamp);

    Invitation invitation;
    invitation.id = invitation_id;
    invitation.project_id = project_id;
    invitation.collaborator = collaborator;
    invitation.role = role;
    invitation.created_time = now;
    invitation.expires_time = now + std::chrono::hours(24 * 7); // 7 days
    invitation.status = InvitationStatus::PENDING;

    invitations_[invitation_id] = invitation;

    // Send notification
    collaborator_invited_signal(invitation_id);

    return invitation_id;
}

bool ProjectCollaboration::accept_invitation(const std::string& invitation_id) {
    auto it = invitations_.find(invitation_id);
    if (it != invitations_.end() && it->second.status == InvitationStatus::PENDING) {
        it->second.status = InvitationStatus::ACCEPTED;
        it->second.accepted_time = std::chrono::system_clock::now();

        // Add collaborator to project
        collaborator_added_signal(it->second.project_id, it->second.collaborator);

        return true;
    }
    return false;
}

bool ProjectCollaboration::reject_invitation(const std::string& invitation_id) {
    auto it = invitations_.find(invitation_id);
    if (it != invitations_.end() && it->second.status == InvitationStatus::PENDING) {
        it->second.status = InvitationStatus::REJECTED;
        it->second.rejected_time = std::chrono::system_clock::now();

        collaborator_removed_signal(it->second.project_id, it->second.collaborator.id);

        return true;
    }
    return false;
}

bool ProjectCollaboration::add_comment(const std::string& project_id, const Comment& comment) {
    auto now = std::chrono::system_clock::now();

    Comment new_comment = comment;
    new_comment.timestamp = now;
    new_comment.id = "COMMENT_" + std::to_string(comments_.size() + 1);

    comments_[project_id].push_back(new_comment);

    comment_added_signal(project_id, new_comment.id);
    return true;
}

bool ProjectCollaboration::add_change(const std::string& project_id, const ChangeRecord& change) {
    auto now = std::chrono::system_clock::now();

    ChangeRecord new_change = change;
    new_change.timestamp = now;
    new_change.id = "CHANGE_" + std::to_string(changes_.size() + 1);

    changes_[project_id].push_back(new_change);

    // Check for conflicts
    if (settings_.enable_conflict_resolution) {
        resolve_conflicts(project_id);
    }

    change_added_signal(project_id, new_change.id);
    return true;
}

void ProjectCollaboration::resolve_conflicts(const std::string& project_id) {
    auto& project_changes = changes_[project_id];

    // Simple conflict resolution: keep the most recent change
    std::sort(project_changes.begin(), project_changes.end(),
        [](const ChangeRecord& a, const ChangeRecord& b) {
            return a.timestamp > b.timestamp;
        });

    // Remove older conflicting changes
    std::vector<ChangeRecord> resolved_changes;
    std::set<std::string> processed_elements;

    for (const auto& change : project_changes) {
        if (processed_elements.find(change.element_id) == processed_elements.end()) {
            resolved_changes.push_back(change);
            processed_elements.insert(change.element_id);
        }
    }

    changes_[project_id] = resolved_changes;
}

// ProjectBackup Implementation
ProjectBackup::ProjectBackup() {
    settings_.auto_backup = true;
    settings_.backup_interval_hours = 24;
    settings_.max_backups_per_project = 5;
    settings_.compression_enabled = true;
    settings_.encryption_enabled = false;
    settings_.backup_location = "./backups/";
}

void ProjectBackup::set_backup_settings(const BackupSettings& settings) {
    settings_ = settings;
}

std::string ProjectBackup::create_backup(const Project& project) {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();

    std::string backup_id = "BACKUP_" + std::to_string(timestamp);
    std::string backup_filename = project.get_id() + "_" + std::to_string(timestamp) + ".json";

    BackupInfo backup;
    backup.id = backup_id;
    backup.project_id = project.get_id();
    backup.timestamp = now;
    backup.filename = backup_filename;
    backup.size_bytes = 0; // Will be set after serialization
    backup.is_automatic = false;
    backup.is_compressed = settings_.compression_enabled;
    backup.is_encrypted = settings_.encryption_enabled;

    // Serialize project to backup file
    nlohmann::json backup_data;
    backup_data["project"] = project.to_json();
    backup_data["backup_info"] = {
        {"id", backup.id},
        {"project_id", backup.project_id},
        {"timestamp", std::chrono::duration_cast<std::chrono::milliseconds>(
            backup.timestamp.time_since_epoch()).count()},
        {"is_compressed", backup.is_compressed},
        {"is_encrypted", backup.is_encrypted}
    };

    std::string backup_path = settings_.backup_location + backup_filename;
    std::ofstream backup_file(backup_path);
    backup_file << backup_data.dump(4);
    backup_file.close();

    backup.size_bytes = std::filesystem::file_size(backup_path);
    backups_[backup_id] = backup;

    backup_created_signal(backup_id);
    return backup_id;
}

bool ProjectBackup::restore_backup(const std::string& backup_id, Project& project) {
    auto it = backups_.find(backup_id);
    if (it == backups_.end()) {
        return false;
    }

    std::string backup_path = settings_.backup_location + it->second.filename;
    std::ifstream backup_file(backup_path);

    if (!backup_file.is_open()) {
        return false;
    }

    nlohmann::json backup_data;
    backup_file >> backup_data;
    backup_file.close();

    // Restore project from backup
    project.from_json(backup_data["project"]);

    backup_restored_signal(backup_id);
    return true;
}

bool ProjectBackup::delete_backup(const std::string& backup_id) {
    auto it = backups_.find(backup_id);
    if (it == backups_.end()) {
        return false;
    }

    std::string backup_path = settings_.backup_location + it->second.filename;
    std::filesystem::remove(backup_path);

    backups_.erase(it);
    backup_deleted_signal(backup_id);
    return true;
}

std::vector<BackupInfo> ProjectBackup::get_project_backups(const std::string& project_id) const {
    std::vector<BackupInfo> project_backups;

    for (const auto& [backup_id, backup] : backups_) {
        if (backup.project_id == project_id) {
            project_backups.push_back(backup);
        }
    }

    std::sort(project_backups.begin(), project_backups.end(),
        [](const BackupInfo& a, const BackupInfo& b) {
            return a.timestamp > b.timestamp;
        });

    return project_backups;
}

void ProjectBackup::cleanup_old_backups() {
    std::map<std::string, std::vector<BackupInfo>> project_backups;

    // Group backups by project
    for (const auto& [backup_id, backup] : backups_) {
        project_backups[backup.project_id].push_back(backup);
    }

    // Keep only the most recent backups per project
    for (auto& [project_id, backups] : project_backups) {
        std::sort(backups.begin(), backups.end(),
            [](const BackupInfo& a, const BackupInfo& b) {
                return a.timestamp > b.timestamp;
            });

        // Remove excess backups
        while (backups.size() > settings_.max_backups_per_project) {
            const auto& backup_to_remove = backups.back();
            delete_backup(backup_to_remove.id);
            backups.pop_back();
        }
    }
}

// ProjectAnalytics Implementation
ProjectAnalytics::ProjectAnalytics() {
    settings_.enable_usage_tracking = true;
    settings_.enable_performance_tracking = true;
    settings_.enable_success_rate_tracking = true;
    settings_.anonymous_data_collection = true;
}

void ProjectAnalytics::set_analytics_settings(const AnalyticsSettings& settings) {
    settings_ = settings;
}

void ProjectAnalytics::record_project_event(const std::string& project_id, const ProjectEvent& event) {
    auto now = std::chrono::system_clock::now();

    ProjectEvent new_event = event;
    new_event.timestamp = now;

    events_[project_id].push_back(new_event);

    // Update analytics
    update_analytics(project_id);
}

void ProjectAnalytics::update_analytics(const std::string& project_id) {
    auto& project_events = events_[project_id];

    // Calculate success rate
    int successful_events = 0;
    int total_events = 0;

    for (const auto& event : project_events) {
        if (event.type == ProjectEventType::PRINT_COMPLETED) {
            successful_events++;
        }
        if (event.type == ProjectEventType::PRINT_STARTED ||
            event.type == ProjectEventType::PRINT_COMPLETED ||
            event.type == ProjectEventType::PRINT_FAILED) {
            total_events++;
        }
    }

    if (total_events > 0) {
        analytics_[project_id].success_rate = (successful_events * 100.0) / total_events;
    }

    // Calculate average print time
    double total_print_time = 0.0;
    int print_count = 0;

    for (const auto& event : project_events) {
        if (event.type == ProjectEventType::PRINT_COMPLETED) {
            total_print_time += event.duration_seconds;
            print_count++;
        }
    }

    if (print_count > 0) {
        analytics_[project_id].average_print_time = total_print_time / print_count;
    }

    // Calculate material usage
    double total_material = 0.0;
    for (const auto& event : project_events) {
        if (event.type == ProjectEventType::PRINT_COMPLETED) {
            total_material += event.material_usage_grams;
        }
    }

    analytics_[project_id].total_material_used = total_material;

    // Update usage statistics
    analytics_[project_id].total_prints = print_count;
    analytics_[project_id].last_activity = std::chrono::system_clock::now();
}

AnalyticsData ProjectAnalytics::get_project_analytics(const std::string& project_id) const {
    auto it = analytics_.find(project_id);
    if (it != analytics_.end()) {
        return it->second;
    }

    return AnalyticsData{};
}

std::vector<ProjectEvent> ProjectAnalytics::get_project_events(const std::string& project_id) const {
    auto it = events_.find(project_id);
    if (it != events_.end()) {
        return it->second;
    }

    return {};
}

// ProjectManagementSystem Implementation
ProjectManagementSystem::ProjectManagementSystem() {
    // Initialize subsystems
    automation_ = std::make_unique<ProjectAutomation>();
    collaboration_ = std::make_unique<ProjectCollaboration>();
    backup_ = std::make_unique<ProjectBackup>();
    analytics_ = std::make_unique<ProjectAnalytics>();

    // Create data directory if it doesn't exist
    std::filesystem::create_directories("./projects/");
    std::filesystem::create_directories("./templates/");
    std::filesystem::create_directories("./backups/");

    // Load existing projects
    load_all_projects();
    load_all_templates();
}

ProjectManagementSystem::~ProjectManagementSystem() = default;

std::string ProjectManagementSystem::create_project(const std::string& name, const std::string& description) {
    Project project(name, description);
    projects_[project.get_id()] = project;

    // Save project
    save_project(project.get_id());

    // Record creation event
    ProjectEvent event;
    event.type = ProjectEventType::PROJECT_CREATED;
    event.description = "Project created: " + name;
    analytics_->record_project_event(project.get_id(), event);

    project_created_signal(project.get_id());
    return project.get_id();
}

bool ProjectManagementSystem::delete_project(const std::string& project_id) {
    auto it = projects_.find(project_id);
    if (it != projects_.end()) {
        // Remove project file
        std::string project_path = "./projects/" + project_id + ".json";
        std::filesystem::remove(project_path);

        // Remove from memory
        projects_.erase(it);

        // Record deletion event
        ProjectEvent event;
        event.type = ProjectEventType::PROJECT_DELETED;
        event.description = "Project deleted";
        analytics_->record_project_event(project_id, event);

        project_deleted_signal(project_id);
        return true;
    }
    return false;
}

Project* ProjectManagementSystem::get_project(const std::string& project_id) {
    auto it = projects_.find(project_id);
    return it != projects_.end() ? &it->second : nullptr;
}

const Project* ProjectManagementSystem::get_project(const std::string& project_id) const {
    auto it = projects_.find(project_id);
    return it != projects_.end() ? &it->second : nullptr;
}

std::vector<Project> ProjectManagementSystem::get_all_projects() const {
    std::vector<Project> all_projects;
    for (const auto& [id, project] : projects_) {
        all_projects.push_back(project);
    }
    return all_projects;
}

std::vector<Project> ProjectManagementSystem::get_projects_by_status(ProjectStatus status) const {
    std::vector<Project> filtered_projects;
    for (const auto& [id, project] : projects_) {
        if (project.get_status() == status) {
            filtered_projects.push_back(project);
        }
    }
    return filtered_projects;
}

std::vector<Project> ProjectManagementSystem::get_projects_by_tag(const std::string& tag) const {
    std::vector<Project> tagged_projects;
    for (const auto& [id, project] : projects_) {
        const auto& tags = project.get_tags();
        if (std::find(tags.begin(), tags.end(), tag) != tags.end()) {
            tagged_projects.push_back(project);
        }
    }
    return tagged_projects;
}

std::string ProjectManagementSystem::add_to_print_queue(const std::string& project_id, PrintPriority priority) {
    auto project = get_project(project_id);
    if (!project) {
        throw std::runtime_error("Project not found");
    }

    PrintJob job;
    job.project_id = project_id;
    job.priority = priority;
    job.status = PrintJobStatus::QUEUED;
    job.created_time = std::chrono::system_clock::now();
    job.last_modified = job.created_time;

    // Calculate estimated print time and material usage
    const auto& stats = project->get_statistics();
    job.estimated_print_time = stats.total_print_time;
    job.estimated_material_usage = stats.estimated_material_usage;

    std::string job_id = print_queue_.add_job(job);

    // Record queue event
    ProjectEvent event;
    event.type = ProjectEventType::ADDED_TO_QUEUE;
    event.description = "Added to print queue with priority: " + std::to_string(static_cast<int>(priority));
    analytics_->record_project_event(project_id, event);

    return job_id;
}

bool ProjectManagementSystem::validate_project(const std::string& project_id) {
    auto project = get_project(project_id);
    if (!project) {
        return false;
    }

    // Basic validation
    if (project->get_models().empty()) {
        return false;
    }

    // Check model files exist
    for (const auto& model : project->get_models()) {
        if (!std::filesystem::exists(model.path)) {
            return false;
        }
    }

    // Validate print settings
    const auto& settings = project->get_print_settings();
    if (settings.layer_height <= 0.0 || settings.infill_density < 0.0 || settings.infill_density > 100.0) {
        return false;
    }

    project->set_status(ProjectStatus::READY_TO_PRINT);
    return true;
}

std::string ProjectManagementSystem::create_template(const std::string& name, const std::string& description) {
    ProjectTemplate template_obj(name, description);
    templates_[template_obj.get_id()] = template_obj;

    save_template(template_obj.get_id());
    template_created_signal(template_obj.get_id());

    return template_obj.get_id();
}

bool ProjectManagementSystem::delete_template(const std::string& template_id) {
    auto it = templates_.find(template_id);
    if (it != templates_.end()) {
        std::string template_path = "./templates/" + template_id + ".json";
        std::filesystem::remove(template_path);

        templates_.erase(it);
        template_deleted_signal(template_id);
        return true;
    }
    return false;
}

ProjectTemplate* ProjectManagementSystem::get_template(const std::string& template_id) {
    auto it = templates_.find(template_id);
    return it != templates_.end() ? &it->second : nullptr;
}

std::vector<ProjectTemplate> ProjectManagementSystem::get_all_templates() const {
    std::vector<ProjectTemplate> all_templates;
    for (const auto& [id, template_obj] : templates_) {
        all_templates.push_back(template_obj);
    }
    return all_templates;
}

bool ProjectManagementSystem::save_project(const std::string& project_id) {
    auto project = get_project(project_id);
    if (!project) {
        return false;
    }

    std::string project_path = "./projects/" + project_id + ".json";
    std::ofstream project_file(project_path);

    if (!project_file.is_open()) {
        return false;
    }

    nlohmann::json project_data = project->to_json();
    project_file << project_data.dump(4);
    project_file.close();

    return true;
}

bool ProjectManagementSystem::load_project(const std::string& project_id) {
    std::string project_path = "./projects/" + project_id + ".json";
    std::ifstream project_file(project_path);

    if (!project_file.is_open()) {
        return false;
    }

    nlohmann::json project_data;
    project_file >> project_data;
    project_file.close();

    Project project;
    project.from_json(project_data);
    projects_[project_id] = project;

    return true;
}

bool ProjectManagementSystem::save_template(const std::string& template_id) {
    auto template_obj = get_template(template_id);
    if (!template_obj) {
        return false;
    }

    std::string template_path = "./templates/" + template_id + ".json";
    std::ofstream template_file(template_path);

    if (!template_file.is_open()) {
        return false;
    }

    nlohmann::json template_data = template_obj->to_json();
    template_file << template_data.dump(4);
    template_file.close();

    return true;
}

bool ProjectManagementSystem::load_template(const std::string& template_id) {
    std::string template_path = "./templates/" + template_id + ".json";
    std::ifstream template_file(template_path);

    if (!template_file.is_open()) {
        return false;
    }

    nlohmann::json template_data;
    template_file >> template_data;
    template_file.close();

    ProjectTemplate template_obj;
    template_obj.from_json(template_data);
    templates_[template_id] = template_obj;

    return true;
}

void ProjectManagementSystem::load_all_projects() {
    for (const auto& entry : std::filesystem::directory_iterator("./projects/")) {
        if (entry.path().extension() == ".json") {
            std::string project_id = entry.path().stem().string();
            load_project(project_id);
        }
    }
}

void ProjectManagementSystem::load_all_templates() {
    for (const auto& entry : std::filesystem::directory_iterator("./templates/")) {
        if (entry.path().extension() == ".json") {
            std::string template_id = entry.path().stem().string();
            load_template(template_id);
        }
    }
}

bool ProjectManagementSystem::backup_all_projects() {
    bool success = true;
    for (const auto& [id, project] : projects_) {
        if (!save_project(id)) {
            success = false;
        }
    }
    return success;
}

void ProjectManagementSystem::cleanup_old_projects(int days_threshold) {
    auto now = std::chrono::system_clock::now();
    auto threshold = now - std::chrono::hours(24 * days_threshold);

    std::vector<std::string> projects_to_delete;

    for (const auto& [id, project] : projects_) {
        if (project.get_last_modified() < threshold &&
            project.get_status() == ProjectStatus::ARCHIVED) {
            projects_to_delete.push_back(id);
        }
    }

    for (const auto& project_id : projects_to_delete) {
        delete_project(project_id);
    }
}

void ProjectManagementSystem::update_automation() {
    automation_->process_auto_save(*this);
    automation_->process_auto_backup(*this);
    automation_->process_auto_cleanup(*this);

    // Apply automation rules to all projects
    for (const auto& [id, project] : projects_) {
        automation_->apply_automation_rules(*this, project);
    }
}

AnalyticsData ProjectManagementSystem::get_system_analytics() const {
    AnalyticsData system_analytics;

    // Aggregate analytics from all projects
    for (const auto& [id, project] : projects_) {
        auto project_analytics = analytics_->get_project_analytics(id);

        system_analytics.total_prints += project_analytics.total_prints;
        system_analytics.success_rate = (system_analytics.success_rate + project_analytics.success_rate) / 2.0;
        system_analytics.total_material_used += project_analytics.total_material_used;

        if (project_analytics.average_print_time > 0) {
            system_analytics.average_print_time = (system_analytics.average_print_time + project_analytics.average_print_time) / 2.0;
        }
    }

    return system_analytics;
}

std::string ProjectManagementSystem::generate_project_report(const std::string& project_id) const {
    auto project = get_project(project_id);
    if (!project) {
        return "Project not found";
    }

    std::stringstream report;
    report << "Project Report: " << project->get_name() << "\n";
    report << "========================================\n\n";
    report << "ID: " << project->get_id() << "\n";
    report << "Description: " << project->get_description() << "\n";
    report << "Status: " << project->get_status_string() << "\n";
    report << "Created: " << std::chrono::system_clock::to_time_t(project->get_creation_time()) << "\n";
    report << "Last Modified: " << std::chrono::system_clock::to_time_t(project->get_last_modified()) << "\n\n";

    report << "Models (" << project->get_models().size() << "):\n";
    for (const auto& model : project->get_models()) {
        report << "  - " << model.id << ": " << model.path << "\n";
    }

    report << "\nTags: ";
    for (const auto& tag : project->get_tags()) {
        report << tag << ", ";
    }
    report << "\n\n";

    const auto& stats = project->get_statistics();
    report << "Statistics:\n";
    report << "  Total Print Time: " << stats.total_print_time << " minutes\n";
    report << "  Material Usage: " << stats.estimated_material_usage << " grams\n";
    report << "  Success Rate: " << stats.success_rate << "%\n";
    report << "  Print Count: " << stats.print_count << "\n\n";

    auto analytics = analytics_->get_project_analytics(project_id);
    report << "Analytics:\n";
    report << "  Average Print Time: " << analytics.average_print_time << " seconds\n";
    report << "  Total Material Used: " << analytics.total_material_used << " grams\n";
    report << "  Total Prints: " << analytics.total_prints << "\n";

    return report.str();
}

} // namespace project_management
} // namespace turbo_snail