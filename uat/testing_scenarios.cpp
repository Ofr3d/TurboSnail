/**
 * @file testing_scenarios.cpp
 * @brief Implementation of comprehensive testing scenarios for TurboSnail UAT
 *
 * This file implements detailed user testing scenarios covering first-time onboarding,
 * common workflows, advanced features, and edge cases across different user personas.
 */

#include "testing_scenarios.hpp"
#include "utils/logging.hpp"
#include <algorithm>
#include <chrono>
#include <sstream>
#include <random>

namespace turbo_snail {
namespace uat {

TestingScenarioManager::TestingScenarioManager() {
    utils::Logger::get_instance().info("Initializing Testing Scenario Manager");

    // Initialize all scenario categories
    initialize_onboarding_scenarios();
    initialize_basic_workflow_scenarios();
    initialize_advanced_feature_scenarios();
    initialize_multi_material_scenarios();
    initialize_batch_production_scenarios();
    initialize_error_handling_scenarios();
    initialize_performance_scenarios();
    initialize_accessibility_scenarios();
    initialize_integration_scenarios();
    initialize_enterprise_scenarios();
    initialize_educational_scenarios();

    utils::Logger::get_instance().info("Initialized " + std::to_string(scenarios_.size()) + " testing scenarios");
}

TestingScenarioManager::~TestingScenarioManager() {
    utils::Logger::get_instance().info("Shutting down Testing Scenario Manager");
}

// Scenario Discovery and Selection
std::vector<DetailedTestingScenario> TestingScenarioManager::get_all_scenarios() const {
    std::vector<DetailedTestingScenario> all_scenarios;
    for (const auto& [id, scenario] : scenarios_) {
        all_scenarios.push_back(scenario);
    }
    return all_scenarios;
}

std::vector<DetailedTestingScenario> TestingScenarioManager::get_scenarios_by_category(ScenarioCategory category) const {
    std::vector<DetailedTestingScenario> category_scenarios;
    for (const auto& [id, scenario] : scenarios_) {
        if (scenario.category == category) {
            category_scenarios.push_back(scenario);
        }
    }
    return category_scenarios;
}

std::vector<DetailedTestingScenario> TestingScenarioManager::get_scenarios_by_persona(UserPersona persona) const {
    std::vector<DetailedTestingScenario> persona_scenarios;
    for (const auto& [id, scenario] : scenarios_) {
        if (scenario.target_persona == persona) {
            persona_scenarios.push_back(scenario);
        }
    }
    return persona_scenarios;
}

std::vector<DetailedTestingScenario> TestingScenarioManager::get_scenarios_by_difficulty(ScenarioDifficulty difficulty) const {
    std::vector<DetailedTestingScenario> difficulty_scenarios;
    for (const auto& [id, scenario] : scenarios_) {
        if (scenario.difficulty == difficulty) {
            difficulty_scenarios.push_back(scenario);
        }
    }
    return difficulty_scenarios;
}

DetailedTestingScenario TestingScenarioManager::get_scenario(const std::string& scenario_id) const {
    auto it = scenarios_.find(scenario_id);
    if (it != scenarios_.end()) {
        return it->second;
    }

    utils::Logger::get_instance().warning("Scenario not found: " + scenario_id);
    return DetailedTestingScenario{};
}

// Scenario Execution
bool TestingScenarioManager::execute_scenario(const std::string& session_id, const std::string& scenario_id) {
    auto scenario = get_scenario(scenario_id);
    if (scenario.scenario_id.empty()) {
        utils::Logger::get_instance().error("Cannot execute scenario - invalid scenario_id: " + scenario_id);
        return false;
    }

    utils::Logger::get_instance().info("Executing scenario: " + scenario.name + " for session: " + session_id);

    // Validate prerequisites
    if (!validate_scenario_prerequisites(scenario)) {
        utils::Logger::get_instance().warning("Scenario prerequisites not met: " + scenario_id);
        return false;
    }

    // Start scenario timer
    auto start_time = std::chrono::system_clock::now();

    // In a real implementation, this would:
    // 1. Guide the user through the scenario steps
    // 2. Collect metrics at each step
    // 3. Validate completion criteria
    // 4. Handle errors and provide guidance

    // For now, simulate scenario execution
    utils::Logger::get_instance().info("Scenario execution simulation completed: " + scenario_id);

    auto end_time = std::chrono::system_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
    utils::Logger::get_instance().debug("Scenario execution time: " + std::to_string(duration.count()) + " seconds");

    return true;
}

bool TestingScenarioManager::validate_scenario_completion(const std::string& session_id, const std::string& scenario_id) {
    auto scenario = get_scenario(scenario_id);
    if (scenario.scenario_id.empty()) {
        return false;
    }

    utils::Logger::get_instance().info("Validating scenario completion: " + scenario.name);

    // Check must-pass criteria
    for (const auto& criteria : scenario.must_pass_criteria) {
        // In a real implementation, this would validate actual completion
        utils::Logger::get_instance().debug("Validating criteria: " + criteria);
    }

    // Calculate completion score
    int total_criteria = scenario.must_pass_criteria.size() + scenario.should_pass_criteria.size();
    int passed_criteria = scenario.must_pass_criteria.size(); // Assume must-pass criteria pass

    for (const auto& criteria : scenario.should_pass_criteria) {
        // In a real implementation, check actual completion
        passed_criteria++;
    }

    double completion_rate = total_criteria > 0 ? static_cast<double>(passed_criteria) / total_criteria : 0.0;
    bool scenario_completed = completion_rate >= 0.8; // 80% threshold

    utils::Logger::get_instance().info("Scenario validation result: " + scenario.name + " - " +
                                     std::to_string(completion_rate * 100) + "% completion, " +
                                     (scenario_completed ? "PASSED" : "FAILED"));

    return scenario_completed;
}

std::map<std::string, bool> TestingScenarioManager::get_scenario_results(const std::string& session_id) const {
    std::map<std::string, bool> results;

    // In a real implementation, this would query the database for scenario results
    // For now, return empty results
    utils::Logger::get_instance().debug("Getting scenario results for session: " + session_id);

    return results;
}

// Scenario Customization
DetailedTestingScenario TestingScenarioManager::customize_scenario(const std::string& scenario_id,
                                                                 const std::map<std::string, std::string>& customizations) {
    auto scenario = get_scenario(scenario_id);
    if (scenario.scenario_id.empty()) {
        return DetailedTestingScenario{};
    }

    utils::Logger::get_instance().info("Customizing scenario: " + scenario.name);

    // Apply customizations
    for (const auto& [key, value] : customizations) {
        if (key == "name") {
            scenario.name = value;
        } else if (key == "description") {
            scenario.description = value;
        } else if (key == "duration") {
            try {
                scenario.estimated_duration_minutes = std::stoi(value);
            } catch (...) {
                utils::Logger::get_instance().warning("Invalid duration value: " + value);
            }
        }
        // Add more customization options as needed
    }

    // Generate new scenario ID
    scenario.scenario_id = scenario.scenario_id + "_custom_" + std::to_string(rand() % 1000);

    utils::Logger::get_instance().info("Created customized scenario: " + scenario.scenario_id);
    return scenario;
}

std::vector<DetailedTestingScenario> TestingScenarioManager::generate_persona_specific_scenarios(UserPersona persona) const {
    std::vector<DetailedTestingScenario> persona_scenarios;

    // Start with base scenarios for this persona
    auto base_scenarios = get_scenarios_by_persona(persona);

    // Generate additional persona-specific scenarios
    switch (persona) {
        case UserPersona::BEGINNER: {
            // Add simplified versions of complex scenarios
            for (const auto& scenario : get_scenarios_by_category(ScenarioCategory::BASIC_WORKFLOW)) {
                if (scenario.difficulty == ScenarioDifficulty::BEGINNER) {
                    persona_scenarios.push_back(scenario);
                }
            }
            break;
        }
        case UserPersona::EXPERT_USER: {
            // Add advanced scenarios with expert-level challenges
            for (const auto& scenario : get_scenarios_by_category(ScenarioCategory::ADVANCED_FEATURES)) {
                if (scenario.difficulty == ScenarioDifficulty::EXPERT) {
                    persona_scenarios.push_back(scenario);
                }
            }
            break;
        }
        case UserPersona::ENTERPRISE_USER: {
            // Add enterprise-specific scenarios
            for (const auto& scenario : get_scenarios_by_category(ScenarioCategory::ENTERPRISE)) {
                persona_scenarios.push_back(scenario);
            }
            break;
        }
        default:
            // Use base scenarios for other personas
            persona_scenarios = base_scenarios;
            break;
    }

    utils::Logger::get_instance().info("Generated " + std::to_string(persona_scenarios.size()) +
                                     " scenarios for persona: " + std::to_string(static_cast<int>(persona)));
    return persona_scenarios;
}

// Scenario Analytics
std::map<std::string, double> TestingScenarioManager::calculate_scenario_success_rates() const {
    std::map<std::string, double> success_rates;

    // In a real implementation, this would query actual execution data
    // For now, return simulated data
    for (const auto& [id, scenario] : scenarios_) {
        // Simulate success rates based on difficulty
        double base_success_rate = 1.0;
        switch (scenario.difficulty) {
            case ScenarioDifficulty::BEGINNER:
                base_success_rate = 0.95;
                break;
            case ScenarioDifficulty::INTERMEDIATE:
                base_success_rate = 0.85;
                break;
            case ScenarioDifficulty::ADVANCED:
                base_success_rate = 0.70;
                break;
            case ScenarioDifficulty::EXPERT:
                base_success_rate = 0.55;
                break;
        }

        success_rates[id] = base_success_rate;
    }

    return success_rates;
}

std::vector<std::string> TestingScenarioManager::identify_problematic_scenarios() const {
    std::vector<std::string> problematic_scenarios;
    auto success_rates = calculate_scenario_success_rates();

    for (const auto& [scenario_id, success_rate] : success_rates) {
        if (success_rate < 0.6) { // Less than 60% success rate
            problematic_scenarios.push_back(scenario_id + " (" + std::to_string(success_rate * 100) + "%)");
        }
    }

    return problematic_scenarios;
}

std::vector<std::string> TestingScenarioManager::recommend_scenario_improvements() const {
    std::vector<std::string> recommendations;
    auto problematic_scenarios = identify_problematic_scenarios();

    if (!problematic_scenarios.empty()) {
        recommendations.push_back("Focus on improving scenarios with low success rates:");
        for (const auto& scenario : problematic_scenarios) {
            recommendations.push_back("  - " + scenario);
        }
        recommendations.push_back("");
    }

    // General recommendations
    recommendations.push_back("General scenario improvements:");
    recommendations.push_back("- Add more detailed step-by-step guidance");
    recommendations.push_back("- Improve prerequisite validation");
    recommendations.push_back("- Enhance error handling and recovery");
    recommendations.push_back("- Add alternative paths for different user approaches");
    recommendations.push_back("- Include more realistic test data");

    return recommendations;
}

// Helper Methods
std::string TestingScenarioManager::generate_scenario_id(ScenarioCategory category, const std::string& name) const {
    std::string category_prefix;
    switch (category) {
        case ScenarioCategory::ONBOARDING: category_prefix = "onboard"; break;
        case ScenarioCategory::BASIC_WORKFLOW: category_prefix = "basic"; break;
        case ScenarioCategory::ADVANCED_FEATURES: category_prefix = "advanced"; break;
        case ScenarioCategory::MULTI_MATERIAL: category_prefix = "multi"; break;
        case ScenarioCategory::BATCH_PRODUCTION: category_prefix = "batch"; break;
        case ScenarioCategory::ERROR_HANDLING: category_prefix = "error"; break;
        case ScenarioCategory::PERFORMANCE_TESTING: category_prefix = "perf"; break;
        case ScenarioCategory::ACCESSIBILITY: category_prefix = "a11y"; break;
        case ScenarioCategory::INTEGRATION: category_prefix = "integ"; break;
        case ScenarioCategory::ENTERPRISE: category_prefix = "enterprise"; break;
        case ScenarioCategory::EDUCATIONAL: category_prefix = "edu"; break;
    }

    // Create a simplified name by removing spaces and special characters
    std::string simplified_name = name;
    std::replace(simplified_name.begin(), simplified_name.end(), ' ', '_');
    std::replace(simplified_name.begin(), simplified_name.end(), '-', '_');

    return category_prefix + "_" + simplified_name + "_" + std::to_string(rand() % 1000);
}

bool TestingScenarioManager::validate_scenario_prerequisites(const DetailedTestingScenario& scenario) const {
    // Validate system requirements
    for (const auto& requirement : scenario.system_requirements) {
        // In a real implementation, check actual system capabilities
        utils::Logger::get_instance().debug("Validating system requirement: " + requirement);
    }

    // Validate user skills
    for (const auto& skill : scenario.user_skills_required) {
        // In a real implementation, check user's actual skills
        utils::Logger::get_instance().debug("Validating user skill: " + skill);
    }

    // Validate test data availability
    for (const auto& data : scenario.test_data_needed) {
        // In a real implementation, check if test data exists
        utils::Logger::get_instance().debug("Validating test data: " + data);
    }

    return true; // Assume all prerequisites are met for now
}

std::vector<std::string> TestingScenarioManager::get_required_test_data(const DetailedTestingScenario& scenario) const {
    return scenario.test_data_needed;
}

// Scenario Category Initializers
void TestingScenarioManager::initialize_onboarding_scenarios() {
    utils::Logger::get_instance().info("Initializing onboarding scenarios");

    // First-time user onboarding scenario
    DetailedTestingScenario first_time_onboarding;
    first_time_onboarding.scenario_id = generate_scenario_id(ScenarioCategory::ONBOARDING, "first_time_onboarding");
    first_time_onboarding.name = "First-Time User Onboarding";
    first_time_onboarding.description = "New user's first experience with TurboSnail from installation to first print";
    first_time_onboarding.category = ScenarioCategory::ONBOARDING;
    first_time_onboarding.difficulty = ScenarioDifficulty::BEGINNER;
    first_time_onboarding.target_persona = UserPersona::BEGINNER;
    first_time_onboarding.estimated_duration_minutes = 15;

    first_time_onboarding.system_requirements = {
        "TurboSnail installed",
        "Internet connection for initial setup",
        "3D printer connected or configured"
    };

    first_time_onboarding.user_skills_required = {
        "Basic computer literacy",
        "Familiarity with 3D printing concepts",
        "Ability to follow step-by-step instructions"
    };

    first_time_onboarding.test_data_needed = {
        "Sample STL files",
        "Test G-code files",
        "Configuration templates"
    };

    first_time_onboarding.setup_steps = {
        "Launch TurboSnail application",
        "Complete initial setup wizard",
        "Configure printer connection",
        "Select default material profile"
    };

    first_time_onboarding.execution_steps = {
        "Import sample STL file",
        "View model in 3D preview",
        "Apply basic slicing settings",
        "Slice the model",
        "Preview generated G-code",
        "Export G-code to printer",
        "Monitor print progress",
        "Complete first print"
    };

    first_time_onboarding.cleanup_steps = {
        "Save configuration",
        "Exit application",
        "Document successful completion"
    };

    first_time_onboarding.must_pass_criteria = {
        "Application launches without errors",
        "Setup wizard completes successfully",
        "Model imports and displays correctly",
        "Basic slicing settings apply",
        "G-code generates successfully",
        "File exports without errors"
    };

    first_time_onboarding.should_pass_criteria = {
        "User completes all steps within estimated time",
        "User reports positive experience",
        "No help documentation required",
        "First print is successful"
    };

    first_time_onboarding.could_pass_criteria = {
        "User explores additional features",
        "User saves custom settings",
        "User shares feedback on experience"
    };

    first_time_onboarding.critical_failures = {
        "Application fails to launch",
        "Setup wizard crashes",
        "Model import fails",
        "Slicing produces errors",
        "G-code export fails"
    };

    first_time_onboarding.non_critical_failures = {
        "Setup takes longer than expected",
        "User requires help with basic steps",
        "Minor UI confusion",
        "Settings need adjustment"
    };

    first_time_onboarding.metrics_to_collect = {
        "Time to complete setup wizard",
        "Time to first successful slice",
        "Number of help requests",
        "User satisfaction rating",
        "Error count during process"
    };

    first_time_onboarding.user_feedback_points = {
        "After setup wizard completion",
        "After first model import",
        "After first slice",
        "After first print"
    };

    first_time_onboarding.observation_points = {
        "User's interaction with setup wizard",
        "Navigation through interface",
        "Response to error messages",
        "Overall engagement and confidence"
    };

    first_time_onboarding.primary_success_outcome = "User successfully completes first print workflow with positive experience";
    first_time_onboarding.secondary_outcomes = {
        "User understands basic interface",
        "User can navigate key features",
        "User feels confident to continue"
    };

    first_time_onboarding.alternative_paths = {
        "User skips setup wizard and configures manually",
        "User imports different file format",
        "User experiments with advanced settings"
    };

    first_time_onboarding.special_considerations = {
        "Provide clear guidance for beginners",
        "Minimize technical jargon",
        "Include helpful tooltips",
        "Offer context-sensitive help"
    };

    first_time_onboarding.common_mistakes = {
        "Incorrect printer configuration",
        "Wrong material selection",
        "Inappropriate print settings",
        "File save location confusion"
    };

    first_time_onboarding.troubleshooting_steps = {
        "Verify printer connection",
        "Check file format compatibility",
        "Validate print settings",
        "Review system requirements"
    };

    scenarios_[first_time_onboarding.scenario_id] = first_time_onboarding;

    // Quick start scenario for returning users
    DetailedTestingScenario quick_start;
    quick_start.scenario_id = generate_scenario_id(ScenarioCategory::ONBOARDING, "quick_start");
    quick_start.name = "Quick Start for Returning Users";
    quick_start.description = "Experienced users quickly accessing core functionality";
    quick_start.category = ScenarioCategory::ONBOARDING;
    quick_start.difficulty = ScenarioDifficulty::INTERMEDIATE;
    quick_start.target_persona = UserPersona::EXPERT_USER;
    quick_start.estimated_duration_minutes = 5;

    quick_start.system_requirements = {
        "TurboSnail installed and configured",
        "Existing printer profiles",
        "Previous experience with slicing software"
    };

    quick_start.user_skills_required = {
        "Experience with 3D printing",
        "Familiarity with slicing concepts",
        "Understanding of print parameters"
    };

    quick_start.test_data_needed = {
        "User's own model files",
        "Existing configuration files"
    };

    quick_start.setup_steps = {
        "Launch TurboSnail",
        "Select printer profile",
        "Choose material settings"
    };

    quick_start.execution_steps = {
        "Import model file",
        "Apply known good settings",
        "Slice model",
        "Export G-code"
    };

    quick_start.cleanup_steps = {
        "Save settings if modified",
        "Exit application"
    };

    quick_start.must_pass_criteria = {
        "Application launches quickly",
        "Model imports without issues",
        "Settings apply correctly",
        "Slicing completes successfully"
    };

    quick_start.should_pass_criteria = {
        "Process completes in under 5 minutes",
        "No errors encountered",
        "User finds interface intuitive"
    };

    quick_start.critical_failures = {
        "Application fails to launch",
        "Model import fails",
        "Slicing errors",
        "Export failures"
    };

    quick_start.metrics_to_collect = {
        "Time to launch",
        "Time to complete workflow",
        "Click count",
        "Navigation efficiency"
    };

    quick_start.primary_success_outcome = "Experienced user quickly accesses core functionality without issues";

    scenarios_[quick_start.scenario_id] = quick_start;

    utils::Logger::get_instance().info("Initialized onboarding scenarios");
}

void TestingScenarioManager::initialize_basic_workflow_scenarios() {
    utils::Logger::get_instance().info("Initializing basic workflow scenarios");

    // Basic STL to G-code workflow
    DetailedTestingScenario basic_stl_workflow;
    basic_stl_workflow.scenario_id = generate_scenario_id(ScenarioCategory::BASIC_WORKFLOW, "basic_stl_workflow");
    basic_stl_workflow.name = "Basic STL to G-code Workflow";
    basic_stl_workflow.description = "Standard workflow from STL import to G-code export for hobbyist users";
    basic_stl_workflow.category = ScenarioCategory::BASIC_WORKFLOW;
    basic_stl_workflow.difficulty = ScenarioDifficulty::BEGINNER;
    basic_stl_workflow.target_persona = UserPersona::MAKER_HOBBYIST;
    basic_stl_workflow.estimated_duration_minutes = 10;

    basic_stl_workflow.system_requirements = {
        "TurboSnail installed",
        "3D printer configured",
        "STL file available"
    };

    basic_stl_workflow.user_skills_required = {
        "Basic computer literacy",
        "Understanding of 3D printing basics",
        "File management skills"
    };

    basic_stl_workflow.test_data_needed = {
        "Sample STL files",
        "Test printer profiles",
        "Material configuration files"
    };

    basic_stl_workflow.setup_steps = {
        "Launch TurboSnail",
        "Verify printer configuration",
        "Select appropriate material profile"
    };

    basic_stl_workflow.execution_steps = {
        "Import STL file via file browser",
        "View model in 3D preview",
        "Position and orient model on build plate",
        "Configure basic settings (layer height, infill)",
        "Select print quality preset",
        "Slice the model",
        "Review layer preview",
        "Export G-code file",
        "Save project file"
    };

    basic_stl_workflow.cleanup_steps = {
        "Verify exported file",
        "Close application",
        "Document successful completion"
    };

    basic_stl_workflow.must_pass_criteria = {
        "STL file imports successfully",
        "Model displays correctly in 3D view",
        "Basic settings configuration works",
        "Slicing completes without errors",
        "G-code exports correctly",
        "File is printable"
    };

    basic_stl_workflow.should_pass_criteria = {
        "User completes workflow independently",
        "Process completes within time estimate",
        "No help documentation required",
        "User reports positive experience"
    };

    basic_stl_workflow.critical_failures = {
        "STL import fails",
        "Model does not display",
        "Slicing crashes application",
        "G-code export fails",
        "Output file is corrupted"
    };

    basic_stl_workflow.non_critical_failures = {
        "Model positioning issues",
        "Settings confusion",
        "Minor UI navigation problems",
        "Process takes longer than expected"
    };

    basic_stl_workflow.metrics_to_collect = {
        "Time to import model",
        "Time to configure settings",
        "Slicing time",
        "Total workflow time",
        "Number of clicks",
        "Error count"
    };

    basic_stl_workflow.primary_success_outcome = "User successfully converts STL to printable G-code with basic settings";

    scenarios_[basic_stl_workflow.scenario_id] = basic_stl_workflow;

    // Multi-format import workflow
    DetailedTestingScenario multi_format_workflow;
    multi_format_workflow.scenario_id = generate_scenario_id(ScenarioCategory::BASIC_WORKFLOW, "multi_format_workflow");
    multi_format_workflow.name = "Multi-Format Import Workflow";
    multi_format_workflow.description = "Import and process different 3D model formats (STL, OBJ, 3MF, PLY)";
    multi_format_workflow.category = ScenarioCategory::BASIC_WORKFLOW;
    multi_format_workflow.difficulty = ScenarioDifficulty::INTERMEDIATE;
    multi_format_workflow.target_persona = UserPersona::PROFESSIONAL_USER;
    multi_format_workflow.estimated_duration_minutes = 15;

    multi_format_workflow.system_requirements = {
        "TurboSnail installed",
        "Various 3D model files available",
        "Printer configured for multiple materials"
    };

    multi_format_workflow.user_skills_required = {
        "Experience with different 3D file formats",
        "Understanding of format-specific features",
        "Basic troubleshooting skills"
    };

    multi_format_workflow.test_data_needed = {
        "STL files",
        "OBJ files with textures",
        "3MF files with metadata",
        "PLY files",
        "STEP files (if supported)"
    };

    multi_format_workflow.setup_steps = {
        "Launch TurboSnail",
        "Prepare test files",
        "Verify format support"
    };

    multi_format_workflow.execution_steps = {
        "Import STL file and process",
        "Import OBJ file with textures",
        "Import 3MF file with settings",
        "Import PLY file",
        "Compare format features",
        "Process each format to G-code",
        "Validate output quality"
    };

    multi_format_workflow.cleanup_steps = {
        "Export test results",
        "Document format performance",
        "Clean up test files"
    };

    multi_format_workflow.must_pass_criteria = {
        "All supported formats import successfully",
        "Format-specific features are preserved",
        "All formats produce valid G-code",
        "No data loss during conversion",
        "Performance meets expectations"
    };

    multi_format_workflow.primary_success_outcome = "User can successfully import and process multiple 3D file formats";

    scenarios_[multi_format_workflow.scenario_id] = multi_format_workflow;

    utils::Logger::get_instance().info("Initialized basic workflow scenarios");
}

void TestingScenarioManager::initialize_advanced_feature_scenarios() {
    utils::Logger::get_instance().info("Initializing advanced feature scenarios");

    // AI orientation optimization scenario
    DetailedTestingScenario ai_orientation_scenario;
    ai_orientation_scenario.scenario_id = generate_scenario_id(ScenarioCategory::ADVANCED_FEATURES, "ai_orientation");
    ai_orientation_scenario.name = "AI-Powered Orientation Optimization";
    ai_orientation_scenario.description = "Using AI algorithms to optimize model orientation for print quality and efficiency";
    ai_orientation_scenario.category = ScenarioCategory::ADVANCED_FEATURES;
    ai_orientation_scenario.difficulty = ScenarioDifficulty::ADVANCED;
    ai_orientation_scenario.target_persona = UserPersona::EXPERT_USER;
    ai_orientation_scenario.estimated_duration_minutes = 20;

    ai_orientation_scenario.system_requirements = {
        "TurboSnail with AI features",
        "GPU acceleration available",
        "Complex test models"
    };

    ai_orientation_scenario.user_skills_required = {
        "Understanding of print orientation principles",
        "Experience with optimization algorithms",
        "Ability to interpret AI recommendations"
    };

    ai_orientation_scenario.test_data_needed = {
        "Complex models with overhangs",
        "Models requiring support optimization",
        "Quality benchmark models"
    };

    ai_orientation_scenario.setup_steps = {
        "Launch TurboSnail",
        "Enable AI features",
        "Load complex test model"
    };

    ai_orientation_scenario.execution_steps = {
        "Analyze model geometry",
        "Run AI orientation analysis",
        "Review optimization candidates",
        "Compare orientation metrics",
        "Select optimal orientation",
        "Generate supports automatically",
        "Validate quality improvements",
        "Export optimized G-code"
    };

    ai_orientation_scenario.cleanup_steps = {
        "Save optimization results",
        "Document performance metrics",
        "Export analysis report"
    };

    ai_orientation_scenario.must_pass_criteria = {
        "AI analysis completes successfully",
        "Multiple orientation candidates generated",
        "Optimization metrics are reasonable",
        "Selected orientation improves quality",
        "Automatic support generation works",
        "Final G-code shows improvements"
    };

    ai_orientation_scenario.should_pass_criteria = {
        "Analysis completes within time limit",
        "User understands AI recommendations",
        "Quality improvements are measurable",
        "Process is user-friendly"
    };

    ai_orientation_scenario.critical_failures = {
        "AI analysis fails to run",
        "No valid orientations found",
        "Application crashes during analysis",
        "Output quality is worse than input",
        "Support generation fails"
    };

    ai_orientation_scenario.metrics_to_collect = {
        "AI analysis time",
        "Number of orientation candidates",
        "Quality improvement metrics",
        "Support material reduction",
        "Print time optimization",
        "User satisfaction with recommendations"
    };

    ai_orientation_scenario.primary_success_outcome = "AI optimization significantly improves print quality and efficiency";

    scenarios_[ai_orientation_scenario.scenario_id] = ai_orientation_scenario;

    // Advanced infill patterns scenario
    DetailedTestingScenario advanced_infill_scenario;
    advanced_infill_scenario.scenario_id = generate_scenario_id(ScenarioCategory::ADVANCED_FEATURES, "advanced_infill");
    advanced_infill_scenario.name = "Advanced Infill Pattern Optimization";
    advanced_infill_scenario.description = "Exploring and optimizing advanced infill patterns for strength and efficiency";
    advanced_infill_scenario.category = ScenarioCategory::ADVANCED_FEATURES;
    advanced_infill_scenario.difficulty = ScenarioDifficulty::ADVANCED;
    advanced_infill_scenario.target_persona = UserPersona::PROFESSIONAL_USER;
    advanced_infill_scenario.estimated_duration_minutes = 25;

    advanced_infill_scenario.system_requirements = {
        "TurboSnail with advanced infill",
        "Computational resources for complex patterns",
        "Test models for strength validation"
    };

    advanced_infill_scenario.user_skills_required = {
        "Understanding of infill mechanics",
        "Knowledge of material properties",
        "Experience with structural optimization"
    };

    advanced_infill_scenario.test_data_needed = {
        "Mechanical test models",
        "Strength validation models",
        "Different material profiles"
    };

    advanced_infill_scenario.setup_steps = {
        "Launch TurboSnail",
        "Load structural test models",
        "Configure material properties"
    };

    advanced_infill_scenario.execution_steps = {
        "Test traditional infill patterns",
        "Experiment with gyroid infill",
        "Try honeycomb variations",
        "Test adaptive infill algorithms",
        "Compare strength-to-weight ratios",
        "Analyze print time implications",
        "Validate structural integrity",
        "Optimize for specific use cases"
    };

    advanced_infill_scenario.cleanup_steps = {
        "Document performance metrics",
        "Export optimization results",
        "Save best configurations"
    };

    advanced_infill_scenario.must_pass_criteria = {
        "All infill patterns generate correctly",
        "Advanced patterns show benefits",
        "Strength improvements measurable",
        "Print times remain reasonable",
        "No crashes or errors"
    };

    advanced_infill_scenario.primary_success_outcome = "Advanced infill patterns provide measurable improvements over traditional methods";

    scenarios_[advanced_infill_scenario.scenario_id] = advanced_infill_scenario;

    utils::Logger::get_instance().info("Initialized advanced feature scenarios");
}

void TestingScenarioManager::initialize_multi_material_scenarios() {
    utils::Logger::get_instance().info("Initializing multi-material scenarios");

    // AMS/MMU setup and usage scenario
    DetailedTestingScenario multi_material_setup;
    multi_material_setup.scenario_id = generate_scenario_id(ScenarioCategory::MULTI_MATERIAL, "ams_mmu_setup");
    multi_material_setup.name = "Multi-Material System Setup and Usage";
    multi_material_setup.description = "Configuring and using AMS/MMU systems for multi-material printing";
    multi_material_setup.category = ScenarioCategory::MULTI_MATERIAL;
    multi_material_setup.difficulty = ScenarioDifficulty::ADVANCED;
    multi_material_setup.target_persona = UserPersona::PROFESSIONAL_USER;
    multi_material_setup.estimated_duration_minutes = 30;

    multi_material_setup.system_requirements = {
        "Multi-material printer with AMS/MMU",
        "Multiple filament types",
        "TurboSnail with multi-material support"
    };

    multi_material_setup.user_skills_required = {
        "Experience with multi-material printing",
        "Understanding of AMS/MMU systems",
        "Color theory and material knowledge"
    };

    multi_material_setup.test_data_needed = {
        "Multi-material models",
        "AMS/MMU configuration files",
        "Material calibration models"
    };

    multi_material_setup.setup_steps = {
        "Configure AMS/MMU hardware",
        "Set up material slots",
        "Calibrate material changes",
        "Configure purge settings"
    };

    multi_material_setup.execution_steps = {
        "Load multi-material model",
        "Assign materials to model parts",
        "Configure transition settings",
        "Set up purge tower",
        "Optimize material changes",
        "Slice multi-material model",
        "Preview material changes",
        "Export and print"
    };

    multi_material_setup.cleanup_steps = {
        "Document successful configurations",
        "Save material profiles",
        "Clean AMS/MMU system"
    };

    multi_material_setup.must_pass_criteria = {
        "AMS/MMU configuration works",
        "Material assignment successful",
        "Purge tower generates correctly",
        "Material changes function properly",
        "Final print shows correct colors",
        "No material contamination"
    };

    multi_material_setup.primary_success_outcome = "Multi-material printing setup works correctly with clean color transitions";

    scenarios_[multi_material_setup.scenario_id] = multi_material_setup;

    utils::Logger::get_instance().info("Initialized multi-material scenarios");
}

void TestingScenarioManager::initialize_batch_production_scenarios() {
    utils::Logger::get_instance().info("Initializing batch production scenarios");

    // Enterprise batch processing scenario
    DetailedTestingScenario enterprise_batch;
    enterprise_batch.scenario_id = generate_scenario_id(ScenarioCategory::BATCH_PRODUCTION, "enterprise_batch");
    enterprise_batch.name = "Enterprise Batch Processing Workflow";
    enterprise_batch.description = "Processing multiple models simultaneously for production environments";
    enterprise_batch.category = ScenarioCategory::BATCH_PRODUCTION;
    enterprise_batch.difficulty = ScenarioDifficulty::ADVANCED;
    enterprise_batch.target_persona = UserPersona::ENTERPRISE_USER;
    enterprise_batch.estimated_duration_minutes = 45;

    enterprise_batch.system_requirements = {
        "Multiple printer setup",
        "Batch processing capabilities",
        "Production management tools"
    };

    enterprise_batch.user_skills_required = {
        "Production management experience",
        "Quality control knowledge",
        "Resource optimization skills"
    };

    enterprise_batch.test_data_needed = {
        "Multiple production models",
        "Batch configuration files",
        "Quality control standards"
    };

    enterprise_batch.setup_steps = {
        "Configure production environment",
        "Set up printer pool",
        "Define quality standards",
        "Prepare batch files"
    };

    enterprise_batch.execution_steps = {
        "Import multiple models",
        "Apply consistent settings",
        "Set up batch processing",
        "Configure quality checks",
        "Start batch processing",
        "Monitor production queue",
        "Perform quality validation",
        "Generate production reports"
    };

    enterprise_batch.cleanup_steps = {
        "Archive production data",
        "Generate final reports",
        "Clean up resources"
    };

    enterprise_batch.must_pass_criteria = {
        "All models process successfully",
        "Consistent quality maintained",
        "Production efficiency achieved",
        "Reports generate correctly",
        "No system failures"
    };

    enterprise_batch.primary_success_outcome = "Batch production workflow meets enterprise requirements for efficiency and quality";

    scenarios_[enterprise_batch.scenario_id] = enterprise_batch;

    utils::Logger::get_instance().info("Initialized batch production scenarios");
}

void TestingScenarioManager::initialize_error_handling_scenarios() {
    utils::Logger::get_instance().info("Initializing error handling scenarios");

    // Error recovery and troubleshooting scenario
    DetailedTestingScenario error_recovery;
    error_recovery.scenario_id = generate_scenario_id(ScenarioCategory::ERROR_HANDLING, "error_recovery");
    error_recovery.name = "Error Recovery and Troubleshooting";
    error_recovery.description = "Testing error handling and recovery mechanisms for various failure scenarios";
    error_recovery.category = ScenarioCategory::ERROR_HANDLING;
    error_recovery.difficulty = ScenarioDifficulty::INTERMEDIATE;
    error_recovery.target_persona = UserPersona::MAKER_HOBBYIST;
    error_recovery.estimated_duration_minutes = 20;

    error_recovery.system_requirements = {
        "TurboSnail installed",
        "Test files with known issues",
        "Error simulation tools"
    };

    error_recovery.user_skills_required = {
        "Basic troubleshooting skills",
        "Understanding of common errors",
        "Patience for problem-solving"
    };

    error_recovery.test_data_needed = {
        "Corrupted STL files",
        "Non-manifold models",
        "Oversized models",
        "Problematic configurations"
    };

    error_recovery.setup_steps = {
        "Launch TurboSnail",
        "Prepare test files with known issues",
        "Enable detailed logging"
    };

    error_recovery.execution_steps = {
        "Attempt to import corrupted file",
        "Handle import error gracefully",
        "Try to repair model",
        "Process non-manifold geometry",
        "Handle oversized model warnings",
        "Recover from slicing errors",
        "Test configuration validation",
        "Validate error messages",
        "Test recovery workflows"
    };

    error_recovery.cleanup_steps = {
        "Document error handling effectiveness",
        "Save successful recovery examples",
        "Report unhandled errors"
    };

    error_recovery.must_pass_criteria = {
        "All errors are handled gracefully",
        "No application crashes",
        "Clear error messages provided",
        "Recovery options available",
        "User can continue working"
    };

    error_recovery.primary_success_outcome = "Error handling system provides clear guidance and recovery options";

    scenarios_[error_recovery.scenario_id] = error_recovery;

    utils::Logger::get_instance().info("Initialized error handling scenarios");
}

void TestingScenarioManager::initialize_performance_scenarios() {
    utils::Logger::get_instance().info("Initializing performance scenarios");

    // Large model processing scenario
    DetailedTestingScenario large_model_performance;
    large_model_performance.scenario_id = generate_scenario_id(ScenarioCategory::PERFORMANCE_TESTING, "large_model");
    large_model_performance.name = "Large Model Processing Performance";
    large_model_performance.description = "Testing performance with large, complex models";
    large_model_performance.category = ScenarioCategory::PERFORMANCE_TESTING;
    large_model_performance.difficulty = ScenarioDifficulty::ADVANCED;
    large_model_performance.target_persona = UserPersona::PROFESSIONAL_USER;
    large_model_performance.estimated_duration_minutes = 30;

    large_model_performance.system_requirements = {
        "High-performance computer",
        "Adequate RAM (16GB+)",
        "Large test models"
    };

    large_model_performance.user_skills_required = {
        "Performance analysis knowledge",
        "Understanding of computational complexity",
        "Patience for long processing times"
    };

    large_model_performance.test_data_needed = {
        "Large STL files (500K+ triangles)",
        "Complex assembly models",
        "High-polygon artistic models"
    };

    large_model_performance.setup_steps = {
        "Launch TurboSnail",
        "Monitor system resources",
        "Load performance monitoring tools"
    };

    large_model_performance.execution_steps = {
        "Import large model",
        "Monitor import performance",
        "Test mesh processing speed",
        "Measure slicing performance",
        "Test memory usage",
        "Evaluate UI responsiveness",
        "Test with GPU acceleration",
        "Compare performance metrics"
    };

    large_model_performance.cleanup_steps = {
        "Document performance metrics",
        "Generate performance report",
        "Optimize based on findings"
    };

    large_model_performance.must_pass_criteria = {
        "Large models load successfully",
        "Application remains responsive",
        "Memory usage is reasonable",
        "Processing completes in acceptable time",
        "No memory leaks or crashes"
    };

    large_model_performance.primary_success_outcome = "Large models process efficiently without compromising system stability";

    scenarios_[large_model_performance.scenario_id] = large_model_performance;

    utils::Logger::get_instance().info("Initialized performance scenarios");
}

void TestingScenarioManager::initialize_accessibility_scenarios() {
    utils::Logger::get_instance().info("Initializing accessibility scenarios");

    // Accessibility features validation scenario
    DetailedTestingScenario accessibility_validation;
    accessibility_validation.scenario_id = generate_scenario_id(ScenarioCategory::ACCESSIBILITY, "accessibility_validation");
    accessibility_validation.name = "Accessibility Features Validation";
    accessibility_validation.description = "Testing accessibility features for users with different abilities";
    accessibility_validation.category = ScenarioCategory::ACCESSIBILITY;
    accessibility_validation.difficulty = ScenarioDifficulty::INTERMEDIATE;
    accessibility_validation.target_persona = UserPersona::BEGINNER;
    accessibility_validation.estimated_duration_minutes = 25;

    accessibility_validation.system_requirements = {
        "Windows accessibility features",
        "Screen readers (if testing)",
        "Alternative input devices"
    };

    accessibility_validation.user_skills_required = {
        "Understanding of accessibility needs",
        "Knowledge of accessibility features",
        "Empathy for user challenges"
    };

    accessibility_validation.test_data_needed = {
        "Accessibility test cases",
        "User scenarios with accessibility needs",
        "Accessibility guidelines"
    };

    accessibility_validation.setup_steps = {
        "Configure system accessibility",
        "Enable TurboSnail accessibility features",
        "Prepare test scenarios"
    };

    accessibility_validation.execution_steps = {
        "Test keyboard navigation",
        "Validate screen reader compatibility",
        "Test high contrast mode",
        "Verify font scaling",
        "Test color blind accessibility",
        "Validate text-to-speech integration",
        "Test alternative input methods",
        "Verify accessibility of all features"
    };

    accessibility_validation.cleanup_steps = {
        "Document accessibility compliance",
        "Report accessibility issues",
        "Suggest improvements"
    };

    accessibility_validation.must_pass_criteria = {
        "All features accessible via keyboard",
        "Screen reader compatibility confirmed",
        "High contrast mode works",
        "Text scaling functional",
        "Color blind friendly design",
        "No accessibility barriers"
    };

    accessibility_validation.primary_success_outcome = "TurboSnail is fully accessible to users with diverse abilities";

    scenarios_[accessibility_validation.scenario_id] = accessibility_validation;

    utils::Logger::get_instance().info("Initialized accessibility scenarios");
}

void TestingScenarioManager::initialize_integration_scenarios() {
    utils::Logger::get_instance().info("Initializing integration scenarios");

    // Third-party integration scenario
    DetailedTestingScenario third_party_integration;
    third_party_integration.scenario_id = generate_scenario_id(ScenarioCategory::INTEGRATION, "third_party_integration");
    third_party_integration.name = "Third-Party Software Integration";
    third_party_integration.description = "Testing integration with other 3D printing and design software";
    third_party_integration.category = ScenarioCategory::INTEGRATION;
    third_party_integration.difficulty = ScenarioDifficulty::ADVANCED;
    third_party_integration.target_persona = UserPersona::PROFESSIONAL_USER;
    third_party_integration.estimated_duration_minutes = 35;

    third_party_integration.system_requirements = {
        "TurboSnail installed",
        "Third-party design software",
        "Integration APIs/plugins"
    };

    third_party_integration.user_skills_required = {
        "Experience with multiple software packages",
        "Understanding of integration concepts",
        "Technical troubleshooting skills"
    };

    third_party_integration.test_data_needed = {
        "Models from different software",
        "Integration configuration files",
        "API documentation"
    };

    third_party_integration.setup_steps = {
        "Install third-party software",
        "Configure integration plugins",
        "Set up API connections",
        "Test communication"
    };

    third_party_integration.execution_steps = {
        "Import models from various software",
        "Test plugin functionality",
        "Validate API communication",
        "Test data transfer",
        "Verify feature compatibility",
        "Test workflow integration",
        "Validate export compatibility",
        "Test automation capabilities"
    };

    third_party_integration.cleanup_steps = {
        "Document integration success",
        "Report compatibility issues",
        "Save integration configurations"
    };

    third_party_integration.must_pass_criteria = {
        "All software imports work",
        "API communication successful",
        "Data transfers complete correctly",
        "Features remain compatible",
        "No data loss or corruption"
    };

    third_party_integration.primary_success_outcome = "TurboSnail integrates seamlessly with third-party software";

    scenarios_[third_party_integration.scenario_id] = third_party_integration;

    utils::Logger::get_instance().info("Initialized integration scenarios");
}

void TestingScenarioManager::initialize_enterprise_scenarios() {
    utils::Logger::get_instance().info("Initializing enterprise scenarios");

    // Enterprise deployment scenario
    DetailedTestingScenario enterprise_deployment;
    enterprise_deployment.scenario_id = generate_scenario_id(ScenarioCategory::ENTERPRISE, "enterprise_deployment");
    enterprise_deployment.name = "Enterprise Deployment and Management";
    enterprise_deployment.description = "Testing enterprise features for deployment in business environments";
    enterprise_deployment.category = ScenarioCategory::ENTERPRISE;
    enterprise_deployment.difficulty = ScenarioDifficulty::EXPERT;
    enterprise_deployment.target_persona = UserPersona::ENTERPRISE_USER;
    enterprise_deployment.estimated_duration_minutes = 60;

    enterprise_deployment.system_requirements = {
        "Enterprise environment setup",
        "Multiple user accounts",
        "Network infrastructure",
        "Management tools"
    };

    enterprise_deployment.user_skills_required = {
        "IT administration knowledge",
        "Enterprise software deployment",
        "User management experience",
        "Security understanding"
    };

    enterprise_deployment.test_data_needed = {
        "Enterprise deployment scripts",
        "User management data",
        "Security policies",
        "Compliance requirements"
    };

    enterprise_deployment.setup_steps = {
        "Set up enterprise environment",
        "Configure user management",
        "Implement security policies",
        "Deploy TurboSnail enterprise",
        "Set up monitoring"
    };

    enterprise_deployment.execution_steps = {
        "Test user provisioning",
        "Validate role-based access",
        "Test policy enforcement",
        "Verify compliance features",
        "Test monitoring capabilities",
        "Validate reporting features",
        "Test backup and recovery",
        "Verify scalability"
    };

    enterprise_deployment.cleanup_steps = {
        "Document deployment success",
        "Generate compliance reports",
        "Archive deployment data"
    };

    enterprise_deployment.must_pass_criteria = {
        "Enterprise deployment successful",
        "User management functional",
        "Security policies enforced",
        "Compliance requirements met",
        "Monitoring operational",
        "Scalability confirmed"
    };

    enterprise_deployment.primary_success_outcome = "TurboSnail successfully deployed and managed in enterprise environment";

    scenarios_[enterprise_deployment.scenario_id] = enterprise_deployment;

    utils::Logger::get_instance().info("Initialized enterprise scenarios");
}

void TestingScenarioManager::initialize_educational_scenarios() {
    utils::Logger::get_instance().info("Initializing educational scenarios");

    // Classroom implementation scenario
    DetailedTestingScenario classroom_implementation;
    classroom_implementation.scenario_id = generate_scenario_id(ScenarioCategory::EDUCATIONAL, "classroom_implementation");
    classroom_implementation.name = "Classroom Implementation and Teaching";
    classroom_implementation.description = "Testing TurboSnail in educational environments for teaching 3D printing";
    classroom_implementation.category = ScenarioCategory::EDUCATIONAL;
    classroom_implementation.difficulty = ScenarioDifficulty::INTERMEDIATE;
    classroom_implementation.target_persona = UserPersona::EDUCATOR;
    classroom_implementation.estimated_duration_minutes = 40;

    classroom_implementation.system_requirements = {
        "Classroom computer setup",
        "Educational content",
        "Student management tools",
        "Safety considerations"
    };

    classroom_implementation.user_skills_required = {
        "Teaching experience",
        "3D printing knowledge",
        "Classroom management",
        "Student engagement"
    };

    classroom_implementation.test_data_needed = {
        "Educational models",
        "Teaching materials",
        "Student assessment tools",
        "Safety guidelines"
    };

    classroom_implementation.setup_steps = {
        "Set up classroom computers",
        "Prepare educational content",
        "Configure student profiles",
        "Establish safety protocols"
    };

    classroom_implementation.execution_steps = {
        "Introduce 3D printing concepts",
        "Demonstrate TurboSnail basics",
        "Guide student practice",
        "Monitor student progress",
        "Facilitate creative projects",
        "Assess learning outcomes",
        "Address technical issues",
        "Encourage collaboration"
    };

    classroom_implementation.cleanup_steps = {
        "Evaluate teaching effectiveness",
        "Assess student learning",
        "Document lessons learned",
        "Improve educational content"
    };

    classroom_implementation.must_pass_criteria = {
        "Students can use basic features",
        "Educational objectives met",
        "No safety incidents",
        "Positive student engagement",
        "Technical issues manageable"
    };

    classroom_implementation.primary_success_outcome = "TurboSnail effectively supports 3D printing education in classroom environment";

    scenarios_[classroom_implementation.scenario_id] = classroom_implementation;

    utils::Logger::get_instance().info("Initialized educational scenarios");
}

// Scenario Collections Implementation
std::vector<DetailedTestingScenario> ScenarioCollections::get_beta_testing_scenarios() {
    return {
        // Core functionality
        TestingScenarioManager().get_scenario("onboard_First_Time_User_Onboarding"),
        TestingScenarioManager().get_scenario("basic_Basic_STL_to_G-code_Workflow"),
        TestingScenarioManager().get_scenario("basic_Multi-Format_Import_Workflow"),

        // Advanced features
        TestingScenarioManager().get_scenario("advanced_AI-Powered_Orientation_Optimization"),
        TestingScenarioManager().get_scenario("advanced_Advanced_Infill_Pattern_Optimization"),

        // Error handling
        TestingScenarioManager().get_scenario("error_Error_Recovery_and_Troubleshooting"),

        // Performance
        TestingScenarioManager().get_scenario("perf_Large_Model_Processing_Performance")
    };
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_release_candidate_scenarios() {
    auto all_scenarios = TestingScenarioManager().get_all_scenarios();
    std::vector<DetailedTestingScenario> release_scenarios;

    // Include scenarios that passed beta testing
    for (const auto& scenario : all_scenarios) {
        if (scenario.difficulty <= ScenarioDifficulty::ADVANCED) {
            release_scenarios.push_back(scenario);
        }
    }

    return release_scenarios;
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_beginner_scenarios() {
    TestingScenarioManager manager;
    auto beginner_scenarios = manager.get_scenarios_by_difficulty(ScenarioDifficulty::BEGINNER);
    auto onboarding_scenarios = manager.get_scenarios_by_category(ScenarioCategory::ONBOARDING);

    beginner_scenarios.insert(beginner_scenarios.end(), onboarding_scenarios.begin(), onboarding_scenarios.end());
    return beginner_scenarios;
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_professional_scenarios() {
    TestingScenarioManager manager;
    auto professional_scenarios = manager.get_scenarios_by_persona(UserPersona::PROFESSIONAL_USER);
    auto advanced_scenarios = manager.get_scenarios_by_category(ScenarioCategory::ADVANCED_FEATURES);

    professional_scenarios.insert(professional_scenarios.end(), advanced_scenarios.begin(), advanced_scenarios.end());
    return professional_scenarios;
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_enterprise_scenarios() {
    TestingScenarioManager manager;
    return manager.get_scenarios_by_category(ScenarioCategory::ENTERPRISE);
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_educational_scenarios() {
    TestingScenarioManager manager;
    return manager.get_scenarios_by_category(ScenarioCategory::EDUCATIONAL);
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_core_functionality_scenarios() {
    TestingScenarioManager manager;
    auto basic_scenarios = manager.get_scenarios_by_category(ScenarioCategory::BASIC_WORKFLOW);
    auto onboarding_scenarios = manager.get_scenarios_by_category(ScenarioCategory::ONBOARDING);

    basic_scenarios.insert(basic_scenarios.end(), onboarding_scenarios.begin(), onboarding_scenarios.end());
    return basic_scenarios;
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_advanced_features_scenarios() {
    TestingScenarioManager manager;
    return manager.get_scenarios_by_category(ScenarioCategory::ADVANCED_FEATURES);
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_performance_scenarios() {
    TestingScenarioManager manager;
    return manager.get_scenarios_by_category(ScenarioCategory::PERFORMANCE_TESTING);
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_regression_scenarios() {
    // Focus on core functionality that must not regress
    return {
        TestingScenarioManager().get_scenario("onboard_First_Time_User_Onboarding"),
        TestingScenarioManager().get_scenario("basic_Basic_STL_to_G-code_Workflow"),
        TestingScenarioManager().get_scenario("basic_Multi-Format_Import_Workflow"),
        TestingScenarioManager().get_scenario("error_Error_Recovery_and_Troubleshooting")
    };
}

std::vector<DetailedTestingScenario> ScenarioCollections::get_smoke_test_scenarios() {
    // Quick tests to verify basic functionality
    return {
        TestingScenarioManager().get_scenario("onboard_First_Time_User_Onboarding"),
        TestingScenarioManager().get_scenario("basic_Basic_STL_to_G-code_Workflow")
    };
}

} // namespace uat
} // namespace turbo_snail