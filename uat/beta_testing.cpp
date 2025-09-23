/**
 * @file beta_testing.cpp
 * @brief Implementation of beta testing program management for TurboSnail UAT
 *
 * This file implements comprehensive beta testing program management including
 * participant recruitment, test execution, feedback collection, and quality assurance.
 */

#include "beta_testing.hpp"
#include "utils/logging.hpp"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>

namespace turbo_snail {
namespace uat {

BetaTestingManager::BetaTestingManager(UserAcceptanceTesting& uat)
    : uat_(uat) {

    utils::Logger::get_instance().info("Initializing Beta Testing Manager");

    // Create data storage directory
    std::filesystem::create_directories("uat_data/beta_testing");

    utils::Logger::get_instance().info("Beta Testing Manager initialized successfully");
}

BetaTestingManager::~BetaTestingManager() {
    utils::Logger::get_instance().info("Shutting down Beta Testing Manager");

    // Archive active programs
    for (const auto& [program_id, program] : beta_programs_) {
        if (program.start_date < std::chrono::system_clock::now() &&
            program.end_date > std::chrono::system_clock::now()) {
            archive_program_data(program_id);
        }
    }
}

// Program Management
std::string BetaTestingManager::create_beta_program(const BetaProgramConfig& config) {
    std::string program_id = generate_program_id();

    // Validate configuration
    validate_program_config(config);

    BetaProgramConfig program_config = config;
    program_config.program_id = program_id;

    beta_programs_[program_id] = program_config;

    utils::Logger::get_instance().info("Created beta program: " + program_config.program_name +
                                     " (ID: " + program_id + ")");

    // Set up automated notifications
    send_automated_notifications(program_id);

    return program_id;
}

bool BetaTestingManager::update_beta_program(const std::string& program_id, const BetaProgramConfig& updates) {
    auto it = beta_programs_.find(program_id);
    if (it == beta_programs_.end()) {
        utils::Logger::get_instance().warning("Beta program not found for update: " + program_id);
        return false;
    }

    it->second = updates;
    it->second.program_id = program_id; // Preserve original ID

    utils::Logger::get_instance().info("Updated beta program: " + program_id);
    return true;
}

bool BetaTestingManager::delete_beta_program(const std::string& program_id) {
    auto it = beta_programs_.find(program_id);
    if (it == beta_programs_.end()) {
        utils::Logger::get_instance().warning("Beta program not found for deletion: " + program_id);
        return false;
    }

    // Archive program data before deletion
    archive_program_data(program_id);

    beta_programs_.erase(it);

    utils::Logger::get_instance().info("Deleted beta program: " + program_id);
    return true;
}

BetaProgramConfig BetaTestingManager::get_beta_program(const std::string& program_id) const {
    auto it = beta_programs_.find(program_id);
    if (it != beta_programs_.end()) {
        return it->second;
    }

    utils::Logger::get_instance().warning("Beta program not found: " + program_id);
    return BetaProgramConfig{};
}

std::vector<BetaProgramConfig> BetaTestingManager::get_active_beta_programs() const {
    std::vector<BetaProgramConfig> active_programs;
    auto now = std::chrono::system_clock::now();

    for (const auto& [program_id, program] : beta_programs_) {
        if (program.start_date <= now && program.end_date >= now) {
            active_programs.push_back(program);
        }
    }

    return active_programs;
}

std::vector<BetaProgramConfig> BetaTestingManager::get_beta_programs_by_phase(BetaPhase phase) const {
    std::vector<BetaProgramConfig> phase_programs;

    for (const auto& [program_id, program] : beta_programs_) {
        if (program.phase == phase) {
            phase_programs.push_back(program);
        }
    }

    return phase_programs;
}

// Participant Management
std::string BetaTestingManager::add_participant(const BetaParticipant& participant) {
    std::string participant_id = generate_participant_id();

    BetaParticipant new_participant = participant;
    new_participant.participant_id = participant_id;
    new_participant.join_date = std::chrono::system_clock::now();
    new_participant.status = BetaStatus::RECRUITING;

    participants_[participant_id] = new_participant;

    utils::Logger::get_instance().info("Added beta participant: " + new_participant.name +
                                     " (ID: " + participant_id + ")");

    return participant_id;
}

bool BetaTestingManager::update_participant(const std::string& participant_id, const BetaParticipant& updates) {
    auto it = participants_.find(participant_id);
    if (it == participants_.end()) {
        utils::Logger::get_instance().warning("Participant not found for update: " + participant_id);
        return false;
    }

    it->second = updates;
    it->second.participant_id = participant_id; // Preserve original ID

    utils::Logger::get_instance().info("Updated beta participant: " + participant_id);
    return true;
}

bool BetaTestingManager::remove_participant(const std::string& participant_id) {
    auto it = participants_.find(participant_id);
    if (it == participants_.end()) {
        utils::Logger::get_instance().warning("Participant not found for removal: " + participant_id);
        return false;
    }

    participants_.erase(it);

    utils::Logger::get_instance().info("Removed beta participant: " + participant_id);
    return true;
}

BetaParticipant BetaTestingManager::get_participant(const std::string& participant_id) const {
    auto it = participants_.find(participant_id);
    if (it != participants_.end()) {
        return it->second;
    }

    utils::Logger::get_instance().warning("Participant not found: " + participant_id);
    return BetaParticipant{};
}

std::vector<BetaParticipant> BetaTestingManager::get_program_participants(const std::string& program_id) const {
    std::vector<BetaParticipant> program_participants;

    for (const auto& [participant_id, participant] : participants_) {
        // Check if participant has assignments for this program
        for (const auto& [assignment_id, assignment] : assignments_) {
            if (assignment.program_id == program_id && assignment.participant_id == participant_id) {
                program_participants.push_back(participant);
                break;
            }
        }
    }

    return program_participants;
}

std::vector<BetaParticipant> BetaTestingManager::get_participants_by_type(ParticipantType type) const {
    std::vector<BetaParticipant> typed_participants;

    for (const auto& [participant_id, participant] : participants_) {
        if (participant.type == type) {
            typed_participants.push_back(participant);
        }
    }

    return typed_participants;
}

// Assignment Management
std::string BetaTestingManager::create_assignment(const std::string& program_id,
                                                 const std::string& participant_id,
                                                 const std::vector<std::string>& scenarios) {
    std::string assignment_id = generate_assignment_id();

    BetaAssignment assignment;
    assignment.assignment_id = assignment_id;
    assignment.program_id = program_id;
    assignment.participant_id = participant_id;
    assignment.assigned_scenarios = scenarios;
    assignment.assigned_date = std::chrono::system_clock::now();
    assignment.due_date = std::chrono::system_clock::now() + std::chrono::hours(24 * 7); // 1 week
    assignment.completion_percentage = 0.0;
    assignment.bugs_found = 0;
    assignment.hours_spent = 0;
    assignment.status = BetaStatus::ACTIVE;

    // Initialize scenario status
    for (const auto& scenario : scenarios) {
        assignment.scenario_status[scenario] = BetaStatus::ACTIVE;
    }

    assignments_[assignment_id] = assignment;

    utils::Logger::get_instance().info("Created beta assignment: " + assignment_id +
                                     " for participant: " + participant_id);

    // Send notification
    send_assignment_notification(assignment_id);

    return assignment_id;
}

bool BetaTestingManager::update_assignment(const std::string& assignment_id, const BetaAssignment& updates) {
    auto it = assignments_.find(assignment_id);
    if (it == assignments_.end()) {
        utils::Logger::get_instance().warning("Assignment not found for update: " + assignment_id);
        return false;
    }

    it->second = updates;
    it->second.assignment_id = assignment_id; // Preserve original ID

    utils::Logger::get_instance().info("Updated beta assignment: " + assignment_id);
    return true;
}

bool BetaTestingManager::complete_assignment(const std::string& assignment_id) {
    auto it = assignments_.find(assignment_id);
    if (it == assignments_.end()) {
        utils::Logger::get_instance().warning("Assignment not found for completion: " + assignment_id);
        return false;
    }

    it->second.status = BetaStatus::COMPLETED;
    it->second.completion_percentage = 100.0;

    utils::Logger::get_instance().info("Completed beta assignment: " + assignment_id);

    // Update participant status
    auto participant_it = participants_.find(it->second.participant_id);
    if (participant_it != participants_.end()) {
        participant_it->second.testing_hours += it->second.hours_spent;
        participant_it->second.bugs_reported += it->second.bugs_found;
        participant_it->second.features_tested += it->second.assigned_scenarios.size();
    }

    return true;
}

BetaAssignment BetaTestingManager::get_assignment(const std::string& assignment_id) const {
    auto it = assignments_.find(assignment_id);
    if (it != assignments_.end()) {
        return it->second;
    }

    utils::Logger::get_instance().warning("Assignment not found: " + assignment_id);
    return BetaAssignment{};
}

std::vector<BetaAssignment> BetaTestingManager::get_participant_assignments(const std::string& participant_id) const {
    std::vector<BetaAssignment> participant_assignments;

    for (const auto& [assignment_id, assignment] : assignments_) {
        if (assignment.participant_id == participant_id) {
            participant_assignments.push_back(assignment);
        }
    }

    return participant_assignments;
}

std::vector<BetaAssignment> BetaTestingManager::get_program_assignments(const std::string& program_id) const {
    std::vector<BetaAssignment> program_assignments;

    for (const auto& [assignment_id, assignment] : assignments_) {
        if (assignment.program_id == program_id) {
            program_assignments.push_back(assignment);
        }
    }

    return program_assignments;
}

// Progress Tracking
double BetaTestingManager::calculate_program_progress(const std::string& program_id) const {
    auto program_assignments = get_program_assignments(program_id);
    if (program_assignments.empty()) {
        return 0.0;
    }

    double total_progress = 0.0;
    for (const auto& assignment : program_assignments) {
        total_progress += assignment.completion_percentage;
    }

    return total_progress / program_assignments.size();
}

double BetaTestingManager::calculate_participant_progress(const std::string& participant_id) const {
    auto participant_assignments = get_participant_assignments(participant_id);
    if (participant_assignments.empty()) {
        return 0.0;
    }

    double total_progress = 0.0;
    for (const auto& assignment : participant_assignments) {
        total_progress += assignment.completion_percentage;
    }

    return total_progress / participant_assignments.size();
}

std::map<std::string, double> BetaTestingManager::calculate_scenario_success_rates(const std::string& program_id) const {
    std::map<std::string, double> scenario_success_rates;
    std::map<std::string, int> scenario_attempts;
    std::map<std::string, int> scenario_completions;

    auto program_assignments = get_program_assignments(program_id);

    for (const auto& assignment : program_assignments) {
        for (const auto& [scenario, status] : assignment.scenario_status) {
            scenario_attempts[scenario]++;
            if (status == BetaStatus::COMPLETED) {
                scenario_completions[scenario]++;
            }
        }
    }

    for (const auto& [scenario, attempts] : scenario_attempts) {
        int completions = scenario_completions[scenario];
        scenario_success_rates[scenario] = attempts > 0 ?
                                          static_cast<double>(completions) / attempts : 0.0;
    }

    return scenario_success_rates;
}

std::vector<std::string> BetaTestingManager::get_participants_needing_attention(const std::string& program_id) const {
    std::vector<std::string> needing_attention;
    auto program_assignments = get_program_assignments(program_id);

    for (const auto& assignment : program_assignments) {
        if (assignment.completion_percentage < 50.0 && assignment.status == BetaStatus::ACTIVE) {
            auto now = std::chrono::system_clock::now();
            auto time_since_assignment = std::chrono::duration_cast<std::chrono::hours>(
                now - assignment.assigned_date);

            if (time_since_assignment.count() > 48) { // More than 48 hours old
                needing_attention.push_back(assignment.participant_id);
            }
        }
    }

    return needing_attention;
}

// Results and Reporting
BetaResults BetaTestingManager::generate_program_results(const std::string& program_id) const {
    BetaResults results;
    results.program_id = program_id;
    results.report_date = std::chrono::system_clock::now();

    auto program = get_beta_program(program_id);
    auto program_assignments = get_program_assignments(program_id);
    auto program_participants = get_program_participants(program_id);

    // Basic metrics
    results.total_participants = program_participants.size();
    results.active_participants = 0;
    results.completed_assignments = 0;
    results.total_bugs_reported = 0;
    results.critical_bugs_found = 0;
    results.features_tested = 0;

    double total_satisfaction = 0.0;
    double total_completion_rate = 0.0;
    int satisfaction_count = 0;

    for (const auto& assignment : program_assignments) {
        if (assignment.status == BetaStatus::ACTIVE) {
            results.active_participants++;
        }
        if (assignment.status == BetaStatus::COMPLETED) {
            results.completed_assignments++;
        }

        results.total_bugs_reported += assignment.bugs_found;
        results.features_tested += assignment.assigned_scenarios.size();

        total_completion_rate += assignment.completion_percentage;

        // Get participant satisfaction
        auto participant_it = participants_.find(assignment.participant_id);
        if (participant_it != participants_.end()) {
            total_satisfaction += participant_it->second.satisfaction_rating;
            satisfaction_count++;
        }
    }

    // Calculate averages
    results.average_satisfaction = satisfaction_count > 0 ?
                                 total_satisfaction / satisfaction_count : 0.0;
    results.average_completion_rate = program_assignments.size() > 0 ?
                                     total_completion_rate / program_assignments.size() : 0.0;

    // Scenario success rates
    results.scenario_success_rates = calculate_scenario_success_rates(program_id);

    // Bug severity distribution
    std::map<std::string, int> bug_severity_counts = {
        {"Critical", 0},
        {"High", 0},
        {"Medium", 0},
        {"Low", 0}
    };

    for (const auto& assignment : program_assignments) {
        // This would be populated from actual bug reports
        // For now, use a simple distribution
        if (assignment.bugs_found > 0) {
            bug_severity_counts["Medium"] += assignment.bugs_found / 2;
            bug_severity_counts["Low"] += assignment.bugs_found / 2;
        }
    }
    results.bug_severity_distribution = bug_severity_counts;

    // Overall status
    if (results.average_completion_rate > 0.8 && results.average_satisfaction > 7.0) {
        results.overall_status = BetaStatus::COMPLETED;
    } else if (results.average_completion_rate > 0.5) {
        results.overall_status = BetaStatus::ACTIVE;
    } else {
        results.overall_status = BetaStatus::PAUSED;
    }

    return results;
}

std::string BetaTestingManager::generate_program_report(const std::string& program_id, const std::string& format) const {
    auto results = generate_program_results(program_id);
    auto program = get_beta_program(program_id);

    std::ostringstream report;

    if (format == "text") {
        report << "=== Beta Testing Program Report ===\n\n";
        report << "Program: " << program.program_name << " (" << program_id << ")\n";
        report << "Phase: " << static_cast<int>(program.phase) << "\n";
        report << "Generated: " << std::chrono::system_clock::to_time_t(results.report_date) << "\n\n";

        report << "=== Executive Summary ===\n";
        report << "Total Participants: " << results.total_participants << "\n";
        report << "Active Participants: " << results.active_participants << "\n";
        report << "Completed Assignments: " << results.completed_assignments << "\n";
        report << "Average Satisfaction: " << results.average_satisfaction << "\n";
        report << "Average Completion Rate: " << (results.average_completion_rate * 100) << "%\n\n";

        report << "=== Quality Metrics ===\n";
        report << "Total Bugs Reported: " << results.total_bugs_reported << "\n";
        report << "Features Tested: " << results.features_tested << "\n";
        report << "Overall Status: " << static_cast<int>(results.overall_status) << "\n\n";

        report << "=== Bug Severity Distribution ===\n";
        for (const auto& [severity, count] : results.bug_severity_distribution) {
            report << severity << ": " << count << "\n";
        }
        report << "\n";

        report << "=== Scenario Success Rates ===\n";
        for (const auto& [scenario, rate] : results.scenario_success_rates) {
            report << scenario << ": " << (rate * 100) << "%\n";
        }
        report << "\n";

    } else if (format == "json") {
        report << "{\n";
        report << "  \"program_id\": \"" << program_id << "\",\n";
        report << "  \"program_name\": \"" << program.program_name << "\",\n";
        report << "  \"results\": {\n";
        report << "    \"total_participants\": " << results.total_participants << ",\n";
        report << "    \"active_participants\": " << results.active_participants << ",\n";
        report << "    \"average_satisfaction\": " << results.average_satisfaction << ",\n";
        report << "    \"average_completion_rate\": " << results.average_completion_rate << "\n";
        report << "  }\n";
        report << "}\n";
    }

    return report.str();
}

std::vector<std::string> BetaTestingManager::generate_program_insights(const std::string& program_id) const {
    std::vector<std::string> insights;
    auto results = generate_program_results(program_id);

    // Generate insights based on results
    if (results.average_satisfaction < 5.0) {
        insights.push_back("Low participant satisfaction requires immediate attention");
    }

    if (results.average_completion_rate < 0.5) {
        insights.push_back("Low assignment completion rate indicates engagement issues");
    }

    if (results.total_bugs_reported > results.total_participants * 2) {
        insights.push_back("High bug discovery rate suggests quality issues");
    }

    if (results.active_participants < results.total_participants * 0.5) {
        insights.push_back("Low participant engagement needs investigation");
    }

    // Scenario-specific insights
    for (const auto& [scenario, rate] : results.scenario_success_rates) {
        if (rate < 0.6) {
            insights.push_back("Low success rate for scenario: " + scenario);
        }
    }

    return insights;
}

std::vector<std::string> BetaTestingManager::generate_improvement_recommendations(const std::string& program_id) const {
    std::vector<std::string> recommendations;
    auto insights = generate_program_insights(program_id);

    // Convert insights to recommendations
    for (const auto& insight : insights) {
        if (insight.find("satisfaction") != std::string::npos) {
            recommendations.push_back("Improve participant communication and support");
        }
        if (insight.find("completion") != std::string::npos) {
            recommendations.push_back("Simplify testing scenarios and provide better guidance");
        }
        if (insight.find("bugs") != std::string::npos) {
            recommendations.push_back("Focus on quality assurance before beta testing");
        }
        if (insight.find("engagement") != std::string::npos) {
            recommendations.push_back("Increase participant engagement through gamification and recognition");
        }
        if (insight.find("scenario") != std::string::npos) {
            recommendations.push_back("Review and improve problematic testing scenarios");
        }
    }

    // General recommendations
    recommendations.push_back("Establish regular feedback loops with participants");
    recommendations.push_back("Provide timely bug fixes and updates");
    recommendations.push_back("Recognize and reward high-performing participants");
    recommendations.push_back("Document lessons learned for future programs");

    return recommendations;
}

// Communication Methods
void BetaTestingManager::send_program_announcement(const std::string& program_id) {
    auto program = get_beta_program(program_id);
    if (program.program_id.empty()) {
        return;
    }

    utils::Logger::get_instance().info("Sending program announcement for: " + program.program_name);

    // In a real implementation, this would send emails, notifications, etc.
    // For now, just log the action
}

void BetaTestingManager::send_assignment_notification(const std::string& assignment_id) {
    auto assignment = get_assignment(assignment_id);
    if (assignment.assignment_id.empty()) {
        return;
    }

    utils::Logger::get_instance().info("Sending assignment notification: " + assignment_id);

    // In a real implementation, this would send personalized notifications
}

void BetaTestingManager::send_progress_reminder(const std::string& participant_id) {
    utils::Logger::get_instance().info("Sending progress reminder to participant: " + participant_id);

    // In a real implementation, this would send reminder notifications
}

void BetaTestingManager::send_completion_certificate(const std::string& participant_id) {
    utils::Logger::get_instance().info("Sending completion certificate to participant: " + participant_id);

    // In a real implementation, this would generate and send certificates
}

void BetaTestingManager::send_feedback_request(const std::string& participant_id) {
    utils::Logger::get_instance().info("Sending feedback request to participant: " + participant_id);

    // In a real implementation, this would send survey links
}

// Recruitment Methods
void BetaTestingManager::open_recruitment(const std::string& program_id) {
    auto it = beta_programs_.find(program_id);
    if (it != beta_programs_.end()) {
        utils::Logger::get_instance().info("Opening recruitment for program: " + program_id);
        send_program_announcement(program_id);
    }
}

void BetaTestingManager::close_recruitment(const std::string& program_id) {
    utils::Logger::get_instance().info("Closing recruitment for program: " + program_id);

    // In a real implementation, this would update program status and notify applicants
}

bool BetaTestingManager::is_recruitment_open(const std::string& program_id) const {
    auto program = get_beta_program(program_id);
    return !program.program_id.empty() && program.start_date > std::chrono::system_clock::now();
}

std::vector<BetaParticipant> BetaTestingManager::get_applicant_pool() const {
    std::vector<BetaParticipant> applicants;

    for (const auto& [participant_id, participant] : participants_) {
        if (participant.status == BetaStatus::RECRUITING) {
            applicants.push_back(participant);
        }
    }

    return applicants;
}

bool BetaTestingManager::approve_participant(const std::string& participant_id, const std::string& program_id) {
    auto it = participants_.find(participant_id);
    if (it != participants_.end()) {
        it->second.status = BetaStatus::ACTIVE;
        utils::Logger::get_instance().info("Approved participant: " + participant_id);

        // Send welcome notification
        send_welcome_message(participant_id);

        return true;
    }
    return false;
}

bool BetaTestingManager::reject_participant(const std::string& participant_id, const std::string& reason) {
    auto it = participants_.find(participant_id);
    if (it != participants_.end()) {
        it->second.status = BetaStatus::CANCELLED;
        utils::Logger::get_instance().info("Rejected participant: " + participant_id + " - " + reason);
        return true;
    }
    return false;
}

// Quality Control Methods
bool BetaTestingManager::validate_participant_qualifications(const std::string& participant_id,
                                                            const std::string& program_id) const {
    auto participant = get_participant(participant_id);
    auto program = get_beta_program(program_id);

    if (participant.participant_id.empty() || program.program_id.empty()) {
        return false;
    }

    // Check if participant type is eligible
    auto type_eligible = std::find(program.eligible_types.begin(), program.eligible_types.end(),
                                  participant.type) != program.eligible_types.end();

    if (!type_eligible) {
        utils::Logger::get_instance().warning("Participant type not eligible: " + participant_id);
        return false;
    }

    // Check experience level requirements
    if (program.minimum_testing_hours > 0 && participant.testing_hours < program.minimum_testing_hours) {
        utils::Logger::get_instance().warning("Participant lacks sufficient experience: " + participant_id);
        return false;
    }

    return true;
}

bool BetaTestingManager::validate_assignment_completion(const std::string& assignment_id) const {
    auto assignment = get_assignment(assignment_id);
    if (assignment.assignment_id.empty()) {
        return false;
    }

    // Check if all scenarios are completed
    for (const auto& [scenario, status] : assignment.scenario_status) {
        if (status != BetaStatus::COMPLETED) {
            return false;
        }
    }

    // Check minimum participation requirements
    if (assignment.hours_spent < 5) { // Minimum 5 hours
        return false;
    }

    return true;
}

std::vector<std::string> BetaTestingManager::identify_quality_issues(const std::string& program_id) const {
    std::vector<std::string> quality_issues;
    auto program_assignments = get_program_assignments(program_id);

    // Check for low completion rates
    for (const auto& assignment : program_assignments) {
        if (assignment.completion_percentage < 30.0) {
            quality_issues.push_back("Low completion rate for assignment: " + assignment.assignment_id);
        }
    }

    // Check for low time investment
    for (const auto& assignment : program_assignments) {
        if (assignment.hours_spent < 2.0) {
            quality_issues.push_back("Insufficient time investment: " + assignment.assignment_id);
        }
    }

    // Check for low bug discovery (may indicate lack of thorough testing)
    int total_bugs = 0;
    int total_assignments = program_assignments.size();
    for (const auto& assignment : program_assignments) {
        total_bugs += assignment.bugs_found;
    }

    if (total_assignments > 0 && static_cast<double>(total_bugs) / total_assignments < 0.5) {
        quality_issues.push_back("Low bug discovery rate may indicate insufficient testing depth");
    }

    return quality_issues;
}

void BetaTestingManager::address_quality_issue(const std::string& issue_id, const std::string& resolution) {
    utils::Logger::get_instance().info("Addressing quality issue: " + issue_id + " - " + resolution);

    // In a real implementation, this would update quality tracking systems
    // and notify relevant team members
}

// Helper Methods
std::string BetaTestingManager::generate_program_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);
    return "beta_program_" + std::to_string(timestamp) + "_" + std::to_string(rand() % 1000);
}

std::string BetaTestingManager::generate_participant_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);
    return "participant_" + std::to_string(timestamp) + "_" + std::to_string(rand() % 10000);
}

std::string BetaTestingManager::generate_assignment_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);
    return "assignment_" + std::to_string(timestamp) + "_" + std::to_string(rand() % 10000);
}

void BetaTestingManager::validate_program_config(const BetaProgramConfig& config) const {
    if (config.program_name.empty()) {
        throw std::runtime_error("Program name cannot be empty");
    }

    if (config.start_date >= config.end_date) {
        throw std::runtime_error("Start date must be before end date");
    }

    if (config.target_participant_count <= 0) {
        throw std::runtime_error("Target participant count must be positive");
    }

    if (config.eligible_types.empty()) {
        throw std::runtime_error("At least one eligible participant type must be specified");
    }
}

void BetaTestingManager::check_program_milestones(const std::string& program_id) {
    auto program = get_beta_program(program_id);
    auto now = std::chrono::system_clock::now();

    // Check if program should start
    if (now >= program.start_date && now < program.end_date) {
        auto progress = calculate_program_progress(program_id);
        utils::Logger::get_instance().info("Program " + program_id + " progress: " +
                                         std::to_string(progress * 100) + "%");
    }

    // Check if program should end
    if (now >= program.end_date) {
        utils::Logger::get_instance().info("Program " + program_id + " has reached end date");
        update_program_status(program_id);
    }
}

void BetaTestingManager::update_program_status(const std::string& program_id) {
    auto progress = calculate_program_progress(program_id);
    auto results = generate_program_results(program_id);

    BetaStatus new_status;
    if (progress >= 0.9 && results.average_satisfaction >= 7.0) {
        new_status = BetaStatus::COMPLETED;
    } else if (progress >= 0.5) {
        new_status = BetaStatus::ACTIVE;
    } else {
        new_status = BetaStatus::PAUSED;
    }

    // Update program status in configuration
    auto it = beta_programs_.find(program_id);
    if (it != beta_programs_.end()) {
        // This would require adding a status field to BetaProgramConfig
        utils::Logger::get_instance().info("Updated program status to: " + std::to_string(static_cast<int>(new_status)));
    }
}

void BetaTestingManager::send_automated_notifications(const std::string& program_id) {
    // Check for participants needing reminders
    auto needing_attention = get_participants_needing_attention(program_id);
    for (const auto& participant_id : needing_attention) {
        send_progress_reminder(participant_id);
    }

    // Check for completed assignments
    auto program_assignments = get_program_assignments(program_id);
    for (const auto& assignment : program_assignments) {
        if (assignment.status == BetaStatus::COMPLETED) {
            send_completion_certificate(assignment.participant_id);
            send_feedback_request(assignment.participant_id);
        }
    }
}

void BetaTestingManager::archive_program_data(const std::string& program_id) {
    utils::Logger::get_instance().info("Archiving program data: " + program_id);

    // In a real implementation, this would:
    // - Move program data to archive storage
    // - Generate final reports
    // - Clean up temporary data
    // - Send completion notifications

    std::string archive_path = "uat_data/beta_testing/archive/" + program_id + "/";
    std::filesystem::create_directories(archive_path);

    // Save program results
    auto results = generate_program_results(program_id);
    std::string report_content = generate_program_report(program_id, "json");

    std::ofstream report_file(archive_path + "final_report.json");
    if (report_file.is_open()) {
        report_file << report_content;
        report_file.close();
    }
}

// Additional helper methods
void BetaTestingManager::send_welcome_message(const std::string& participant_id) {
    utils::Logger::get_instance().info("Sending welcome message to participant: " + participant_id);

    // In a real implementation, this would send a personalized welcome message
    // with program information, next steps, and contact information
}

} // namespace uat
} // namespace turbo_snail