/**
 * @file support_system.hpp
 * @brief Comprehensive support and maintenance system for TurboSnail production deployments
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <unordered_map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <functional>
#include <variant>
#include <queue>
#include <fstream>
#include <filesystem>
#include <random>

#include "../deployment/production_deployment_manager.hpp"
#include "../monitoring/production_monitoring_system.hpp"

namespace turbo_snail {
namespace deployment {
namespace support {

/**
 * @brief Support ticket priority levels
 */
enum class TicketPriority {
    LOW,
    MEDIUM,
    HIGH,
    URGENT,
    CRITICAL
};

/**
 * @brief Support ticket status
 */
enum class TicketStatus {
    OPEN,
    IN_PROGRESS,
    WAITING_FOR_CUSTOMER,
    WAITING_FOR_THIRD_PARTY,
    RESOLVED,
    CLOSED,
    CANCELLED
};

/**
 * @brief Support ticket categories
 */
enum class TicketCategory {
    TECHNICAL_SUPPORT,
    BILLING,
    ACCOUNT_MANAGEMENT,
    FEATURE_REQUEST,
    BUG_REPORT,
    PERFORMANCE_ISSUE,
    SECURITY_CONCERN,
    DEPLOYMENT_ISSUE,
    INTEGRATION_ISSUE,
    TRAINING,
    GENERAL_INQUIRY
};

/**
 * @brief Maintenance task types
 */
enum class MaintenanceTaskType {
    SYSTEM_BACKUP,
    SECURITY_UPDATE,
    PERFORMANCE_OPTIMIZATION,
    DATABASE_MAINTENANCE,
    LOG_ROTATION,
    CERTIFICATE_RENEWAL,
    INFRASTRUCTURE_UPDATE,
    MONITORING_SYSTEM_MAINTENANCE,
    BACKUP_VALIDATION,
    CAPACITY_PLANNING
};

/**
 * @brief Knowledge base article types
 */
enum class KnowledgeBaseType {
    FAQ,
    TROUBLESHOOTING_GUIDE,
    HOW_TO,
    BEST_PRACTICES,
    API_DOCUMENTATION,
    CONFIGURATION_GUIDE,
    INSTALLATION_GUIDE,
    RELEASE_NOTES,
    KNOWN_ISSUES,
    VIDEO_TUTORIAL
};

/**
 * @brief Support ticket
 */
struct SupportTicket {
    std::string ticket_id;
    std::string customer_id;
    std::string deployment_id;
    std::string title;
    std::string description;
    TicketCategory category;
    TicketPriority priority;
    TicketStatus status;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::chrono::system_clock::time_point due_date;
    std::chrono::system_clock::time_point resolved_at;

    std::string assigned_agent;
    std::string assigned_team;
    std::vector<std::string> tags;
    std::vector<std::string> attachments;

    // Communication history
    struct TicketMessage {
        std::string message_id;
        std::string author;
        std::string content;
        std::chrono::system_clock::time_point timestamp;
        bool is_internal;
        std::vector<std::string> attachments;
    };

    std::vector<TicketMessage> messages;

    // Resolution information
    std::string resolution_summary;
    int customer_satisfaction_score; // 1-5 rating
    std::string resolution_code;

    // SLA tracking
    double sla_response_time_hours;
    double sla_resolution_time_hours;
    bool sla_breached;

    SupportTicket() : priority(TicketPriority::MEDIUM), status(TicketStatus::OPEN),
                    customer_satisfaction_score(0), sla_breached(false) {}
};

/**
 * @brief Maintenance task
 */
struct MaintenanceTask {
    std::string task_id;
    std::string task_name;
    MaintenanceTaskType task_type;
    std::string description;
    std::string schedule_expression; // cron-like expression
    std::chrono::system_clock::time_point next_execution;
    std::chrono::system_clock::time_point last_execution;

    bool is_active;
    bool is_critical;
    std::string assigned_team;
    std::vector<std::string> dependencies;

    // Execution results
    struct ExecutionResult {
        bool success;
        std::string output;
        std::string error_message;
        std::chrono::system_clock::time_point execution_time;
        double duration_seconds;
    };

    std::vector<ExecutionResult> execution_history;
    int max_history_size{10};

    // Notification settings
    bool notify_on_success{false};
    bool notify_on_failure{true};
    std::vector<std::string> notification_emails;

    MaintenanceTask() : is_active(true), is_critical(false) {}
};

/**
 * @brief Knowledge base article
 */
struct KnowledgeBaseArticle {
    std::string article_id;
    std::string title;
    std::string content;
    KnowledgeBaseType type;
    std::vector<std::string> categories;
    std::vector<std::string> tags;
    std::vector<std::string> related_articles;

    std::string author;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::chrono::system_clock::time_point last_reviewed_at;

    // Analytics
    int view_count{0};
    int helpfullness_votes{0};
    int total_votes{0};
    double helpfullness_score{0.0};

    // Access control
    bool is_public{true};
    std::vector<std::string> required_roles;

    // Versioning
    int version{1};
    std::string change_log;

    KnowledgeBaseArticle() : is_public(true) {}
};

/**
 * @brief Support agent
 */
struct SupportAgent {
    std::string agent_id;
    std::string name;
    std::string email;
    std::string team;
    std::vector<std::string> specializations;
    std::vector<TicketCategory> supported_categories;

    // Availability
    bool is_active{true};
    bool is_available{true};
    std::chrono::system_clock::time_point last_activity;
    std::chrono::hours working_hours_start{9};
    std::chrono::hours working_hours_end{17};

    // Performance metrics
    int tickets_assigned{0};
    int tickets_resolved{0};
    double average_resolution_time_hours{0.0};
    double customer_satisfaction_score{0.0};
    int sla_compliance_percent{100};

    // Skills and certifications
    std::map<std::string, int> skill_levels; // skill -> level (1-10)
    std::vector<std::string> certifications;
    std::chrono::system_clock::time_point certification_expiry;

    // Capacity
    int max_concurrent_tickets{5};
    int current_ticket_count{0};
};

/**
 * @brief SLA (Service Level Agreement) definition
 */
struct SLADefinition {
    std::string sla_id;
    std::string name;
    std::string description;
    TicketPriority priority;

    // Time targets
    double initial_response_time_hours;
    double resolution_time_hours;
    double business_hours_only{false};

    // Availability requirements
    double uptime_percentage{99.9};
    std::vector<std::string> maintenance_windows;

    // Penalties
    std::map<std::string, double> breach_penalties; // penalty_type -> amount
    std::string credit_policy;

    // Coverage
    std::vector<std::string> supported_departments;
    std::chrono::system_clock::time_point valid_from;
    std::chrono::system_clock::time_point valid_until;

    SLADefinition() : priority(TicketPriority::MEDIUM), business_hours_only(false) {}
};

/**
 * @brief Support system configuration
 */
struct SupportSystemConfig {
    // Ticket management
    int max_open_tickets_per_customer{10};
    int max_attachment_size_mb{10};
    std::vector<std::string> allowed_attachment_types;

    // SLA settings
    std::map<TicketPriority, double> response_time_targets;
    std::map<TicketPriority, double> resolution_time_targets;

    // Agent settings
    int max_tickets_per_agent{15};
    double agent_utilization_threshold{0.8}; // 80%

    // Knowledge base settings
    bool enable_ai_suggestions{true};
    double suggestion_confidence_threshold{0.7};

    // Maintenance settings
    std::chrono::hours maintenance_retry_interval{1};
    int max_maintenance_retries{3};

    // Notification settings
    bool enable_email_notifications{true};
    bool enable_sms_notifications{false};
    bool enable_push_notifications{true};

    // Storage settings
    std::string ticket_storage_path = "./data/support/tickets";
    std::string knowledge_base_path = "./data/support/knowledge_base";
    std::string maintenance_logs_path = "./data/support/maintenance";

    // Integration settings
    std::string email_smtp_server;
    int email_smtp_port{587};
    std::string email_username;
    std::string email_password;

    SupportSystemConfig() {
        // Default response time targets (hours)
        response_time_targets[TicketPriority::LOW] = 24.0;
        response_time_targets[TicketPriority::MEDIUM] = 8.0;
        response_time_targets[TicketPriority::HIGH] = 4.0;
        response_time_targets[TicketPriority::URGENT] = 2.0;
        response_time_targets[TicketPriority::CRITICAL] = 0.5;

        // Default resolution time targets (hours)
        resolution_time_targets[TicketPriority::LOW] = 72.0;
        resolution_time_targets[TicketPriority::MEDIUM] = 24.0;
        resolution_time_targets[TicketPriority::HIGH] = 12.0;
        resolution_time_targets[TicketPriority::URGENT] = 6.0;
        resolution_time_targets[TicketPriority::CRITICAL] = 2.0;

        // Default allowed attachment types
        allowed_attachment_types = {".txt", ".pdf", ".jpg", ".png", ".gif", ".zip", ".log"};
    }
};

/**
 * @brief Comprehensive support and maintenance system
 *
 * This system provides:
 * - Ticket management with SLA tracking
 * - Automated maintenance scheduling and execution
 * - Knowledge base management with AI-powered suggestions
 * - Agent assignment and performance tracking
 * - Customer satisfaction monitoring
 * - Integration with monitoring systems
 */
class SupportSystem {
public:
    SupportSystem(const SupportSystemConfig& config = SupportSystemConfig());
    ~SupportSystem();

    // System initialization
    bool initialize();
    bool shutdown();
    bool is_initialized() const;

    // Ticket management
    std::string create_ticket(const std::string& customer_id,
                            const std::string& deployment_id,
                            const std::string& title,
                            const std::string& description,
                            TicketCategory category,
                            TicketPriority priority = TicketPriority::MEDIUM);

    bool update_ticket(const std::string& ticket_id,
                       const std::string& title,
                       const std::string& description,
                       TicketPriority priority);

    bool add_ticket_message(const std::string& ticket_id,
                           const std::string& author,
                           const std::string& content,
                           bool is_internal = false);

    bool assign_ticket(const std::string& ticket_id, const std::string& agent_id);
    bool escalate_ticket(const std::string& ticket_id);
    bool resolve_ticket(const std::string& ticket_id, const std::string& resolution_summary);
    bool close_ticket(const std::string& ticket_id);

    // Ticket queries
    SupportTicket get_ticket(const std::string& ticket_id) const;
    std::vector<SupportTicket> get_tickets_by_customer(const std::string& customer_id) const;
    std::vector<SupportTicket> get_tickets_by_agent(const std::string& agent_id) const;
    std::vector<SupportTicket> get_tickets_by_status(TicketStatus status) const;
    std::vector<SupportTicket> get_tickets_by_priority(TicketPriority priority) const;

    // Agent management
    bool add_agent(const SupportAgent& agent);
    bool update_agent(const std::string& agent_id, const SupportAgent& updated_agent);
    bool remove_agent(const std::string& agent_id);
    std::vector<SupportAgent> get_agents() const;
    SupportAgent get_agent(const std::string& agent_id) const;

    // Maintenance management
    std::string schedule_maintenance(const std::string& task_name,
                                   MaintenanceTaskType task_type,
                                   const std::string& description,
                                   const std::string& schedule_expression);

    bool execute_maintenance(const std::string& task_id);
    bool cancel_maintenance(const std::string& task_id);
    std::vector<MaintenanceTask> get_scheduled_maintenance() const;
    std::vector<MaintenanceTask> get_maintenance_history() const;

    // Knowledge base management
    std::string create_knowledge_article(const std::string& title,
                                       const std::string& content,
                                       KnowledgeBaseType type,
                                       const std::vector<std::string>& categories = {});

    bool update_knowledge_article(const std::string& article_id,
                                 const std::string& title,
                                 const std::string& content);

    bool delete_knowledge_article(const std::string& article_id);
    std::vector<KnowledgeBaseArticle> search_knowledge_base(const std::string& query) const;
    std::vector<KnowledgeBaseArticle> get_articles_by_category(const std::string& category) const;
    bool rate_article_helpfulness(const std::string& article_id, bool is_helpful);

    // SLA management
    bool define_sla(const SLADefinition& sla);
    bool update_sla(const std::string& sla_id, const SLADefinition& sla);
    std::vector<SLADefinition> get_active_slas() const;
    bool check_sla_compliance(const std::string& ticket_id) const;
    std::map<std::string, double> get_sla_compliance_report() const;

    // Analytics and reporting
    std::string generate_ticket_report(const std::chrono::system_clock::time_point& start_time,
                                      const std::chrono::system_clock::time_point& end_time) const;

    std::string generate_agent_performance_report(const std::string& agent_id) const;
    std::string generate_customer_satisfaction_report(const std::string& customer_id) const;
    std::string generate_maintenance_report() const;

    // AI-powered features
    std::vector<KnowledgeBaseArticle> suggest_solutions(const std::string& ticket_description) const;
    std::string suggest_ticket_category(const std::string& description) const;
    TicketPriority suggest_ticket_priority(const std::string& description) const;
    std::string suggest_agent_assignment(const std::string& ticket_id) const;

    // Configuration management
    void update_configuration(const SupportSystemConfig& config);
    SupportSystemConfig get_configuration() const;

    // Callbacks
    void set_ticket_callback(std::function<void(const SupportTicket&)> callback);
    void set_maintenance_callback(std::function<void(const MaintenanceTask&)> callback);

    // Integration with monitoring system
    void integrate_with_monitoring(std::shared_ptr<monitoring::ProductionMonitoringSystem> monitoring_system);

private:
    SupportSystemConfig config_;
    mutable std::mutex config_mutex_;
    mutable std::mutex tickets_mutex_;
    mutable std::mutex agents_mutex_;
    mutable std::mutex maintenance_mutex_;
    mutable std::mutex knowledge_base_mutex_;

    std::atomic<bool> initialized_{false};
    std::atomic<bool> running_{false};

    // Core data
    std::unordered_map<std::string, SupportTicket> tickets_;
    std::unordered_map<std::string, SupportAgent> agents_;
    std::unordered_map<std::string, MaintenanceTask> maintenance_tasks_;
    std::unordered_map<std::string, KnowledgeBaseArticle> knowledge_base_;
    std::unordered_map<std::string, SLADefinition> slas_;

    // Background threads
    std::thread ticket_assignment_thread_;
    std::thread sla_monitoring_thread_;
    std::thread maintenance_scheduler_thread_;
    std::thread analytics_thread_;

    // Monitoring integration
    std::shared_ptr<monitoring::ProductionMonitoringSystem> monitoring_system_;

    // Callbacks
    std::function<void(const SupportTicket&)> ticket_callback_;
    std::function<void(const MaintenanceTask&)> maintenance_callback_;

    // Worker methods
    void ticket_assignment_worker();
    void sla_monitoring_worker();
    void maintenance_scheduler_worker();
    void analytics_worker();

    // Ticket processing
    void assign_tickets_automatically();
    void monitor_sla_compliance();
    void escalate_overdue_tickets();
    void send_sla_breach_notifications(const SupportTicket& ticket);

    // Maintenance processing
    void schedule_maintenance_tasks();
    void execute_due_maintenance();
    void retry_failed_maintenance();

    // AI and suggestions
    std::vector<KnowledgeBaseArticle> find_similar_articles(const std::string& query) const;
    double calculate_similarity(const std::string& text1, const std::string& text2) const;
    std::string extract_keywords(const std::string& text) const;

    // Agent assignment logic
    std::string find_best_agent_for_ticket(const SupportTicket& ticket) const;
    double calculate_agent_suitability(const SupportAgent& agent, const SupportTicket& ticket) const;
    bool is_agent_available(const SupportAgent& agent) const;

    // SLA management
    bool is_sla_breached(const SupportTicket& ticket) const;
    double calculate_sla_compliance_score(const std::string& sla_id) const;

    // Notification methods
    void send_ticket_notification(const SupportTicket& ticket, const std::string& message);
    void send_maintenance_notification(const MaintenanceTask& task, const std::string& message);
    void send_sla_notification(const std::string& sla_id, const std::string& message);

    // Data persistence
    void save_tickets_to_disk();
    void load_tickets_from_disk();
    void save_agents_to_disk();
    void load_agents_from_disk();
    void save_knowledge_base_to_disk();
    void load_knowledge_base_from_disk();

    // Utility methods
    std::string generate_ticket_id() const;
    std::string generate_agent_id() const;
    std::string generate_task_id() const;
    std::string generate_article_id() const;
    std::string generate_sla_id() const;

    std::string priority_to_string(TicketPriority priority) const;
    std::string status_to_string(TicketStatus status) const;
    std::string category_to_string(TicketCategory category) const;
    std::string maintenance_type_to_string(MaintenanceTaskType type) const;

    // Validation
    bool validate_ticket(const SupportTicket& ticket) const;
    bool validate_agent(const SupportAgent& agent) const;
    bool validate_maintenance_task(const MaintenanceTask& task) const;

    // Time utilities
    std::chrono::system_clock::time_point parse_schedule_expression(const std::string& expression) const;
    bool is_business_hours(const std::chrono::system_clock::time_point& time) const;
};

// Factory function
std::unique_ptr<SupportSystem> create_support_system(
    const SupportSystemConfig& config = SupportSystemConfig());

// Convenience functions for common support operations
void create_technical_support_ticket(const std::string& customer_id,
                                    const std::string& deployment_id,
                                    const std::string& issue_description,
                                    std::shared_ptr<SupportSystem> support_system);

void schedule_security_updates(std::shared_ptr<SupportSystem> support_system);
void schedule_system_backups(std::shared_ptr<SupportSystem> support_system);
void monitor_customer_satisfaction(std::shared_ptr<SupportSystem> support_system);

} // namespace support
} // namespace deployment
} // namespace turbo_snail