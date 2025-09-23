/**
 * @file support_system.cpp
 * @brief Implementation of comprehensive support and maintenance system
 * @author TurboSnail Production Team
 * @date September 2025
 */

#include "support_system.hpp"
#include <iostream>
#include <algorithm>
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <regex>
#include <cmath>

using json = nlohmann::json;

namespace turbo_snail {
namespace deployment {
namespace support {

namespace {
    // Helper function to generate random ID
    std::string generate_random_id(const std::string& prefix) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);

        std::stringstream ss;
        ss << prefix;
        ss << std::hex;

        for (int i = 0; i < 8; ++i) {
            ss << dis(gen);
        }

        return ss.str();
    }

    // Helper function to get current timestamp as string
    std::string timestamp_to_string(const std::chrono::system_clock::time_point& tp) {
        auto time_t = std::chrono::system_clock::to_time_t(tp);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    // Helper function to calculate text similarity (simplified cosine similarity)
    double calculate_text_similarity(const std::string& text1, const std::string& text2) {
        // Simple word-based similarity calculation
        std::vector<std::string> words1, words2;

        // Split text into words
        std::istringstream iss1(text1), iss2(text2);
        std::string word;
        while (iss1 >> word) words1.push_back(word);
        while (iss2 >> word) words2.push_back(word);

        if (words1.empty() || words2.empty()) return 0.0;

        // Count word frequencies
        std::map<std::string, int> freq1, freq2;
        for (const auto& w : words1) freq1[w]++;
        for (const auto& w : words2) freq2[w]++;

        // Calculate dot product
        double dot_product = 0.0;
        for (const auto& [word, count] : freq1) {
            if (freq2.count(word)) {
                dot_product += count * freq2[word];
            }
        }

        // Calculate magnitudes
        double mag1 = 0.0, mag2 = 0.0;
        for (const auto& [word, count] : freq1) mag1 += count * count;
        for (const auto& [word, count] : freq2) mag2 += count * count;
        mag1 = std::sqrt(mag1);
        mag2 = std::sqrt(mag2);

        return (mag1 > 0 && mag2 > 0) ? dot_product / (mag1 * mag2) : 0.0;
    }
}

SupportSystem::SupportSystem(const SupportSystemConfig& config)
    : config_(config) {

    // Initialize logger
    spdlog::set_level(spdlog::level::info);
    spdlog::info("SupportSystem initialized");
}

SupportSystem::~SupportSystem() {
    shutdown();
}

bool SupportSystem::initialize() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (initialized_) {
        spdlog::warn("SupportSystem already initialized");
        return true;
    }

    try {
        // Validate configuration
        if (!validate_maintenance_task(MaintenanceTask())) {
            spdlog::error("Invalid support system configuration");
            return false;
        }

        // Ensure directories exist
        std::filesystem::create_directories(config_.ticket_storage_path);
        std::filesystem::create_directories(config_.knowledge_base_path);
        std::filesystem::create_directories(config_.maintenance_logs_path);

        // Load existing data
        load_tickets_from_disk();
        load_agents_from_disk();
        load_knowledge_base_from_disk();

        // Start background threads
        running_ = true;
        ticket_assignment_thread_ = std::thread(&SupportSystem::ticket_assignment_worker, this);
        sla_monitoring_thread_ = std::thread(&SupportSystem::sla_monitoring_worker, this);
        maintenance_scheduler_thread_ = std::thread(&SupportSystem::maintenance_scheduler_worker, this);
        analytics_thread_ = std::thread(&SupportSystem::analytics_worker, this);

        initialized_ = true;
        spdlog::info("SupportSystem initialized successfully");
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to initialize SupportSystem: {}", e.what());
        return false;
    }
}

bool SupportSystem::shutdown() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    if (!initialized_) {
        return true;
    }

    try {
        // Stop background threads
        running_ = false;

        if (ticket_assignment_thread_.joinable()) {
            ticket_assignment_thread_.join();
        }
        if (sla_monitoring_thread_.joinable()) {
            sla_monitoring_thread_.join();
        }
        if (maintenance_scheduler_thread_.joinable()) {
            maintenance_scheduler_thread_.join();
        }
        if (analytics_thread_.joinable()) {
            analytics_thread_.join();
        }

        // Save current state
        save_tickets_to_disk();
        save_agents_to_disk();
        save_knowledge_base_to_disk();

        initialized_ = false;
        spdlog::info("SupportSystem shutdown successfully");
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to shutdown SupportSystem: {}", e.what());
        return false;
    }
}

bool SupportSystem::is_initialized() const {
    return initialized_;
}

std::string SupportSystem::create_ticket(const std::string& customer_id,
                                        const std::string& deployment_id,
                                        const std::string& title,
                                        const std::string& description,
                                        TicketCategory category,
                                        TicketPriority priority) {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    try {
        SupportTicket ticket;
        ticket.ticket_id = generate_ticket_id();
        ticket.customer_id = customer_id;
        ticket.deployment_id = deployment_id;
        ticket.title = title;
        ticket.description = description;
        ticket.category = category;
        ticket.priority = priority;
        ticket.status = TicketStatus::OPEN;
        ticket.created_at = std::chrono::system_clock::now();
        ticket.updated_at = std::chrono::system_clock::now();

        // Set SLA targets based on priority
        ticket.sla_response_time_hours = config_.response_time_targets[priority];
        ticket.sla_resolution_time_hours = config_.resolution_time_targets[priority];
        ticket.due_date = ticket.created_at + std::chrono::hours(static_cast<int>(ticket.sla_resolution_time_hours));

        // Validate ticket
        if (!validate_ticket(ticket)) {
            spdlog::warn("Invalid ticket created: {}", ticket.ticket_id);
            return "";
        }

        tickets_[ticket.ticket_id] = ticket;

        // Trigger callback if set
        if (ticket_callback_) {
            ticket_callback_(ticket);
        }

        spdlog::info("Ticket created: {} - {}", ticket.ticket_id, ticket.title);
        return ticket.ticket_id;

    } catch (const std::exception& e) {
        spdlog::error("Failed to create ticket: {}", e.what());
        return "";
    }
}

bool SupportSystem::update_ticket(const std::string& ticket_id,
                                 const std::string& title,
                                 const std::string& description,
                                 TicketPriority priority) {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto it = tickets_.find(ticket_id);
    if (it == tickets_.end()) {
        return false;
    }

    it->second.title = title;
    it->second.description = description;
    it->second.priority = priority;
    it->second.updated_at = std::chrono::system_clock::now();

    // Update SLA targets if priority changed
    it->second.sla_response_time_hours = config_.response_time_targets[priority];
    it->second.sla_resolution_time_hours = config_.resolution_time_targets[priority];

    spdlog::info("Ticket updated: {}", ticket_id);
    return true;
}

bool SupportSystem::add_ticket_message(const std::string& ticket_id,
                                        const std::string& author,
                                        const std::string& content,
                                        bool is_internal) {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto it = tickets_.find(ticket_id);
    if (it == tickets_.end()) {
        return false;
    }

    SupportTicket::TicketMessage message;
    message.message_id = generate_random_id("msg_");
    message.author = author;
    message.content = content;
    message.timestamp = std::chrono::system_clock::now();
    message.is_internal = is_internal;

    it->second.messages.push_back(message);
    it->second.updated_at = std::chrono::system_clock::now();

    // If customer replied and ticket was waiting for customer, update status
    if (!is_internal && it->second.status == TicketStatus::WAITING_FOR_CUSTOMER) {
        it->second.status = TicketStatus::IN_PROGRESS;
    }

    spdlog::info("Message added to ticket: {}", ticket_id);
    return true;
}

bool SupportSystem::assign_ticket(const std::string& ticket_id, const std::string& agent_id) {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto ticket_it = tickets_.find(ticket_id);
    auto agent_it = agents_.find(agent_id);

    if (ticket_it == tickets_.end() || agent_it == agents_.end()) {
        return false;
    }

    if (!is_agent_available(agent_it->second)) {
        return false;
    }

    ticket_it->second.assigned_agent = agent_id;
    ticket_it->second.assigned_team = agent_it->second.team;
    ticket_it->second.status = TicketStatus::IN_PROGRESS;
    ticket_it->second.updated_at = std::chrono::system_clock::now();

    // Update agent metrics
    agent_it->second.tickets_assigned++;
    agent_it->second.current_ticket_count++;

    spdlog::info("Ticket {} assigned to agent {}", ticket_id, agent_id);
    return true;
}

bool SupportSystem::escalate_ticket(const std::string& ticket_id) {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto it = tickets_.find(ticket_id);
    if (it == tickets_.end()) {
        return false;
    }

    // Escalate priority if possible
    switch (it->second.priority) {
        case TicketPriority::LOW:
            it->second.priority = TicketPriority::MEDIUM;
            break;
        case TicketPriority::MEDIUM:
            it->second.priority = TicketPriority::HIGH;
            break;
        case TicketPriority::HIGH:
            it->second.priority = TicketPriority::URGENT;
            break;
        case TicketPriority::URGENT:
            it->second.priority = TicketPriority::CRITICAL;
            break;
        case TicketPriority::CRITICAL:
            // Already at maximum priority, notify management
            send_ticket_notification(it->second, "Ticket requires management attention - already at CRITICAL priority");
            break;
    }

    it->second.updated_at = std::chrono::system_clock::now();

    spdlog::warn("Ticket {} escalated to {}", ticket_id, priority_to_string(it->second.priority));
    return true;
}

bool SupportSystem::resolve_ticket(const std::string& ticket_id, const std::string& resolution_summary) {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto it = tickets_.find(ticket_id);
    if (it == tickets_.end()) {
        return false;
    }

    it->second.status = TicketStatus::RESOLVED;
    it->second.resolution_summary = resolution_summary;
    it->second.resolved_at = std::chrono::system_clock::now();
    it->second.updated_at = std::chrono::system_clock::now();

    // Update agent metrics
    auto agent_it = agents_.find(it->second.assigned_agent);
    if (agent_it != agents_.end()) {
        agent_it->second.tickets_resolved++;
        agent_it->second.current_ticket_count--;

        // Calculate average resolution time
        auto resolution_time = std::chrono::duration_cast<std::chrono::hours>(
            it->second.resolved_at - it->second.created_at).count();

        agent_it->second.average_resolution_time_hours =
            (agent_it->second.average_resolution_time_hours * (agent_it->second.tickets_resolved - 1) + resolution_time) /
            agent_it->second.tickets_resolved;
    }

    spdlog::info("Ticket {} resolved", ticket_id);
    return true;
}

bool SupportSystem::close_ticket(const std::string& ticket_id) {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto it = tickets_.find(ticket_id);
    if (it == tickets_.end()) {
        return false;
    }

    it->second.status = TicketStatus::CLOSED;
    it->second.updated_at = std::chrono::system_clock::now();

    spdlog::info("Ticket {} closed", ticket_id);
    return true;
}

SupportTicket SupportSystem::get_ticket(const std::string& ticket_id) const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto it = tickets_.find(ticket_id);
    if (it != tickets_.end()) {
        return it->second;
    }

    return SupportTicket();
}

std::vector<SupportTicket> SupportSystem::get_tickets_by_customer(const std::string& customer_id) const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    std::vector<SupportTicket> result;
    for (const auto& [ticket_id, ticket] : tickets_) {
        if (ticket.customer_id == customer_id) {
            result.push_back(ticket);
        }
    }

    return result;
}

std::vector<SupportTicket> SupportSystem::get_tickets_by_agent(const std::string& agent_id) const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    std::vector<SupportTicket> result;
    for (const auto& [ticket_id, ticket] : tickets_) {
        if (ticket.assigned_agent == agent_id) {
            result.push_back(ticket);
        }
    }

    return result;
}

std::vector<SupportTicket> SupportSystem::get_tickets_by_status(TicketStatus status) const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    std::vector<SupportTicket> result;
    for (const auto& [ticket_id, ticket] : tickets_) {
        if (ticket.status == status) {
            result.push_back(ticket);
        }
    }

    return result;
}

std::vector<SupportTicket> SupportSystem::get_tickets_by_priority(TicketPriority priority) const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    std::vector<SupportTicket> result;
    for (const auto& [ticket_id, ticket] : tickets_) {
        if (ticket.priority == priority) {
            result.push_back(ticket);
        }
    }

    return result;
}

bool SupportSystem::add_agent(const SupportAgent& agent) {
    std::lock_guard<std::mutex> lock(agents_mutex_);

    if (!validate_agent(agent)) {
        return false;
    }

    SupportAgent new_agent = agent;
    new_agent.agent_id = generate_agent_id();
    agents_[new_agent.agent_id] = new_agent;

    spdlog::info("Agent added: {}", new_agent.name);
    return true;
}

bool SupportSystem::update_agent(const std::string& agent_id, const SupportAgent& updated_agent) {
    std::lock_guard<std::mutex> lock(agents_mutex_);

    auto it = agents_.find(agent_id);
    if (it == agents_.end()) {
        return false;
    }

    it->second = updated_agent;
    it->second.agent_id = agent_id; // Preserve original ID

    spdlog::info("Agent updated: {}", agent_id);
    return true;
}

bool SupportSystem::remove_agent(const std::string& agent_id) {
    std::lock_guard<std::mutex> lock(agents_mutex_);

    auto it = agents_.find(agent_id);
    if (it == agents_.end()) {
        return false;
    }

    // Check if agent has open tickets
    auto agent_tickets = get_tickets_by_agent(agent_id);
    for (const auto& ticket : agent_tickets) {
        if (ticket.status != TicketStatus::RESOLVED && ticket.status != TicketStatus::CLOSED) {
            return false; // Cannot remove agent with open tickets
        }
    }

    agents_.erase(it);
    spdlog::info("Agent removed: {}", agent_id);
    return true;
}

std::vector<SupportAgent> SupportSystem::get_agents() const {
    std::lock_guard<std::mutex> lock(agents_mutex_);

    std::vector<SupportAgent> result;
    for (const auto& [agent_id, agent] : agents_) {
        result.push_back(agent);
    }

    return result;
}

SupportAgent SupportSystem::get_agent(const std::string& agent_id) const {
    std::lock_guard<std::mutex> lock(agents_mutex_);

    auto it = agents_.find(agent_id);
    if (it != agents_.end()) {
        return it->second;
    }

    return SupportAgent();
}

std::string SupportSystem::schedule_maintenance(const std::string& task_name,
                                              MaintenanceTaskType task_type,
                                              const std::string& description,
                                              const std::string& schedule_expression) {
    std::lock_guard<std::mutex> lock(maintenance_mutex_);

    MaintenanceTask task;
    task.task_id = generate_task_id();
    task.task_name = task_name;
    task.task_type = task_type;
    task.description = description;
    task.schedule_expression = schedule_expression;
    task.next_execution = parse_schedule_expression(schedule_expression);

    maintenance_tasks_[task.task_id] = task;

    spdlog::info("Maintenance task scheduled: {}", task_name);
    return task.task_id;
}

bool SupportSystem::execute_maintenance(const std::string& task_id) {
    std::lock_guard<std::mutex> lock(maintenance_mutex_);

    auto it = maintenance_tasks_.find(task_id);
    if (it == maintenance_tasks_.end()) {
        return false;
    }

    try {
        auto& task = it->second;
        task.last_execution = std::chrono::system_clock::now();

        MaintenanceTask::ExecutionResult result;
        result.execution_time = task.last_execution;
        result.success = true; // Simulate success

        // Simulate maintenance execution based on task type
        switch (task.task_type) {
            case MaintenanceTaskType::SYSTEM_BACKUP:
                result.output = "System backup completed successfully";
                result.duration_seconds = 300; // 5 minutes
                break;
            case MaintenanceTaskType::SECURITY_UPDATE:
                result.output = "Security updates applied successfully";
                result.duration_seconds = 600; // 10 minutes
                break;
            case MaintenanceTaskType::PERFORMANCE_OPTIMIZATION:
                result.output = "Performance optimization completed";
                result.duration_seconds = 900; // 15 minutes
                break;
            default:
                result.output = "Maintenance task completed";
                result.duration_seconds = 60;
        }

        task.execution_history.push_back(result);

        // Limit history size
        if (task.execution_history.size() > task.max_history_size) {
            task.execution_history.erase(task.execution_history.begin());
        }

        // Schedule next execution
        task.next_execution = parse_schedule_expression(task.schedule_expression);

        // Trigger callback if set
        if (maintenance_callback_) {
            maintenance_callback_(task);
        }

        spdlog::info("Maintenance task executed: {}", task.task_name);
        return true;

    } catch (const std::exception& e) {
        spdlog::error("Failed to execute maintenance task {}: {}", task_id, e.what());
        return false;
    }
}

bool SupportSystem::cancel_maintenance(const std::string& task_id) {
    std::lock_guard<std::mutex> lock(maintenance_mutex_);

    auto it = maintenance_tasks_.find(task_id);
    if (it != maintenance_tasks_.end()) {
        it->second.is_active = false;
        spdlog::info("Maintenance task cancelled: {}", task_id);
        return true;
    }

    return false;
}

std::vector<MaintenanceTask> SupportSystem::get_scheduled_maintenance() const {
    std::lock_guard<std::mutex> lock(maintenance_mutex_);

    std::vector<MaintenanceTask> result;
    for (const auto& [task_id, task] : maintenance_tasks_) {
        if (task.is_active) {
            result.push_back(task);
        }
    }

    return result;
}

std::vector<MaintenanceTask> SupportSystem::get_maintenance_history() const {
    std::lock_guard<std::mutex> lock(maintenance_mutex_);

    std::vector<MaintenanceTask> result;
    for (const auto& [task_id, task] : maintenance_tasks_) {
        if (!task.execution_history.empty()) {
            result.push_back(task);
        }
    }

    return result;
}

std::string SupportSystem::create_knowledge_article(const std::string& title,
                                                   const std::string& content,
                                                   KnowledgeBaseType type,
                                                   const std::vector<std::string>& categories) {
    std::lock_guard<std::mutex> lock(knowledge_base_mutex_);

    KnowledgeBaseArticle article;
    article.article_id = generate_article_id();
    article.title = title;
    article.content = content;
    article.type = type;
    article.categories = categories;
    article.created_at = std::chrono::system_clock::now();
    article.updated_at = std::chrono::system_clock::now();
    article.last_reviewed_at = std::chrono::system_clock::now();

    knowledge_base_[article.article_id] = article;

    spdlog::info("Knowledge base article created: {}", title);
    return article.article_id;
}

bool SupportSystem::update_knowledge_article(const std::string& article_id,
                                             const std::string& title,
                                             const std::string& content) {
    std::lock_guard<std::mutex> lock(knowledge_base_mutex_);

    auto it = knowledge_base_.find(article_id);
    if (it == knowledge_base_.end()) {
        return false;
    }

    it->second.title = title;
    it->second.content = content;
    it->second.updated_at = std::chrono::system_clock::now();
    it->second.version++;

    spdlog::info("Knowledge base article updated: {}", article_id);
    return true;
}

bool SupportSystem::delete_knowledge_article(const std::string& article_id) {
    std::lock_guard<std::mutex> lock(knowledge_base_mutex_);

    auto it = knowledge_base_.find(article_id);
    if (it != knowledge_base_.end()) {
        knowledge_base_.erase(it);
        spdlog::info("Knowledge base article deleted: {}", article_id);
        return true;
    }

    return false;
}

std::vector<KnowledgeBaseArticle> SupportSystem::search_knowledge_base(const std::string& query) const {
    std::lock_guard<std::mutex> lock(knowledge_base_mutex_);

    std::vector<KnowledgeBaseArticle> results;
    std::vector<std::pair<double, KnowledgeBaseArticle>> scored_results;

    for (const auto& [article_id, article] : knowledge_base_) {
        if (article.is_public) {
            double title_similarity = calculate_text_similarity(query, article.title);
            double content_similarity = calculate_text_similarity(query, article.content) * 0.5; // Weight content less

            double total_score = std::max(title_similarity, content_similarity);
            if (total_score > 0.1) { // Minimum threshold
                scored_results.emplace_back(total_score, article);
            }
        }
    }

    // Sort by score and return top results
    std::sort(scored_results.begin(), scored_results.end(),
              [](const auto& a, const auto& b) { return a.first > b.first; });

    for (const auto& [score, article] : scored_results) {
        results.push_back(article);
    }

    return results;
}

std::vector<KnowledgeBaseArticle> SupportSystem::get_articles_by_category(const std::string& category) const {
    std::lock_guard<std::mutex> lock(knowledge_base_mutex_);

    std::vector<KnowledgeBaseArticle> results;
    for (const auto& [article_id, article] : knowledge_base_) {
        if (article.is_public) {
            for (const auto& cat : article.categories) {
                if (cat == category) {
                    results.push_back(article);
                    break;
                }
            }
        }
    }

    return results;
}

bool SupportSystem::rate_article_helpfulness(const std::string& article_id, bool is_helpful) {
    std::lock_guard<std::mutex> lock(knowledge_base_mutex_);

    auto it = knowledge_base_.find(article_id);
    if (it == knowledge_base_.end()) {
        return false;
    }

    it->second.total_votes++;
    if (is_helpful) {
        it->second.helpfullness_votes++;
    }

    it->second.helpfullness_score = static_cast<double>(it->second.helpfullness_votes) / it->second.total_votes;

    spdlog::info("Article rated: {} - {} votes, {:.1f}% helpful",
                article_id, it->second.total_votes, it->second.helpfullness_score * 100);
    return true;
}

bool SupportSystem::define_sla(const SLADefinition& sla) {
    std::lock_guard<std::mutex> lock(tickets_mutex_); // SLAs affect ticket processing

    SLADefinition new_sla = sla;
    new_sla.sla_id = generate_sla_id();
    slas_[new_sla.sla_id] = new_sla;

    spdlog::info("SLA defined: {}", new_sla.name);
    return true;
}

bool SupportSystem::update_sla(const std::string& sla_id, const SLADefinition& sla) {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto it = slas_.find(sla_id);
    if (it != slas_.end()) {
        it->second = sla;
        it->second.sla_id = sla_id; // Preserve original ID
        spdlog::info("SLA updated: {}", sla_id);
        return true;
    }

    return false;
}

std::vector<SLADefinition> SupportSystem::get_active_slas() const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    std::vector<SLADefinition> result;
    auto now = std::chrono::system_clock::now();

    for (const auto& [sla_id, sla] : slas_) {
        if (now >= sla.valid_from && now <= sla.valid_until) {
            result.push_back(sla);
        }
    }

    return result;
}

bool SupportSystem::check_sla_compliance(const std::string& ticket_id) const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto it = tickets_.find(ticket_id);
    if (it == tickets_.end()) {
        return false;
    }

    return !is_sla_breached(it->second);
}

std::map<std::string, double> SupportSystem::get_sla_compliance_report() const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    std::map<std::string, double> compliance_scores;
    for (const auto& [sla_id, sla] : slas_) {
        compliance_scores[sla_id] = calculate_sla_compliance_score(sla_id);
    }

    return compliance_scores;
}

std::string SupportSystem::generate_ticket_report(const std::chrono::system_clock::time_point& start_time,
                                                 const std::chrono::system_clock::time_point& end_time) const {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    std::map<TicketStatus, int> status_counts;
    std::map<TicketPriority, int> priority_counts;
    std::map<std::string, int> agent_counts;
    int total_tickets = 0;
    double average_resolution_time = 0.0;
    int resolved_tickets = 0;

    for (const auto& [ticket_id, ticket] : tickets_) {
        if (ticket.created_at >= start_time && ticket.created_at <= end_time) {
            total_tickets++;
            status_counts[ticket.status]++;
            priority_counts[ticket.priority]++;

            if (!ticket.assigned_agent.empty()) {
                agent_counts[ticket.assigned_agent]++;
            }

            if (ticket.status == TicketStatus::RESOLVED || ticket.status == TicketStatus::CLOSED) {
                resolved_tickets++;
                auto resolution_time = std::chrono::duration_cast<std::chrono::hours>(
                    ticket.resolved_at - ticket.created_at).count();
                average_resolution_time += resolution_time;
            }
        }
    }

    if (resolved_tickets > 0) {
        average_resolution_time /= resolved_tickets;
    }

    std::stringstream ss;
    ss << "Ticket Report (" << timestamp_to_string(start_time) << " - " << timestamp_to_string(end_time) << ")\n";
    ss << "==========================================\n";
    ss << "Total Tickets: " << total_tickets << "\n";
    ss << "Resolved Tickets: " << resolved_tickets << " (" << (total_tickets > 0 ? (resolved_tickets * 100.0 / total_tickets) : 0.0) << "%)\n";
    ss << "Average Resolution Time: " << std::fixed << std::setprecision(1) << average_resolution_time << " hours\n\n";

    ss << "Status Breakdown:\n";
    for (const auto& [status, count] : status_counts) {
        ss << "  " << status_to_string(status) << ": " << count << "\n";
    }

    ss << "\nPriority Breakdown:\n";
    for (const auto& [priority, count] : priority_counts) {
        ss << "  " << priority_to_string(priority) << ": " << count << "\n";
    }

    ss << "\nTop Agents:\n";
    std::vector<std::pair<int, std::string>> agent_stats;
    for (const auto& [agent_id, count] : agent_counts) {
        agent_stats.emplace_back(count, agent_id);
    }
    std::sort(agent_stats.rbegin(), agent_stats.rend());

    for (size_t i = 0; i < std::min(agent_stats.size(), size_t(5)); ++i) {
        ss << "  " << agent_stats[i].second << ": " << agent_stats[i].first << " tickets\n";
    }

    return ss.str();
}

std::vector<KnowledgeBaseArticle> SupportSystem::suggest_solutions(const std::string& ticket_description) const {
    if (!config_.enable_ai_suggestions) {
        return {};
    }

    return search_knowledge_base(ticket_description);
}

std::string SupportSystem::suggest_ticket_category(const std::string& description) const {
    // Simple keyword-based category suggestion
    std::map<std::string, std::vector<std::string>> category_keywords = {
        {"billing", {"bill", "payment", "invoice", "cost", "price", "subscription"}},
        {"technical", {"error", "bug", "crash", "not working", "issue", "problem"}},
        {"feature", {"feature", "enhancement", "request", "add", "new", "improve"}},
        {"account", {"account", "login", "password", "profile", "user", "access"}},
        {"performance", {"slow", "performance", "speed", "lag", "response time", "timeout"}}
    };

    std::map<std::string, int> category_scores;
    for (const auto& [category, keywords] : category_keywords) {
        for (const auto& keyword : keywords) {
            if (description.find(keyword) != std::string::npos) {
                category_scores[category]++;
            }
        }
    }

    if (category_scores.empty()) {
        return "technical"; // Default category
    }

    return std::max_element(category_scores.begin(), category_scores.end(),
                           [](const auto& a, const auto& b) { return a.second < b.second; })->first;
}

TicketPriority SupportSystem::suggest_ticket_priority(const std::string& description) const {
    // Simple keyword-based priority suggestion
    std::vector<std::string> critical_keywords = {"emergency", "critical", "urgent", "down", "broken", "failure"};
    std::vector<std::string> high_keywords = {"problem", "issue", "error", "not working", "failed"};
    std::vector<std::string> medium_keywords = {"question", "help", "how to", "feature", "request"};
    std::vector<std::string> low_keywords = {"suggestion", "improvement", "enhancement", "feedback"};

    std::string lower_desc = description;
    std::transform(lower_desc.begin(), lower_desc.end(), lower_desc.begin(), ::tolower);

    for (const auto& keyword : critical_keywords) {
        if (lower_desc.find(keyword) != std::string::npos) {
            return TicketPriority::CRITICAL;
        }
    }

    for (const auto& keyword : high_keywords) {
        if (lower_desc.find(keyword) != std::string::npos) {
            return TicketPriority::HIGH;
        }
    }

    for (const auto& keyword : medium_keywords) {
        if (lower_desc.find(keyword) != std::string::npos) {
            return TicketPriority::MEDIUM;
        }
    }

    for (const auto& keyword : low_keywords) {
        if (lower_desc.find(keyword) != std::string::npos) {
            return TicketPriority::LOW;
        }
    }

    return TicketPriority::MEDIUM; // Default priority
}

std::string SupportSystem::suggest_agent_assignment(const std::string& ticket_id) const {
    auto ticket = get_ticket(ticket_id);
    if (ticket.ticket_id.empty()) {
        return "";
    }

    return find_best_agent_for_ticket(ticket);
}

void SupportSystem::update_configuration(const SupportSystemConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;
    spdlog::info("Support system configuration updated");
}

SupportSystemConfig SupportSystem::get_configuration() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_;
}

void SupportSystem::set_ticket_callback(std::function<void(const SupportTicket&)> callback) {
    ticket_callback_ = callback;
}

void SupportSystem::set_maintenance_callback(std::function<void(const MaintenanceTask&)> callback) {
    maintenance_callback_ = callback;
}

void SupportSystem::integrate_with_monitoring(std::shared_ptr<monitoring::ProductionMonitoringSystem> monitoring_system) {
    monitoring_system_ = monitoring_system;
    spdlog::info("Support system integrated with monitoring system");
}

// Private implementation methods

void SupportSystem::ticket_assignment_worker() {
    while (running_) {
        try {
            assign_tickets_automatically();
            std::this_thread::sleep_for(std::chrono::minutes(1));
        } catch (const std::exception& e) {
            spdlog::error("Ticket assignment worker error: {}", e.what());
        }
    }
}

void SupportSystem::sla_monitoring_worker() {
    while (running_) {
        try {
            monitor_sla_compliance();
            escalate_overdue_tickets();
            std::this_thread::sleep_for(std::chrono::minutes(5));
        } catch (const std::exception& e) {
            spdlog::error("SLA monitoring worker error: {}", e.what());
        }
    }
}

void SupportSystem::maintenance_scheduler_worker() {
    while (running_) {
        try {
            schedule_maintenance_tasks();
            execute_due_maintenance();
            retry_failed_maintenance();
            std::this_thread::sleep_for(std::chrono::minutes(10));
        } catch (const std::exception& e) {
            spdlog::error("Maintenance scheduler worker error: {}", e.what());
        }
    }
}

void SupportSystem::analytics_worker() {
    while (running_) {
        try {
            // Generate analytics reports
            auto now = std::chrono::system_clock::now();
            auto start_time = now - std::chrono::hours(24);
            auto report = generate_ticket_report(start_time, now);

            spdlog::debug("Analytics report generated");
            std::this_thread::sleep_for(std::chrono::hours(1));
        } catch (const std::exception& e) {
            spdlog::error("Analytics worker error: {}", e.what());
        }
    }
}

void SupportSystem::assign_tickets_automatically() {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto now = std::chrono::system_clock::now();
    for (auto& [ticket_id, ticket] : tickets_) {
        if (ticket.status == TicketStatus::OPEN && ticket.assigned_agent.empty()) {
            // Check if response time SLA is approaching
            auto response_deadline = ticket.created_at + std::chrono::hours(static_cast<int>(ticket.sla_response_time_hours * 0.5)); // 50% of SLA
            if (now >= response_deadline) {
                std::string best_agent = find_best_agent_for_ticket(ticket);
                if (!best_agent.empty()) {
                    assign_ticket(ticket_id, best_agent);
                }
            }
        }
    }
}

void SupportSystem::monitor_sla_compliance() {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto now = std::chrono::system_clock::now();
    for (auto& [ticket_id, ticket] : tickets_) {
        if (ticket.status != TicketStatus::RESOLVED && ticket.status != TicketStatus::CLOSED) {
            bool was_breached = ticket.sla_breached;
            ticket.sla_breached = is_sla_breached(ticket);

            if (ticket.sla_breached && !was_breached) {
                send_sla_breach_notifications(ticket);
            }
        }
    }
}

void SupportSystem::escalate_overdue_tickets() {
    std::lock_guard<std::mutex> lock(tickets_mutex_);

    auto now = std::chrono::system_clock::now();
    for (auto& [ticket_id, ticket] : tickets_) {
        if (ticket.status != TicketStatus::RESOLVED && ticket.status != TicketStatus::CLOSED) {
            auto overdue_time = ticket.created_at + std::chrono::hours(static_cast<int>(ticket.sla_resolution_time_hours));
            if (now > overdue_time) {
                escalate_ticket(ticket_id);
            }
        }
    }
}

void SupportSystem::send_sla_breach_notifications(const SupportTicket& ticket) {
    send_ticket_notification(ticket, "SLA BREACH: " + ticket.title);
    spdlog::warn("SLA breach detected for ticket: {}", ticket.ticket_id);
}

void SupportSystem::schedule_maintenance_tasks() {
    // This would parse cron-like expressions and schedule tasks
    // For now, we'll just check for immediate execution
}

void SupportSystem::execute_due_maintenance() {
    std::lock_guard<std::mutex> lock(maintenance_mutex_);

    auto now = std::chrono::system_clock::now();
    for (auto& [task_id, task] : maintenance_tasks_) {
        if (task.is_active && now >= task.next_execution) {
            execute_maintenance(task_id);
        }
    }
}

void SupportSystem::retry_failed_maintenance() {
    std::lock_guard<std::mutex> lock(maintenance_mutex_);

    auto now = std::chrono::system_clock::now();
    for (auto& [task_id, task] : maintenance_tasks_) {
        if (!task.execution_history.empty()) {
            auto& last_result = task.execution_history.back();
            if (!last_result.success &&
                (now - last_result.execution_time) >= config_.maintenance_retry_interval) {
                execute_maintenance(task_id);
            }
        }
    }
}

std::vector<KnowledgeBaseArticle> SupportSystem::find_similar_articles(const std::string& query) const {
    return search_knowledge_base(query);
}

double SupportSystem::calculate_agent_suitability(const SupportAgent& agent, const SupportTicket& ticket) const {
    double score = 0.0;

    // Check if agent supports the ticket category
    bool supports_category = false;
    for (const auto& category : agent.supported_categories) {
        if (category == ticket.category) {
            supports_category = true;
            score += 30.0; // Significant boost for category match
            break;
        }
    }

    if (!supports_category) {
        return 0.0; // Don't assign agents who don't support the category
    }

    // Check availability
    if (!is_agent_available(agent)) {
        score -= 20.0;
    }

    // Check current workload
    double utilization = static_cast<double>(agent.current_ticket_count) / agent.max_concurrent_tickets;
    if (utilization > config_.agent_utilization_threshold) {
        score -= 15.0;
    }

    // Check specialization match
    std::string ticket_text = ticket.title + " " + ticket.description;
    for (const auto& [skill, level] : agent.skill_levels) {
        if (ticket_text.find(skill) != std::string::npos) {
            score += level * 2.0; // Boost based on skill level
        }
    }

    // Customer satisfaction bonus
    score += agent.customer_satisfaction_score * 5.0;

    // SLA compliance bonus
    score += agent.sla_compliance_percent * 0.1;

    return std::max(0.0, score);
}

bool SupportSystem::is_agent_available(const SupportAgent& agent) const {
    if (!agent.is_active || !agent.is_available) {
        return false;
    }

    // Check working hours
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = std::localtime(&time_t);

    auto current_hour = std::chrono::hours(tm->tm_hour);
    return current_hour >= agent.working_hours_start && current_hour < agent.working_hours_end;
}

std::string SupportSystem::find_best_agent_for_ticket(const SupportTicket& ticket) const {
    std::vector<std::pair<double, std::string>> agent_scores;

    for (const auto& [agent_id, agent] : agents_) {
        double score = calculate_agent_suitability(agent, ticket);
        if (score > 0.0) {
            agent_scores.emplace_back(score, agent_id);
        }
    }

    if (agent_scores.empty()) {
        return "";
    }

    // Return the agent with the highest score
    return std::max_element(agent_scores.begin(), agent_scores.end())->second;
}

bool SupportSystem::is_sla_breached(const SupportTicket& ticket) const {
    auto now = std::chrono::system_clock::now();

    // Check response time SLA
    auto response_deadline = ticket.created_at + std::chrono::hours(static_cast<int>(ticket.sla_response_time_hours));
    if (ticket.assigned_agent.empty() && now > response_deadline) {
        return true;
    }

    // Check resolution time SLA
    auto resolution_deadline = ticket.created_at + std::chrono::hours(static_cast<int>(ticket.sla_resolution_time_hours));
    if (ticket.status != TicketStatus::RESOLVED && ticket.status != TicketStatus::CLOSED && now > resolution_deadline) {
        return true;
    }

    return false;
}

double SupportSystem::calculate_sla_compliance_score(const std::string& sla_id) const {
    // Calculate SLA compliance score based on ticket performance
    auto it = slas_.find(sla_id);
    if (it == slas_.end()) {
        return 0.0;
    }

    int total_tickets = 0;
    int compliant_tickets = 0;

    for (const auto& [ticket_id, ticket] : tickets_) {
        if (ticket.priority == it->second.priority) {
            total_tickets++;
            if (!is_sla_breached(ticket)) {
                compliant_tickets++;
            }
        }
    }

    return total_tickets > 0 ? (static_cast<double>(compliant_tickets) / total_tickets) * 100.0 : 100.0;
}

void SupportSystem::send_ticket_notification(const SupportTicket& ticket, const std::string& message) {
    // Implementation would send email, SMS, or push notification
    spdlog::info("Ticket notification: {} - {}", ticket.ticket_id, message);
}

void SupportSystem::send_maintenance_notification(const MaintenanceTask& task, const std::string& message) {
    // Implementation would send email or system notification
    spdlog::info("Maintenance notification: {} - {}", task.task_id, message);
}

void SupportSystem::send_sla_notification(const std::string& sla_id, const std::string& message) {
    // Implementation would send SLA-specific notifications
    spdlog::info("SLA notification: {} - {}", sla_id, message);
}

void SupportSystem::save_tickets_to_disk() {
    try {
        std::filesystem::path tickets_path = config_.ticket_storage_path;
        tickets_path /= "tickets.json";

        json tickets_data;
        auto& tickets_array = tickets_data["tickets"];

        std::lock_guard<std::mutex> lock(tickets_mutex_);
        for (const auto& [ticket_id, ticket] : tickets_) {
            json ticket_json;
            ticket_json["ticket_id"] = ticket.ticket_id;
            ticket_json["customer_id"] = ticket.customer_id;
            ticket_json["deployment_id"] = ticket.deployment_id;
            ticket_json["title"] = ticket.title;
            ticket_json["description"] = ticket.description;
            ticket_json["category"] = static_cast<int>(ticket.category);
            ticket_json["priority"] = static_cast<int>(ticket.priority);
            ticket_json["status"] = static_cast<int>(ticket.status);
            ticket_json["assigned_agent"] = ticket.assigned_agent;
            ticket_json["sla_breached"] = ticket.sla_breached;

            tickets_array.push_back(ticket_json);
        }

        std::ofstream tickets_file(tickets_path);
        tickets_file << tickets_data.dump(4);
        tickets_file.close();

    } catch (const std::exception& e) {
        spdlog::error("Failed to save tickets to disk: {}", e.what());
    }
}

void SupportSystem::load_tickets_from_disk() {
    try {
        std::filesystem::path tickets_path = config_.ticket_storage_path;
        tickets_path /= "tickets.json";

        if (!std::filesystem::exists(tickets_path)) {
            return;
        }

        std::ifstream tickets_file(tickets_path);
        json tickets_data = json::parse(tickets_file);
        tickets_file.close();

        std::lock_guard<std::mutex> lock(tickets_mutex_);
        tickets_.clear();

        for (const auto& ticket_json : tickets_data["tickets"]) {
            SupportTicket ticket;
            ticket.ticket_id = ticket_json["ticket_id"];
            ticket.customer_id = ticket_json["customer_id"];
            ticket.deployment_id = ticket_json["deployment_id"];
            ticket.title = ticket_json["title"];
            ticket.description = ticket_json["description"];
            ticket.category = static_cast<TicketCategory>(ticket_json["category"]);
            ticket.priority = static_cast<TicketPriority>(ticket_json["priority"]);
            ticket.status = static_cast<TicketStatus>(ticket_json["status"]);
            ticket.assigned_agent = ticket_json["assigned_agent"];
            ticket.sla_breached = ticket_json["sla_breached"];

            tickets_[ticket.ticket_id] = ticket;
        }

    } catch (const std::exception& e) {
        spdlog::error("Failed to load tickets from disk: {}", e.what());
    }
}

void SupportSystem::save_agents_to_disk() {
    try {
        std::filesystem::path agents_path = config_.ticket_storage_path;
        agents_path /= "agents.json";

        json agents_data;
        auto& agents_array = agents_data["agents"];

        std::lock_guard<std::mutex> lock(agents_mutex_);
        for (const auto& [agent_id, agent] : agents_) {
            json agent_json;
            agent_json["agent_id"] = agent.agent_id;
            agent_json["name"] = agent.name;
            agent_json["email"] = agent.email;
            agent_json["team"] = agent.team;
            agent_json["tickets_assigned"] = agent.tickets_assigned;
            agent_json["tickets_resolved"] = agent.tickets_resolved;
            agent_json["customer_satisfaction_score"] = agent.customer_satisfaction_score;

            agents_array.push_back(agent_json);
        }

        std::ofstream agents_file(agents_path);
        agents_file << agents_data.dump(4);
        agents_file.close();

    } catch (const std::exception& e) {
        spdlog::error("Failed to save agents to disk: {}", e.what());
    }
}

void SupportSystem::load_agents_from_disk() {
    try {
        std::filesystem::path agents_path = config_.ticket_storage_path;
        agents_path /= "agents.json";

        if (!std::filesystem::exists(agents_path)) {
            return;
        }

        std::ifstream agents_file(agents_path);
        json agents_data = json::parse(agents_file);
        agents_file.close();

        std::lock_guard<std::mutex> lock(agents_mutex_);
        agents_.clear();

        for (const auto& agent_json : agents_data["agents"]) {
            SupportAgent agent;
            agent.agent_id = agent_json["agent_id"];
            agent.name = agent_json["name"];
            agent.email = agent_json["email"];
            agent.team = agent_json["team"];
            agent.tickets_assigned = agent_json["tickets_assigned"];
            agent.tickets_resolved = agent_json["tickets_resolved"];
            agent.customer_satisfaction_score = agent_json["customer_satisfaction_score"];

            agents_[agent.agent_id] = agent;
        }

    } catch (const std::exception& e) {
        spdlog::error("Failed to load agents from disk: {}", e.what());
    }
}

void SupportSystem::save_knowledge_base_to_disk() {
    try {
        std::filesystem::path kb_path = config_.knowledge_base_path;
        kb_path /= "knowledge_base.json";

        json kb_data;
        auto& articles_array = kb_data["articles"];

        std::lock_guard<std::mutex> lock(knowledge_base_mutex_);
        for (const auto& [article_id, article] : knowledge_base_) {
            json article_json;
            article_json["article_id"] = article.article_id;
            article_json["title"] = article.title;
            article_json["content"] = article.content;
            article_json["type"] = static_cast<int>(article.type);
            article_json["view_count"] = article.view_count;
            article_json["helpfullness_score"] = article.helpfullness_score;

            articles_array.push_back(article_json);
        }

        std::ofstream kb_file(kb_path);
        kb_file << kb_data.dump(4);
        kb_file.close();

    } catch (const std::exception& e) {
        spdlog::error("Failed to save knowledge base to disk: {}", e.what());
    }
}

void SupportSystem::load_knowledge_base_from_disk() {
    try {
        std::filesystem::path kb_path = config_.knowledge_base_path;
        kb_path /= "knowledge_base.json";

        if (!std::filesystem::exists(kb_path)) {
            return;
        }

        std::ifstream kb_file(kb_path);
        json kb_data = json::parse(kb_file);
        kb_file.close();

        std::lock_guard<std::mutex> lock(knowledge_base_mutex_);
        knowledge_base_.clear();

        for (const auto& article_json : kb_data["articles"]) {
            KnowledgeBaseArticle article;
            article.article_id = article_json["article_id"];
            article.title = article_json["title"];
            article.content = article_json["content"];
            article.type = static_cast<KnowledgeBaseType>(article_json["type"]);
            article.view_count = article_json["view_count"];
            article.helpfullness_score = article_json["helpfullness_score"];

            knowledge_base_[article.article_id] = article;
        }

    } catch (const std::exception& e) {
        spdlog::error("Failed to load knowledge base from disk: {}", e.what());
    }
}

std::string SupportSystem::generate_ticket_id() const {
    return generate_random_id("TICKET-");
}

std::string SupportSystem::generate_agent_id() const {
    return generate_random_id("AGENT-");
}

std::string SupportSystem::generate_task_id() const {
    return generate_random_id("TASK-");
}

std::string SupportSystem::generate_article_id() const {
    return generate_random_id("KB-");
}

std::string SupportSystem::generate_sla_id() const {
    return generate_random_id("SLA-");
}

std::string SupportSystem::priority_to_string(TicketPriority priority) const {
    switch (priority) {
        case TicketPriority::LOW: return "LOW";
        case TicketPriority::MEDIUM: return "MEDIUM";
        case TicketPriority::HIGH: return "HIGH";
        case TicketPriority::URGENT: return "URGENT";
        case TicketPriority::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

std::string SupportSystem::status_to_string(TicketStatus status) const {
    switch (status) {
        case TicketStatus::OPEN: return "OPEN";
        case TicketStatus::IN_PROGRESS: return "IN_PROGRESS";
        case TicketStatus::WAITING_FOR_CUSTOMER: return "WAITING_FOR_CUSTOMER";
        case TicketStatus::WAITING_FOR_THIRD_PARTY: return "WAITING_FOR_THIRD_PARTY";
        case TicketStatus::RESOLVED: return "RESOLVED";
        case TicketStatus::CLOSED: return "CLOSED";
        case TicketStatus::CANCELLED: return "CANCELLED";
        default: return "UNKNOWN";
    }
}

std::string SupportSystem::category_to_string(TicketCategory category) const {
    switch (category) {
        case TicketCategory::TECHNICAL_SUPPORT: return "TECHNICAL_SUPPORT";
        case TicketCategory::BILLING: return "BILLING";
        case TicketCategory::ACCOUNT_MANAGEMENT: return "ACCOUNT_MANAGEMENT";
        case TicketCategory::FEATURE_REQUEST: return "FEATURE_REQUEST";
        case TicketCategory::BUG_REPORT: return "BUG_REPORT";
        case TicketCategory::PERFORMANCE_ISSUE: return "PERFORMANCE_ISSUE";
        case TicketCategory::SECURITY_CONCERN: return "SECURITY_CONCERN";
        case TicketCategory::DEPLOYMENT_ISSUE: return "DEPLOYMENT_ISSUE";
        case TicketCategory::INTEGRATION_ISSUE: return "INTEGRATION_ISSUE";
        case TicketCategory::TRAINING: return "TRAINING";
        case TicketCategory::GENERAL_INQUIRY: return "GENERAL_INQUIRY";
        default: return "UNKNOWN";
    }
}

std::string SupportSystem::maintenance_type_to_string(MaintenanceTaskType type) const {
    switch (type) {
        case MaintenanceTaskType::SYSTEM_BACKUP: return "SYSTEM_BACKUP";
        case MaintenanceTaskType::SECURITY_UPDATE: return "SECURITY_UPDATE";
        case MaintenanceTaskType::PERFORMANCE_OPTIMIZATION: return "PERFORMANCE_OPTIMIZATION";
        case MaintenanceTaskType::DATABASE_MAINTENANCE: return "DATABASE_MAINTENANCE";
        case MaintenanceTaskType::LOG_ROTATION: return "LOG_ROTATION";
        case MaintenanceTaskType::CERTIFICATE_RENEWAL: return "CERTIFICATE_RENEWAL";
        case MaintenanceTaskType::INFRASTRUCTURE_UPDATE: return "INFRASTRUCTURE_UPDATE";
        case MaintenanceTaskType::MONITORING_SYSTEM_MAINTENANCE: return "MONITORING_SYSTEM_MAINTENANCE";
        case MaintenanceTaskType::BACKUP_VALIDATION: return "BACKUP_VALIDATION";
        case MaintenanceTaskType::CAPACITY_PLANNING: return "CAPACITY_PLANNING";
        default: return "UNKNOWN";
    }
}

bool SupportSystem::validate_ticket(const SupportTicket& ticket) const {
    return !ticket.ticket_id.empty() && !ticket.customer_id.empty() &&
           !ticket.title.empty() && !ticket.description.empty();
}

bool SupportSystem::validate_agent(const SupportAgent& agent) const {
    return !agent.agent_id.empty() && !agent.name.empty() && !agent.email.empty();
}

bool SupportSystem::validate_maintenance_task(const MaintenanceTask& task) const {
    return !task.task_id.empty() && !task.task_name.empty() && !task.description.empty();
}

std::chrono::system_clock::time_point SupportSystem::parse_schedule_expression(const std::string& expression) const {
    // Simple implementation - just add 24 hours for now
    // In a real implementation, this would parse cron-like expressions
    return std::chrono::system_clock::now() + std::chrono::hours(24);
}

bool SupportSystem::is_business_hours(const std::chrono::system_clock::time_point& time) const {
    auto time_t = std::chrono::system_clock::to_time_t(time);
    auto tm = std::localtime(&time_t);

    // Simple business hours: 9 AM to 5 PM, Monday to Friday
    return tm->tm_hour >= 9 && tm->tm_hour < 17 && tm->tm_wday >= 1 && tm->tm_wday <= 5;
}

// Factory function implementation
std::unique_ptr<SupportSystem> create_support_system(
    const SupportSystemConfig& config) {
    return std::make_unique<SupportSystem>(config);
}

// Convenience functions
void create_technical_support_ticket(const std::string& customer_id,
                                    const std::string& deployment_id,
                                    const std::string& issue_description,
                                    std::shared_ptr<SupportSystem> support_system) {
    support_system->create_ticket(customer_id, deployment_id,
                                 "Technical Support Request", issue_description,
                                 TicketCategory::TECHNICAL_SUPPORT,
                                 TicketPriority::MEDIUM);
}

void schedule_security_updates(std::shared_ptr<SupportSystem> support_system) {
    support_system->schedule_maintenance("Security Updates",
                                        MaintenanceTaskType::SECURITY_UPDATE,
                                        "Apply latest security patches and updates",
                                        "0 2 * * 0"); // Every Sunday at 2 AM
}

void schedule_system_backups(std::shared_ptr<SupportSystem> support_system) {
    support_system->schedule_maintenance("System Backup",
                                        MaintenanceTaskType::SYSTEM_BACKUP,
                                        "Create full system backup",
                                        "0 1 * * *"); // Daily at 1 AM
}

void monitor_customer_satisfaction(std::shared_ptr<SupportSystem> support_system) {
    // This would be a background task that monitors satisfaction metrics
    // and generates alerts when satisfaction drops below thresholds
}

} // namespace support
} // namespace deployment
} // namespace turbo_snail