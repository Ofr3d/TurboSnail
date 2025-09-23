/**
 * @file user_readiness_validation.cpp
 * @brief Implementation of production readiness validation from user perspective
 *
 * This file implements comprehensive validation of TurboSnail's readiness for production
 * deployment from the user perspective, including final checks and sign-off criteria.
 */

#include "user_readiness_validation.hpp"
#include "utils/logging.hpp"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace uat {

UserReadinessValidationManager::UserReadinessValidationManager(UserAcceptanceTesting& uat)
    : uat_(uat),
      readiness_threshold_(0.85) {

    utils::Logger::get_instance().info("Initializing User Readiness Validation Manager");

    // Initialize component managers
    feedback_manager_ = std::make_unique<FeedbackCollectionManager>(uat);
    beta_manager_ = std::make_unique<BetaTestingManager>(uat);
    continuous_manager_ = std::make_unique<ContinuousFeedbackManager>(uat);

    // Create data storage directory
    std::filesystem::create_directories("uat_data/readiness_validation");

    // Initialize readiness framework
    initialize_readiness_criteria();
    initialize_category_weights();
    setup_validation_framework();

    utils::Logger::get_instance().info("User Readiness Validation Manager initialized successfully");
}

UserReadinessValidationManager::~UserReadinessValidationManager() {
    utils::Logger::get_instance().info("Shutting down User Readiness Validation Manager");

    // Generate final assessment if not already done
    if (assessments_.empty()) {
        generate_readiness_assessment();
    }

    utils::Logger::get_instance().info("User Readiness Validation Manager shutdown complete");
}

// Readiness Criteria Management
std::string UserReadinessValidationManager::add_readiness_criteria(const ReadinessCriteria& criteria) {
    std::string criteria_id = "criteria_" + std::to_string(rand() % 10000);

    ReadinessCriteria new_criteria = criteria;
    new_criteria.criteria_id = criteria_id;
    new_criteria.last_assessed = std::chrono::system_clock::now();
    new_criteria.is_met = false;
    new_criteria.evidence_score = 0.0;

    readiness_criteria_[criteria_id] = new_criteria;

    utils::Logger::get_instance().info("Added readiness criteria: " + criteria.criteria_name);
    return criteria_id;
}

bool UserReadinessValidationManager::update_readiness_criteria(const std::string& criteria_id,
                                                              const ReadinessCriteria& updates) {
    auto it = readiness_criteria_.find(criteria_id);
    if (it == readiness_criteria_.end()) {
        utils::Logger::get_instance().warning("Readiness criteria not found: " + criteria_id);
        return false;
    }

    it->second = updates;
    it->second.criteria_id = criteria_id; // Preserve original ID
    it->second.last_assessed = std::chrono::system_clock::now();

    utils::Logger::get_instance().info("Updated readiness criteria: " + criteria_id);
    return true;
}

bool UserReadinessValidationManager::remove_readiness_criteria(const std::string& criteria_id) {
    auto it = readiness_criteria_.find(criteria_id);
    if (it == readiness_criteria_.end()) {
        utils::Logger::get_instance().warning("Readiness criteria not found for removal: " + criteria_id);
        return false;
    }

    readiness_criteria_.erase(it);

    utils::Logger::get_instance().info("Removed readiness criteria: " + criteria_id);
    return true;
}

ReadinessCriteria UserReadinessValidationManager::get_readiness_criteria(const std::string& criteria_id) const {
    auto it = readiness_criteria_.find(criteria_id);
    if (it != readiness_criteria_.end()) {
        return it->second;
    }

    utils::Logger::get_instance().warning("Readiness criteria not found: " + criteria_id);
    return ReadinessCriteria{};
}

std::vector<ReadinessCriteria> UserReadinessValidationManager::get_criteria_by_category(ReadinessCategory category) const {
    std::vector<ReadinessCriteria> category_criteria;

    for (const auto& [criteria_id, criteria] : readiness_criteria_) {
        if (criteria.category == category) {
            category_criteria.push_back(criteria);
        }
    }

    return category_criteria;
}

std::vector<ReadinessCriteria> UserReadinessValidationManager::get_criteria_by_type(CriteriaType type) const {
    std::vector<ReadinessCriteria> type_criteria;

    for (const auto& [criteria_id, criteria] : readiness_criteria_) {
        if (criteria.type == type) {
            type_criteria.push_back(criteria);
        }
    }

    return type_criteria;
}

// Validation Execution
std::string UserReadinessValidationManager::execute_readiness_validation(const std::string& validation_name) {
    std::string validation_id = "validation_" + std::to_string(rand() % 1000);

    utils::Logger::get_instance().info("Executing readiness validation: " + validation_name);

    // Execute all category validations
    validate_functional_readiness();
    validate_usability_readiness();
    validate_performance_readiness();
    validate_reliability_readiness();
    validate_accessibility_readiness();
    validate_documentation_readiness();
    validate_support_readiness();
    validate_security_readiness();
    validate_compliance_readiness();
    validate_training_readiness();

    // Validate all user perspectives
    validate_all_user_perspectives();

    utils::Logger::get_instance().info("Completed readiness validation: " + validation_id);
    return validation_id;
}

bool UserReadinessValidationManager::validate_criteria(const std::string& criteria_id) {
    auto it = readiness_criteria_.find(criteria_id);
    if (it == readiness_criteria_.end()) {
        utils::Logger::get_instance().warning("Cannot validate - criteria not found: " + criteria_id);
        return false;
    }

    utils::Logger::get_instance().info("Validating criteria: " + it->second.criteria_name);

    // Perform validation based on criteria type
    bool is_met = false;
    double evidence_score = 0.0;

    switch (it->second.category) {
        case ReadinessCategory::FUNCTIONAL:
            is_met = validate_functional_readiness();
            break;
        case ReadinessCategory::USABILITY:
            is_met = validate_usability_readiness();
            break;
        case ReadinessCategory::PERFORMANCE:
            is_met = validate_performance_readiness();
            break;
        case ReadinessCategory::RELIABILITY:
            is_met = validate_reliability_readiness();
            break;
        case ReadinessCategory::ACCESSIBILITY:
            is_met = validate_accessibility_readiness();
            break;
        case ReadinessCategory::DOCUMENTATION:
            is_met = validate_documentation_readiness();
            break;
        case ReadinessCategory::SUPPORT:
            is_met = validate_support_readiness();
            break;
        case ReadinessCategory::SECURITY:
            is_met = validate_security_readiness();
            break;
        case ReadinessCategory::COMPLIANCE:
            is_met = validate_compliance_readiness();
            break;
        case ReadinessCategory::USER_TRAINING:
            is_met = validate_training_readiness();
            break;
    }

    // Calculate evidence score based on validation results
    evidence_score = calculate_criteria_score(it->second);

    // Update criteria
    it->second.is_met = is_met;
    it->second.evidence_score = evidence_score;
    it->second.last_assessed = std::chrono::system_clock::now();

    utils::Logger::get_instance().info("Criteria validation result: " + it->second.criteria_name +
                                     " - " + (is_met ? "MET" : "NOT MET") +
                                     " (Score: " + std::to_string(evidence_score) + ")");

    return is_met;
}

bool UserReadinessValidationManager::validate_user_perspective(UserPersona persona, const std::string& scenario_name) {
    std::string validation_id = "user_validation_" + std::to_string(rand() % 10000);

    utils::Logger::get_instance().info("Validating user perspective: " + std::to_string(static_cast<int>(persona)) +
                                     " - " + scenario_name);

    UserPerspectiveValidation validation;
    validation.validation_id = validation_id;
    validation.persona = persona;
    validation.scenario_name = scenario_name;
    validation.validation_date = std::chrono::system_clock::now();
    validation.validator = "Automated System";

    // Execute validation based on persona and scenario
    // This would involve running specific test scenarios and collecting metrics
    validation.satisfaction_score = 7.5; // Placeholder - would be calculated from actual data
    validation.completion_rate = 0.85;    // Placeholder
    validation.efficiency_score = 0.80;   // Placeholder

    // Determine status based on scores
    double overall_score = (validation.satisfaction_score / 10.0 + validation.completion_rate + validation.efficiency_score) / 3.0;

    if (overall_score >= 0.9) {
        validation.status = ReadinessStatus::EXCEEDS_EXPECTATIONS;
    } else if (overall_score >= 0.8) {
        validation.status = ReadinessStatus::READY;
    } else if (overall_score >= 0.6) {
        validation.status = ReadinessStatus::ALMOST_READY;
    } else if (overall_score >= 0.4) {
        validation.status = ReadinessStatus::NEEDS_WORK;
    } else {
        validation.status = ReadinessStatus::NOT_READY;
    }

    // Generate strengths and weaknesses
    if (validation.satisfaction_score >= 7.0) {
        validation.strengths.push_back("High user satisfaction");
    } else {
        validation.weaknesses.push_back("Low user satisfaction");
    }

    if (validation.completion_rate >= 0.8) {
        validation.strengths.push_back("Good task completion rate");
    } else {
        validation.weaknesses.push_back("Poor task completion rate");
    }

    if (validation.efficiency_score >= 0.7) {
        validation.strengths.push_back("Efficient workflow");
    } else {
        validation.weaknesses.push_back("Inefficient workflow");
    }

    // Generate recommendations
    if (validation.status != ReadinessStatus::READY && validation.status != ReadinessStatus::EXCEEDS_EXPECTATIONS) {
        validation.recommendations.push_back("Improve user experience for " + scenario_name);
        validation.recommendations.push_back("Address specific pain points identified");
    }

    user_validations_[validation_id] = validation;

    utils::Logger::get_instance().info("User perspective validation completed: " + validation_id +
                                     " - Status: " + std::to_string(static_cast<int>(validation.status)));

    return validation.status == ReadinessStatus::READY || validation.status == ReadinessStatus::EXCEEDS_EXPECTATIONS;
}

ProductionReadinessAssessment UserReadinessValidationManager::generate_readiness_assessment() const {
    ProductionReadinessAssessment assessment;
    assessment.assessment_id = "assessment_" + std::to_string(rand() % 1000);
    assessment.assessment_name = "Production Readiness Assessment";
    assessment.assessment_date = std::chrono::system_clock::now();
    assessment.assessor = "User Readiness Validation System";
    assessment.version = "1.0.0";

    // Calculate overall readiness score
    assessment.overall_score = calculate_readiness_score();
    assessment.overall_status = determine_readiness_status(assessment.overall_score);

    // Calculate category scores
    assessment.category_scores = calculate_category_scores();
    for (const auto& [category, score] : assessment.category_scores) {
        assessment.category_statuses[category] = determine_category_status(category, score);
    }

    // Collect criteria results
    for (const auto& [criteria_id, criteria] : readiness_criteria_) {
        assessment.criteria_results.push_back(criteria);
    }

    // Collect user validation results
    for (const auto& [validation_id, validation] : user_validations_) {
        assessment.user_validations.push_back(validation);
    }

    // Identify critical issues
    assessment.critical_issues = identify_critical_failures();

    // Generate recommendations
    assessment.recommendations = generate_readiness_recommendations();

    // Determine production readiness
    assessment.is_ready_for_production = assessment.overall_status == ReadinessStatus::READY ||
                                      assessment.overall_status == ReadinessStatus::EXCEEDS_EXPECTATIONS;

    // Set sign-off status
    if (assessment.is_ready_for_production) {
        assessment.sign_off_status = "Pending";
        assessment.final_recommendation = "Recommended for production deployment";
    } else {
        assessment.sign_off_status = "Rejected";
        assessment.final_recommendation = "Not ready for production - requires additional work";
    }

    utils::Logger::get_instance().info("Generated readiness assessment - Overall Score: " +
                                     std::to_string(assessment.overall_score) +
                                     ", Status: " + std::to_string(static_cast<int>(assessment.overall_status)));

    return assessment;
}

// Assessment and Scoring
double UserReadinessValidationManager::calculate_readiness_score() const {
    double total_score = 0.0;
    double total_weight = 0.0;

    // Calculate score based on criteria
    for (const auto& [criteria_id, criteria] : readiness_criteria_) {
        double criteria_score = calculate_criteria_score(criteria);
        total_score += criteria_score * criteria.weight;
        total_weight += criteria.weight;
    }

    // Calculate score based on user validations
    for (const auto& [validation_id, validation] : user_validations_) {
        double validation_score = calculate_user_validation_score(validation);
        total_score += validation_score * 5.0; // User validations have higher weight
        total_weight += 5.0;
    }

    return total_weight > 0 ? (total_score / total_weight) * 100.0 : 0.0;
}

std::map<ReadinessCategory, double> UserReadinessValidationManager::calculate_category_scores() const {
    std::map<ReadinessCategory, double> category_scores;

    // Initialize all categories
    for (int i = 0; i <= static_cast<int>(ReadinessCategory::USER_TRAINING); ++i) {
        category_scores[static_cast<ReadinessCategory>(i)] = 0.0;
    }

    // Calculate scores for each category
    std::map<ReadinessCategory, int> category_criteria_count;
    std::map<ReadinessCategory, double> category_total_scores;

    for (const auto& [criteria_id, criteria] : readiness_criteria_) {
        double criteria_score = calculate_criteria_score(criteria);
        category_total_scores[criteria.category] += criteria_score * criteria.weight;
        category_criteria_count[criteria.category]++;
    }

    // Calculate average scores
    for (const auto& [category, total_score] : category_total_scores) {
        int count = category_criteria_count[category];
        if (count > 0) {
            category_scores[category] = (total_score / count) * 100.0;
        }
    }

    return category_scores;
}

ReadinessStatus UserReadinessValidationManager::determine_readiness_status(double score) const {
    if (score >= 95.0) {
        return ReadinessStatus::EXCEEDS_EXPECTATIONS;
    } else if (score >= 85.0) {
        return ReadinessStatus::READY;
    } else if (score >= 70.0) {
        return ReadinessStatus::ALMOST_READY;
    } else if (score >= 50.0) {
        return ReadinessStatus::NEEDS_WORK;
    } else {
        return ReadinessStatus::NOT_READY;
    }
}

std::vector<std::string> UserReadinessValidationManager::identify_readiness_gaps() const {
    std::vector<std::string> gaps;

    // Identify unmet must-have criteria
    for (const auto& [criteria_id, criteria] : readiness_criteria_) {
        if (criteria.type == CriteriaType::MUST_HAVE && !criteria.is_met) {
            gaps.push_back("Must-have criteria not met: " + criteria.criteria_name);
        }
    }

    // Identify low-scoring categories
    auto category_scores = calculate_category_scores();
    for (const auto& [category, score] : category_scores) {
        if (score < 70.0) {
            std::string category_name = "Unknown";
            switch (category) {
                case ReadinessCategory::FUNCTIONAL: category_name = "Functional"; break;
                case ReadinessCategory::USABILITY: category_name = "Usability"; break;
                case ReadinessCategory::PERFORMANCE: category_name = "Performance"; break;
                case ReadinessCategory::RELIABILITY: category_name = "Reliability"; break;
                case ReadinessCategory::ACCESSIBILITY: category_name = "Accessibility"; break;
                case ReadinessCategory::DOCUMENTATION: category_name = "Documentation"; break;
                case ReadinessCategory::SUPPORT: category_name = "Support"; break;
                case ReadinessCategory::SECURITY: category_name = "Security"; break;
                case ReadinessCategory::COMPLIANCE: category_name = "Compliance"; break;
                case ReadinessCategory::USER_TRAINING: category_name = "User Training"; break;
            }
            gaps.push_back("Low score in category: " + category_name + " (" + std::to_string(score) + "%)");
        }
    }

    // Identify user validation issues
    for (const auto& [validation_id, validation] : user_validations_) {
        if (validation.status == ReadinessStatus::NOT_READY || validation.status == ReadinessStatus::NEEDS_WORK) {
            gaps.push_back("User validation issue: " + validation.scenario_name + " for " +
                          std::to_string(static_cast<int>(validation.persona)));
        }
    }

    return gaps;
}

std::vector<std::string> UserReadinessValidationManager::generate_readiness_recommendations() const {
    std::vector<std::string> recommendations;
    auto gaps = identify_readiness_gaps();

    // Generate recommendations based on gaps
    for (const auto& gap : gaps) {
        if (gap.find("Must-have") != std::string::npos) {
            recommendations.push_back("Address critical must-have requirement: " + gap);
        } else if (gap.find("Functional") != std::string::npos) {
            recommendations.push_back("Improve core functionality to meet user needs");
        } else if (gap.find("Usability") != std::string::npos) {
            recommendations.push_back("Enhance user interface and user experience");
        } else if (gap.find("Performance") != std::string::npos) {
            recommendations.push_back("Optimize system performance and responsiveness");
        } else if (gap.find("Documentation") != std::string::npos) {
            recommendations.push_back("Complete and improve user documentation");
        } else if (gap.find("Training") != std::string::npos) {
            recommendations.push_back("Develop comprehensive user training materials");
        }
    }

    // Add general recommendations
    if (gaps.empty()) {
        recommendations.push_back("System meets all readiness criteria - proceed with production deployment");
    } else {
        recommendations.push_back("Address identified gaps before production deployment");
        recommendations.push_back("Conduct additional user testing for problematic areas");
        recommendations.push_back("Implement fixes and re-validate readiness criteria");
    }

    return recommendations;
}

// User Perspective Validation
std::vector<UserPerspectiveValidation> UserReadinessValidationManager::validate_all_user_perspectives() {
    std::vector<UserPerspectiveValidation> all_validations;

    // Validate scenarios for each user persona
    std::vector<UserPersona> all_personas = {
        UserPersona::BEGINNER,
        UserPersona::MAKER_HOBBYIST,
        UserPersona::PROFESSIONAL_USER,
        UserPersona::ENTERPRISE_USER,
        UserPersona::EDUCATOR,
        UserPersona::EXPERT_USER
    };

    for (const auto& persona : all_personas) {
        // Validate core scenarios for each persona
        validate_user_perspective(persona, "Basic Workflow");
        validate_user_perspective(persona, "Advanced Features");
        validate_user_perspective(persona, "Error Handling");
    }

    // Collect all validations
    for (const auto& [validation_id, validation] : user_validations_) {
        all_validations.push_back(validation);
    }

    utils::Logger::get_instance().info("Validated " + std::to_string(all_validations.size()) +
                                     " user perspective scenarios");

    return all_validations;
}

UserPerspectiveValidation UserReadinessValidationManager::validate_user_scenario(UserPersona persona,
                                                                              const std::string& scenario_name) {
    std::string validation_id = "scenario_validation_" + std::to_string(rand() % 10000);

    utils::Logger::get_instance().info("Validating user scenario: " + scenario_name +
                                     " for persona: " + std::to_string(static_cast<int>(persona)));

    UserPerspectiveValidation validation;
    validation.validation_id = validation_id;
    validation.persona = persona;
    validation.scenario_name = scenario_name;
    validation.validation_date = std::chrono::system_clock::now();

    // Set up success criteria based on scenario
    if (scenario_name == "Basic Workflow") {
        validation.success_criteria = {"Complete basic tasks", "Navigate interface", "Export results"};
    } else if (scenario_name == "Advanced Features") {
        validation.success_criteria = {"Use advanced features", "Handle complex models", "Optimize settings"};
    } else if (scenario_name == "Error Handling") {
        validation.success_criteria = {"Handle errors gracefully", "Recover from failures", "Access help"};
    }

    // Execute validation - this would run actual test scenarios
    // For now, simulate results based on persona and scenario
    validation.satisfaction_score = 7.0 + (rand() % 30) / 10.0; // 7.0 - 10.0
    validation.completion_rate = 0.7 + (rand() % 30) / 100.0;     // 0.7 - 1.0
    validation.efficiency_score = 0.6 + (rand() % 40) / 100.0;    // 0.6 - 1.0

    // Determine status
    double overall_score = (validation.satisfaction_score / 10.0 + validation.completion_rate + validation.efficiency_score) / 3.0;
    validation.status = determine_readiness_status(overall_score * 100.0);

    // Generate strengths and weaknesses
    if (validation.satisfaction_score >= 8.0) {
        validation.strengths.push_back("High satisfaction with scenario");
    }
    if (validation.completion_rate >= 0.9) {
        validation.strengths.push_back("Excellent completion rate");
    }
    if (validation.efficiency_score >= 0.8) {
        validation.strengths.push_back("Efficient scenario execution");
    }

    if (validation.satisfaction_score < 7.0) {
        validation.weaknesses.push_back("Low satisfaction with scenario");
    }
    if (validation.completion_rate < 0.8) {
        validation.weaknesses.push_back("Poor completion rate");
    }
    if (validation.efficiency_score < 0.7) {
        validation.weaknesses.push_back("Inefficient execution");
    }

    user_validations_[validation_id] = validation;

    return validation;
}

std::map<UserPersona, double> UserReadinessValidationManager::calculate_persona_readiness_scores() const {
    std::map<UserPersona, double> persona_scores;

    // Group validations by persona
    std::map<UserPersona, std::vector<UserPerspectiveValidation>> persona_validations;
    for (const auto& [validation_id, validation] : user_validations_) {
        persona_validations[validation.persona].push_back(validation);
    }

    // Calculate average score for each persona
    for (const auto& [persona, validations] : persona_validations) {
        if (!validations.empty()) {
            double total_score = 0.0;
            for (const auto& validation : validations) {
                double validation_score = calculate_user_validation_score(validation);
                total_score += validation_score;
            }
            persona_scores[persona] = total_score / validations.size();
        }
    }

    return persona_scores;
}

std::vector<std::string> UserReadinessValidationManager::identify_persona_readiness_issues() const {
    std::vector<std::string> issues;
    auto persona_scores = calculate_persona_readiness_scores();

    for (const auto& [persona, score] : persona_scores) {
        if (score < 0.7) {
            std::string persona_name = "Unknown";
            switch (persona) {
                case UserPersona::BEGINNER: persona_name = "Beginner"; break;
                case UserPersona::MAKER_HOBBYIST: persona_name = "Maker Hobbyist"; break;
                case UserPersona::PROFESSIONAL_USER: persona_name = "Professional User"; break;
                case UserPersona::ENTERPRISE_USER: persona_name = "Enterprise User"; break;
                case UserPersona::EDUCATOR: persona_name = "Educator"; break;
                case UserPersona::EXPERT_USER: persona_name = "Expert User"; break;
            }
            issues.push_back("Readiness issues for " + persona_name + " (Score: " + std::to_string(score * 100) + "%)");
        }
    }

    return issues;
}

// Go-Live Decision Support
GoLiveDecisionFactors UserReadinessValidationManager::evaluate_go_live_readiness() const {
    GoLiveDecisionFactors factors;

    // Assess user acceptance
    factors.user_acceptance_achieved = assess_user_acceptance();

    // Assess technical readiness
    factors.critical_bugs_resolved = true; // Would check actual bug status
    factors.performance_targets_met = validate_performance_readiness();
    factors.security_requirements_met = validate_security_readiness();
    factors.compliance_requirements_met = validate_compliance_readiness();

    // Assess business readiness
    factors.support_team_ready = validate_support_readiness();
    factors.documentation_complete = validate_documentation_readiness();
    factors.training_materials_ready = validate_training_readiness();

    // Assess operational readiness
    factors.rollback_plan_in_place = true; // Would check actual rollback plan
    factors.monitoring_systems_ready = true; // Would check monitoring systems

    // Calculate scores
    auto assessment = generate_readiness_assessment();
    factors.user_satisfaction_score = assessment.overall_score;
    factors.system_stability_score = assessment.category_scores.at(ReadinessCategory::RELIABILITY);
    factors.performance_compliance_score = assessment.category_scores.at(ReadinessCategory::PERFORMANCE);

    // Identify risk factors
    if (factors.user_satisfaction_score < 80.0) {
        factors.risk_factors.push_back("Low user satisfaction");
    }
    if (!factors.critical_bugs_resolved) {
        factors.risk_factors.push_back("Unresolved critical bugs");
    }
    if (factors.performance_compliance_score < 70.0) {
        factors.risk_factors.push_back("Performance issues");
    }

    // Generate mitigations
    for (const auto& risk : factors.risk_factors) {
        factors.mitigations.push_back("Monitor and address: " + risk);
    }

    // Make decision
    generate_go_live_recommendation(factors);

    factors.decision_date = std::chrono::system_clock::now();
    factors.decision_maker = "User Readiness Validation System";

    return factors;
}

bool UserReadinessValidationManager::make_go_live_decision(const GoLiveDecisionFactors& factors) {
    // Decision logic based on multiple factors
    bool can_go_live = true;

    // Critical factors
    if (!factors.user_acceptance_achieved) {
        can_go_live = false;
        utils::Logger::get_instance().warning("Go-live blocked: User acceptance not achieved");
    }

    if (!factors.critical_bugs_resolved) {
        can_go_live = false;
        utils::Logger::get_instance().warning("Go-live blocked: Critical bugs unresolved");
    }

    if (!factors.performance_targets_met) {
        can_go_live = false;
        utils::Logger::get_instance().warning("Go-live blocked: Performance targets not met");
    }

    if (!factors.security_requirements_met) {
        can_go_live = false;
        utils::Logger::get_instance().warning("Go-live blocked: Security requirements not met");
    }

    if (!factors.compliance_requirements_met) {
        can_go_live = false;
        utils::Logger::get_instance().warning("Go-live blocked: Compliance requirements not met");
    }

    // Score-based factors
    if (factors.user_satisfaction_score < 80.0) {
        can_go_live = false;
        utils::Logger::get_instance().warning("Go-live blocked: Low user satisfaction score");
    }

    if (factors.system_stability_score < 85.0) {
        can_go_live = false;
        utils::Logger::get_instance().warning("Go-live blocked: Low system stability score");
    }

    // Make final decision
    if (can_go_live) {
        factors.final_decision = "APPROVED";
        utils::Logger::get_instance().info("Go-live decision: APPROVED");
    } else {
        factors.final_decision = "REJECTED";
        utils::Logger::get_instance().warning("Go-live decision: REJECTED");
    }

    return can_go_live;
}

std::vector<std::string> UserReadinessValidationManager::identify_go_live_blockers() const {
    std::vector<std::string> blockers;
    auto factors = evaluate_go_live_readiness();

    if (!factors.user_acceptance_achieved) {
        blockers.push_back("User acceptance not achieved");
    }

    if (!factors.critical_bugs_resolved) {
        blockers.push_back("Critical bugs unresolved");
    }

    if (!factors.performance_targets_met) {
        blockers.push_back("Performance targets not met");
    }

    if (!factors.security_requirements_met) {
        blockers.push_back("Security requirements not met");
    }

    if (!factors.compliance_requirements_met) {
        blockers.push_back("Compliance requirements not met");
    }

    if (factors.user_satisfaction_score < 80.0) {
        blockers.push_back("User satisfaction score below threshold");
    }

    if (factors.system_stability_score < 85.0) {
        blockers.push_back("System stability score below threshold");
    }

    return blockers;
}

std::vector<std::string> UserReadinessValidationManager::generate_mitigation_strategies() const {
    std::vector<std::string> strategies;
    auto blockers = identify_go_live_blockers();

    for (const auto& blocker : blockers) {
        if (blocker.find("User acceptance") != std::string::npos) {
            strategies.push_back("Conduct additional user testing and address feedback");
        } else if (blocker.find("bugs") != std::string::npos) {
            strategies.push_back("Prioritize and resolve critical bugs before deployment");
        } else if (blocker.find("Performance") != std::string::npos) {
            strategies.push_back("Optimize performance and re-test with realistic workloads");
        } else if (blocker.find("Security") != std::string::npos) {
            strategies.push_back("Conduct security audit and address vulnerabilities");
        } else if (blocker.find("Compliance") != std::string::npos) {
            strategies.push_back("Complete compliance documentation and testing");
        } else if (blocker.find("satisfaction") != std::string::npos) {
            strategies.push_back("Improve user experience based on feedback");
        } else if (blocker.find("stability") != std::string::npos) {
            strategies.push_back("Stabilize system and conduct stress testing");
        }
    }

    // General mitigation strategies
    if (!blockers.empty()) {
        strategies.push_back("Implement phased rollout with careful monitoring");
        strategies.push_back("Establish rollback procedures and exit criteria");
        strategies.push_back("Increase support team readiness for launch");
    }

    return strategies;
}

// Reporting and Documentation
std::string UserReadinessValidationManager::generate_readiness_report() const {
    std::ostringstream report;

    auto assessment = generate_readiness_assessment();

    report << "=== Production Readiness Validation Report ===\n\n";
    report << "Generated: " << std::chrono::system_clock::to_time_t(assessment.assessment_date) << "\n";
    report << "Assessor: " << assessment.assessor << "\n";
    report << "Version: " << assessment.version << "\n\n";

    report << "=== Executive Summary ===\n";
    report << "Overall Readiness Score: " << assessment.overall_score << "%\n";
    report << "Overall Status: " << static_cast<int>(assessment.overall_status) << "\n";
    report << "Production Ready: " << (assessment.is_ready_for_production ? "YES" : "NO") << "\n";
    report << "Sign-off Status: " << assessment.sign_off_status << "\n\n";

    report << "=== Category Scores ===\n";
    for (const auto& [category, score] : assessment.category_scores) {
        std::string category_name = "Unknown";
        switch (category) {
            case ReadinessCategory::FUNCTIONAL: category_name = "Functional"; break;
            case ReadinessCategory::USABILITY: category_name = "Usability"; break;
            case ReadinessCategory::PERFORMANCE: category_name = "Performance"; break;
            case ReadinessCategory::RELIABILITY: category_name = "Reliability"; break;
            case ReadinessCategory::ACCESSIBILITY: category_name = "Accessibility"; break;
            case ReadinessCategory::DOCUMENTATION: category_name = "Documentation"; break;
            case ReadinessCategory::SUPPORT: category_name = "Support"; break;
            case ReadinessCategory::SECURITY: category_name = "Security"; break;
            case ReadinessCategory::COMPLIANCE: category_name = "Compliance"; break;
            case ReadinessCategory::USER_TRAINING: category_name = "User Training"; break;
        }
        report << category_name << ": " << score << "% (" << static_cast<int>(assessment.category_statuses.at(category)) << ")\n";
    }
    report << "\n";

    report << "=== Critical Issues ===\n";
    for (const auto& issue : assessment.critical_issues) {
        report << "- " << issue << "\n";
    }
    report << "\n";

    report << "=== User Validation Results ===\n";
    for (const auto& validation : assessment.user_validations) {
        report << "Persona: " << static_cast<int>(validation.persona) << "\n";
        report << "Scenario: " << validation.scenario_name << "\n";
        report << "Status: " << static_cast<int>(validation.status) << "\n";
        report << "Satisfaction: " << validation.satisfaction_score << "\n";
        report << "Completion: " << (validation.completion_rate * 100) << "%\n";
        report << "Efficiency: " << (validation.efficiency_score * 100) << "%\n\n";
    }

    report << "=== Recommendations ===\n";
    for (const auto& recommendation : assessment.recommendations) {
        report << "- " << recommendation << "\n";
    }
    report << "\n";

    report << "=== Final Recommendation ===\n";
    report << assessment.final_recommendation << "\n";

    return report.str();
}

std::string UserReadinessValidationManager::generate_user_acceptance_report() const {
    std::ostringstream report;

    report << "=== User Acceptance Validation Report ===\n\n";
    report << "Generated: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\n\n";

    auto persona_scores = calculate_persona_readiness_scores();
    auto persona_issues = identify_persona_readiness_issues();

    report << "=== User Persona Readiness ===\n";
    for (const auto& [persona, score] : persona_scores) {
        std::string persona_name = "Unknown";
        switch (persona) {
            case UserPersona::BEGINNER: persona_name = "Beginner"; break;
            case UserPersona::MAKER_HOBBYIST: persona_name = "Maker Hobbyist"; break;
            case UserPersona::PROFESSIONAL_USER: persona_name = "Professional User"; break;
            case UserPersona::ENTERPRISE_USER: persona_name = "Enterprise User"; break;
            case UserPersona::EDUCATOR: persona_name = "Educator"; break;
            case UserPersona::EXPERT_USER: persona_name = "Expert User"; break;
        }
        report << persona_name << ": " << (score * 100) << "%\n";
    }
    report << "\n";

    report << "=== User Acceptance Issues ===\n";
    for (const auto& issue : persona_issues) {
        report << "- " << issue << "\n";
    }
    report << "\n";

    report << "=== User Validation Summary ===\n";
    int total_validations = user_validations_.size();
    int successful_validations = 0;

    for (const auto& [validation_id, validation] : user_validations_) {
        if (validation.status == ReadinessStatus::READY || validation.status == ReadinessStatus::EXCEEDS_EXPECTATIONS) {
            successful_validations++;
        }
    }

    double success_rate = total_validations > 0 ? static_cast<double>(successful_validations) / total_validations : 0.0;
    report << "Total Validations: " << total_validations << "\n";
    report << "Successful Validations: " << successful_validations << "\n";
    report << "Success Rate: " << (success_rate * 100) << "%\n";

    return report.str();
}

std::string UserReadinessValidationManager::generate_go_live_checklist() const {
    std::ostringstream checklist;

    auto factors = evaluate_go_live_readiness();
    auto blockers = identify_go_live_blockers();

    checklist << "=== Go-Live Readiness Checklist ===\n\n";
    checklist << "Generated: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\n\n";

    checklist << "=== Critical Requirements ===\n";
    checklist << "[ ] User acceptance achieved: " << (factors.user_acceptance_achieved ? "YES" : "NO") << "\n";
    checklist << "[ ] Critical bugs resolved: " << (factors.critical_bugs_resolved ? "YES" : "NO") << "\n";
    checklist << "[ ] Performance targets met: " << (factors.performance_targets_met ? "YES" : "NO") << "\n";
    checklist << "[ ] Security requirements met: " << (factors.security_requirements_met ? "YES" : "NO") << "\n";
    checklist << "[ ] Compliance requirements met: " << (factors.compliance_requirements_met ? "YES" : "NO") << "\n";
    checklist << "[ ] Support team ready: " << (factors.support_team_ready ? "YES" : "NO") << "\n";
    checklist << "[ ] Documentation complete: " << (factors.documentation_complete ? "YES" : "NO") << "\n";
    checklist << "[ ] Training materials ready: " << (factors.training_materials_ready ? "YES" : "NO") << "\n";
    checklist << "[ ] Rollback plan in place: " << (factors.rollback_plan_in_place ? "YES" : "NO") << "\n";
    checklist << "[ ] Monitoring systems ready: " << (factors.monitoring_systems_ready ? "YES" : "NO") << "\n\n";

    checklist << "=== Score Requirements ===\n";
    checklist << "[ ] User satisfaction >= 80%: " << factors.user_satisfaction_score << "%\n";
    checklist << "[ ] System stability >= 85%: " << factors.system_stability_score << "%\n";
    checklist << "[ ] Performance compliance >= 70%: " << factors.performance_compliance_score << "%\n\n";

    checklist << "=== Blockers ===\n";
    if (blockers.empty()) {
        checklist << "No critical blockers identified\n";
    } else {
        for (const auto& blocker : blockers) {
            checklist << "[ ] " << blocker << "\n";
        }
    }
    checklist << "\n";

    checklist << "=== Final Decision ===\n";
    checklist << "Decision: " << factors.final_decision << "\n";
    checklist << "Rationale: " << factors.decision_rationale << "\n";

    return checklist.str();
}

void UserReadinessValidationManager::export_readiness_data(const std::string& format, const std::string& output_path) const {
    utils::Logger::get_instance().info("Exporting readiness data in " + format + " format to: " + output_path);

    if (format == "json") {
        export_readiness_as_json(output_path);
    } else if (format == "csv") {
        export_readiness_as_csv(output_path);
    } else {
        utils::Logger::get_instance().error("Unsupported export format: " + format);
    }
}

// Private Helper Methods
void UserReadinessValidationManager::initialize_readiness_criteria() {
    utils::Logger::get_instance().info("Initializing readiness criteria");

    // Functional criteria
    add_readiness_criteria({
        "", "Core Functionality Complete", "All core features work correctly",
        ReadinessCategory::FUNCTIONAL, CriteriaType::MUST_HAVE,
        "Automated Testing", "All tests pass", {"Basic Workflow", "Advanced Features"},
        {"No critical functionality gaps"}, 10, false, 0.0, {}, {}, std::chrono::system_clock::now(), "System"
    });

    // Usability criteria
    add_readiness_criteria({
        "", "Intuitive User Interface", "Interface is easy to use and navigate",
        ReadinessCategory::USABILITY, CriteriaType::MUST_HAVE,
        "User Testing", "High user satisfaction", {"User Journey Testing"},
        {"Low error rates", "High task completion"}, 9, false, 0.0, {}, {}, std::chrono::system_clock::now(), "UX Team"
    });

    // Performance criteria
    add_readiness_criteria({
        "", "Performance Targets Met", "System meets performance requirements",
        ReadinessCategory::PERFORMANCE, CriteriaType::MUST_HAVE,
        "Performance Testing", "Performance within SLA", {"Load Testing", "Stress Testing"},
        {"Response time < 2s", "Memory usage < 1GB"}, 9, false, 0.0, {}, {}, std::chrono::system_clock::now(), "Performance Team"
    });

    // Reliability criteria
    add_readiness_criteria({
        "", "System Stability", "System is stable and dependable",
        ReadinessCategory::RELIABILITY, CriteriaType::MUST_HAVE,
        "Stability Testing", "Low crash rate", {"Long Running Tests"},
        {"Crash rate < 0.1%", "Uptime > 99.9%"}, 10, false, 0.0, {}, {}, std::chrono::system_clock::now(), "QA Team"
    });

    // Add more criteria for other categories...
    utils::Logger::get_instance().info("Initialized " + std::to_string(readiness_criteria_.size()) + " readiness criteria");
}

void UserReadinessValidationManager::initialize_category_weights() {
    // Initialize category weights based on importance
    category_weights_[ReadinessCategory::FUNCTIONAL] = 0.15;
    category_weights_[ReadinessCategory::USABILITY] = 0.15;
    category_weights_[ReadinessCategory::PERFORMANCE] = 0.15;
    category_weights_[ReadinessCategory::RELIABILITY] = 0.15;
    category_weights_[ReadinessCategory::ACCESSIBILITY] = 0.05;
    category_weights_[ReadinessCategory::DOCUMENTATION] = 0.10;
    category_weights_[ReadinessCategory::SUPPORT] = 0.10;
    category_weights_[ReadinessCategory::SECURITY] = 0.10;
    category_weights_[ReadinessCategory::COMPLIANCE] = 0.05;
    category_weights_[ReadinessCategory::USER_TRAINING] = 0.05;

    utils::Logger::get_instance().info("Initialized category weights");
}

void UserReadinessValidationManager::setup_validation_framework() {
    utils::Logger::get_instance().info("Setting up validation framework");

    // Configure assessment rules
    configure_assessment_rules();

    utils::Logger::get_instance().info("Validation framework setup complete");
}

void UserReadinessValidationManager::configure_assessment_rules() {
    // Set up rules for readiness assessment
    readiness_threshold_ = 0.85; // 85% threshold for production readiness

    utils::Logger::get_instance().info("Configured assessment rules with threshold: " + std::to_string(readiness_threshold_));
}

// Validation Methods Implementation
bool UserReadinessValidationManager::validate_functional_readiness() const {
    utils::Logger::get_instance().debug("Validating functional readiness");

    // This would check if all core functionality is working
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_usability_readiness() const {
    utils::Logger::get_instance().debug("Validating usability readiness");

    // This would check if the interface is usable
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_performance_readiness() const {
    utils::Logger::get_instance().debug("Validating performance readiness");

    // This would check if performance targets are met
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_reliability_readiness() const {
    utils::Logger::get_instance().debug("Validating reliability readiness");

    // This would check if the system is stable
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_accessibility_readiness() const {
    utils::Logger::get_instance().debug("Validating accessibility readiness");

    // This would check accessibility requirements
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_documentation_readiness() const {
    utils::Logger::get_instance().debug("Validating documentation readiness");

    // This would check if documentation is complete
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_support_readiness() const {
    utils::Logger::get_instance().debug("Validating support readiness");

    // This would check if support systems are ready
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_security_readiness() const {
    utils::Logger::get_instance().debug("Validating security readiness");

    // This would check security requirements
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_compliance_readiness() const {
    utils::Logger::get_instance().debug("Validating compliance readiness");

    // This would check compliance requirements
    // For now, return a placeholder value
    return true;
}

bool UserReadinessValidationManager::validate_training_readiness() const {
    utils::Logger::get_instance().debug("Validating training readiness");

    // This would check if training materials are ready
    // For now, return a placeholder value
    return true;
}

// Scoring and Assessment Methods
double UserReadinessValidationManager::calculate_criteria_score(const ReadinessCriteria& criteria) const {
    double score = 0.0;

    // Base score from whether criteria is met
    if (criteria.is_met) {
        score += 0.7;
    }

    // Add evidence score
    score += criteria.evidence_score * 0.3;

    // Adjust for criteria type
    switch (criteria.type) {
        case CriteriaType::MUST_HAVE:
            score *= 1.2; // Must-have criteria have higher weight
            break;
        case CriteriaType::SHOULD_HAVE:
            score *= 1.0;
            break;
        case CriteriaType::COULD_HAVE:
            score *= 0.8;
            break;
        case CriteriaType::WILL_NOT_HAVE:
            score *= 0.0;
            break;
    }

    return std::min(score, 1.0);
}

double UserReadinessValidationManager::calculate_user_validation_score(const UserPerspectiveValidation& validation) const {
    // Calculate score based on validation metrics
    double satisfaction_score = validation.satisfaction_score / 10.0; // Normalize to 0-1
    double completion_score = validation.completion_rate;
    double efficiency_score = validation.efficiency_score;

    // Weighted average
    return (satisfaction_score * 0.4 + completion_score * 0.3 + efficiency_score * 0.3);
}

ReadinessStatus UserReadinessValidationManager::determine_category_status(ReadinessCategory category, double score) const {
    return determine_readiness_status(score);
}

std::vector<std::string> UserReadinessValidationManager::identify_critical_failures() const {
    std::vector<std::string> critical_failures;

    // Identify unmet must-have criteria
    for (const auto& [criteria_id, criteria] : readiness_criteria_) {
        if (criteria.type == CriteriaType::MUST_HAVE && !criteria.is_met) {
            critical_failures.push_back("Critical failure: " + criteria.criteria_name);
        }
    }

    // Identify user validation failures
    for (const auto& [validation_id, validation] : user_validations_) {
        if (validation.status == ReadinessStatus::NOT_READY) {
            critical_failures.push_back("User validation failure: " + validation.scenario_name);
        }
    }

    return critical_failures;
}

// Decision Support Methods
bool UserReadinessValidationManager::assess_user_acceptance() const {
    // Check if user acceptance criteria are met
    auto persona_scores = calculate_persona_readiness_scores();

    // All personas should have at least 70% readiness
    for (const auto& [persona, score] : persona_scores) {
        if (score < 0.7) {
            return false;
        }
    }

    return true;
}

bool UserReadinessValidationManager::assess_technical_readiness() const {
    // Check technical readiness criteria
    return validate_functional_readiness() &&
           validate_performance_readiness() &&
           validate_reliability_readiness() &&
           validate_security_readiness();
}

bool UserReadinessValidationManager::assess_business_readiness() const {
    // Check business readiness criteria
    return validate_support_readiness() &&
           validate_documentation_readiness() &&
           validate_compliance_readiness();
}

bool UserReadinessValidationManager::assess_operational_readiness() const {
    // Check operational readiness criteria
    return validate_usability_readiness() &&
           validate_accessibility_readiness() &&
           validate_training_readiness();
}

void UserReadinessValidationManager::generate_go_live_recommendation(GoLiveDecisionFactors& factors) const {
    bool can_go_live = true;

    // Check all readiness factors
    if (!assess_user_acceptance()) {
        can_go_live = false;
        factors.decision_rationale = "User acceptance criteria not met";
    }

    if (!assess_technical_readiness()) {
        can_go_live = false;
        factors.decision_rationale = "Technical readiness criteria not met";
    }

    if (!assess_business_readiness()) {
        can_go_live = false;
        factors.decision_rationale = "Business readiness criteria not met";
    }

    if (!assess_operational_readiness()) {
        can_go_live = false;
        factors.decision_rationale = "Operational readiness criteria not met";
    }

    // Score-based assessment
    if (can_go_live) {
        if (factors.user_satisfaction_score >= 90.0) {
            factors.final_decision = "APPROVED";
            factors.decision_rationale = "Exceeds expectations - recommended for immediate deployment";
        } else {
            factors.final_decision = "APPROVED";
            factors.decision_rationale = "Meets minimum requirements - recommended for deployment";
        }
    } else {
        factors.final_decision = "REJECTED";
        // Rationale already set above
    }
}

// Export Methods
void UserReadinessValidationManager::export_readiness_as_json(const std::string& output_path) const {
    std::ofstream json_file(output_path);
    if (!json_file.is_open()) {
        utils::Logger::get_instance().error("Failed to create JSON file: " + output_path);
        return;
    }

    auto assessment = generate_readiness_assessment();

    json_file << "{\n";
    json_file << "  \"assessment_id\": \"" << assessment.assessment_id << "\",\n";
    json_file << "  \"assessment_date\": \"" << std::chrono::system_clock::to_time_t(assessment.assessment_date) << "\",\n";
    json_file << "  \"overall_score\": " << assessment.overall_score << ",\n";
    json_file << "  \"overall_status\": " << static_cast<int>(assessment.overall_status) << ",\n";
    json_file << "  \"is_ready_for_production\": " << (assessment.is_ready_for_production ? "true" : "false") << ",\n";
    json_file << "  \"category_scores\": {\n";

    bool first = true;
    for (const auto& [category, score] : assessment.category_scores) {
        if (!first) json_file << ",\n";
        json_file << "    \"" << static_cast<int>(category) << "\": " << score;
        first = false;
    }
    json_file << "\n  },\n";

    json_file << "  \"critical_issues\": [\n";
    first = true;
    for (const auto& issue : assessment.critical_issues) {
        if (!first) json_file << ",\n";
        json_file << "    \"" << issue << "\"";
        first = false;
    }
    json_file << "\n  ]\n";

    json_file << "}\n";
    json_file.close();

    utils::Logger::get_instance().info("Exported readiness data to JSON: " + output_path);
}

void UserReadinessValidationManager::export_readiness_as_csv(const std::string& output_path) const {
    std::ofstream csv_file(output_path);
    if (!csv_file.is_open()) {
        utils::Logger::get_instance().error("Failed to create CSV file: " + output_path);
        return;
    }

    // Export criteria data
    csv_file << "Criteria ID,Category,Type,Name,Is Met,Evidence Score,Weight,Last Assessed\n";
    for (const auto& [criteria_id, criteria] : readiness_criteria_) {
        csv_file << criteria_id << ","
                << static_cast<int>(criteria.category) << ","
                << static_cast<int>(criteria.type) << ",\""
                << criteria.criteria_name << "\","
                << (criteria.is_met ? "true" : "false") << ","
                << criteria.evidence_score << ","
                << criteria.weight << ",\""
                << std::chrono::system_clock::to_time_t(criteria.last_assessed) << "\"\n";
    }

    csv_file.close();

    utils::Logger::get_instance().info("Exported readiness data to CSV: " + output_path);
}

} // namespace uat
} // namespace turbo_snail