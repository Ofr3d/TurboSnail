/**
 * @file usability_testing.cpp
 * @brief Implementation of usability testing system for TurboSnail
 *
 * This file implements comprehensive usability testing with task completion
 * efficiency measurement, UI intuitiveness validation, and user satisfaction tracking.
 */

#include "user_acceptance_testing.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <sstream>
#include <fstream>
#include <iomanip>

namespace turbo_snail {
namespace uat {

// User persona definitions
static const std::map<UserPersona, UserProfile> default_personas = {
    {UserPersona::MAKER_HOBBYIST, {
        UserPersona::MAKER_HOBBYIST,
        "Maker Hobbyist",
        "Home 3D printing enthusiast who prints for personal projects and hobbies",
        {"Basic 3D modeling", "Print calibration", "Basic troubleshooting"},
        {"Create custom objects", "Repair household items", "Experiment with new designs"},
        {"Complex slicer settings", "Long print times", "Failed prints"},
        {"Load model -> Basic settings -> Slice -> Print", "Download STL -> Import -> Slice -> Export G-code"},
        0.6,
        "Personal projects and hobbies"
    }},
    {UserPersona::PROFESSIONAL_USER, {
        UserPersona::PROFESSIONAL_USER,
        "Professional User",
        "Professional using 3D printing for prototyping, small-scale production, or custom work",
        {"Advanced 3D modeling", "Material science", "Quality control", "Post-processing"},
        {"High-quality prototypes", "Consistent results", "Time efficiency", "Material optimization"},
        {"Software complexity", "Lack of advanced features", "Integration issues"},
        {"Import professional model -> Advanced settings -> Quality optimization -> Batch processing"},
        0.85,
        "Professional prototyping and production"
    }},
    {UserPersona::ENTERPRISE_USER, {
        UserPersona::ENTERPRISE_USER,
        "Enterprise User",
        "Business or industrial user with multiple printers and production requirements",
        {"Production management", "Quality assurance", "Team coordination", "Cost optimization"},
        {"Scalability", "Reliability", "Team collaboration", "Cost efficiency"},
        {"Lack of enterprise features", "Limited multi-printer support", "No reporting"},
        {"Multi-printer management -> Queue management -> Quality control -> Production reporting"},
        0.9,
        "Industrial-scale 3D printing production"
    }},
    {UserPersona::EDUCATOR, {
        UserPersona::EDUCATOR,
        "Educator",
        "Teacher or educational institution using 3D printing for teaching and learning",
        {"Basic 3D modeling", "Teaching", "Classroom management"},
        {"Educational content", "Student engagement", "Easy-to-use interface"},
        {"Complex interface", "Lack of educational templates", "Steep learning curve"},
        {"Educational model -> Simple settings -> Classroom demonstration -> Student projects"},
        0.5,
        "Educational purposes and teaching"
    }},
    {UserPersona::BEGINNER, {
        UserPersona::BEGINNER,
        "Beginner",
        "New user to 3D printing, needs guidance and simplified workflow",
        {"Basic computer skills"},
        {"Learn 3D printing", "Create first print", "Understand basic settings"},
        {"Complex interface", "Too many options", "Technical jargon"},
        {"Download model -> One-click slice -> Print with guidance"},
        0.1,
        "Learning 3D printing basics"
    }},
    {UserPersona::EXPERT_USER, {
        UserPersona::EXPERT_USER,
        "Expert User",
        "Experienced user familiar with multiple slicers, seeking advanced features",
        {"Advanced 3D modeling", "Multiple slicer experience", "Calibration expertise"},
        {"Advanced features", "Customization", "Performance optimization", "Scripting"},
        {"Lack of advanced options", "Performance limitations", "No scripting support"},
        {"Complex model -> Custom settings -> Advanced optimization -> Scripted workflow"},
        0.95,
        "Advanced 3D printing projects and optimization"
    }},
    {UserPersona::STUDENT, {
        UserPersona::STUDENT,
        "Student",
        "Student learning 3D printing for academic projects and personal development",
        {"Basic 3D modeling", "Research skills", "Technical learning"},
        {"Learn skills", "Complete projects", "Experiment with techniques"},
        {"Cost constraints", "Limited access to equipment", "Learning curve"},
        {"Academic project -> Research settings -> Optimize for resources -> Document process"},
        0.4,
        "Academic projects and skill development"
    }}
};

UserAcceptanceTesting::UserAcceptanceTesting()
    : logger_(utils::Logger::get_instance()),
      continuous_feedback_enabled_(false),
      feedback_interval_hours_(24.0),
      data_storage_path_("uat_data/"),
      analytics_(std::make_unique<UATAnalytics>()) {

    logger_.info("Initializing User Acceptance Testing framework");

    // Initialize data structures
    initialize_user_personas();
    initialize_testing_scenarios();
    initialize_usage_workflows();

    // Create data storage directory
    std::filesystem::create_directories(data_storage_path_);

    logger_.info("User Acceptance Testing framework initialized successfully");
}

UserAcceptanceTesting::~UserAcceptanceTesting() {
    logger_.info("Shutting down User Acceptance Testing framework");

    // Save any pending session data
    for (const auto& [session_id, session] : active_sessions_) {
        if (session.end_time == std::chrono::system_clock::time_point{}) {
            save_session_data(session_id);
        }
    }
}

void UserAcceptanceTesting::initialize_user_personas() {
    logger_.info("Initializing user personas");

    for (const auto& [persona, profile] : default_personas) {
        user_personas_[persona] = profile;
        logger_.debug("Loaded persona: " + profile.name);
    }
}

void UserAcceptanceTesting::initialize_testing_scenarios() {
    logger_.info("Initializing testing scenarios");

    // First-time user onboarding scenario
    testing_scenarios_["first_time_onboarding"] = {
        "first_time_onboarding",
        "First-Time User Onboarding",
        "New user's first experience with TurboSnail from installation to first print",
        UserPersona::BEGINNER,
        {"Installation complete", "Sample STL files available"},
        {
            "Launch TurboSnail application",
            "Complete initial setup wizard",
            "Load sample STL file",
            "Apply basic settings",
            "Slice the model",
            "Preview G-code",
            "Export to printer"
        },
        {
            "Application launches successfully",
            "Setup wizard completes without errors",
            "Model loads and displays correctly",
            "Basic settings are understandable",
            "Slicing completes successfully",
            "G-code preview shows expected result",
            "File exports correctly"
        },
        "User successfully completes first print workflow",
        15,
        0.2
    };

    // Basic slicing workflow scenario
    testing_scenarios_["basic_slicing_workflow"] = {
        "basic_slicing_workflow",
        "Basic Slicing Workflow",
        "Standard workflow from model import to G-code export",
        UserPersona::MAKER_HOBBYIST,
        {"TurboSnail installed", "STL file available"},
        {
            "Import STL file",
            "Configure layer height and infill",
            "Select material profile",
            "Choose printer profile",
            "Slice model",
            "Review layer preview",
            "Export G-code"
        },
        {
            "Model imports without errors",
            "Settings apply correctly",
            "Profile selection successful",
            "Slicing completes in reasonable time",
            "Layer preview shows expected geometry",
            "G-code exports without issues"
        },
        "User successfully creates printable G-code from STL",
        10,
        0.3
    };

    // Advanced features scenario
    testing_scenarios_["advanced_features"] = {
        "advanced_features",
        "Advanced Features Exploration",
        "Experienced user exploring advanced slicing features and optimizations",
        UserPersona::EXPERT_USER,
        {"Experience with other slicers", "Complex model available"},
        {
            "Import complex model",
            "Configure support structures",
            "Optimize orientation",
            "Apply custom settings",
            "Use AI recommendations",
            "Experiment with advanced infill",
            "Compare slicing results",
            "Export optimized G-code"
        },
        {
            "Complex model handles well",
            "Support generation works correctly",
            "Orientation optimization completes",
            "Custom settings apply as expected",
            "AI recommendations are helpful",
            "Advanced infill generates correctly",
            "Results comparison is possible",
            "Final output meets quality standards"
        },
        "User successfully utilizes advanced features for optimal results",
        25,
        0.7
    };

    // Multi-material workflow scenario
    testing_scenarios_["multi_material_workflow"] = {
        "multi_material_workflow",
        "Multi-Material Workflow",
        "Setting up and executing multi-material prints with AMS/MMU systems",
        UserPersona::PROFESSIONAL_USER,
        {"Multi-material printer", "AMS/MMU system", "Multiple filaments"},
        {
            "Configure multi-material printer",
            "Set up material slots",
            "Assign materials to model parts",
            "Configure purge towers",
            "Set transition settings",
            "Slice multi-material model",
            "Verify material changes",
            "Export multi-material G-code"
        },
        {
            "Printer configuration accepts multi-material setup",
            "Material slots configure correctly",
            "Material assignment works as expected",
            "Purge tower generates properly",
            "Transition settings apply correctly",
            "Slicing handles multi-material correctly",
            "Material changes are visible in preview",
            "G-code contains proper material changes"
        },
        "User successfully creates multi-material prints with proper transitions",
        30,
        0.8
    };

    // Batch processing scenario
    testing_scenarios_["batch_processing"] = {
        "batch_processing",
        "Batch Processing Workflow",
        "Processing multiple models simultaneously with consistent settings",
        UserPersona::ENTERPRISE_USER,
        {"Multiple STL files", "Batch processing requirements"},
        {
            "Configure batch processing settings",
            "Select multiple files",
            "Apply consistent settings",
            "Set output naming convention",
            "Start batch processing",
            "Monitor progress",
            "Review batch results",
            "Export batch report"
        },
        {
            "Batch settings configure correctly",
            "Multiple files select successfully",
            "Consistent settings apply to all files",
            "Naming convention works as expected",
            "Batch processing completes without errors",
            "Progress monitoring is functional",
            "Results show consistent quality",
            "Report generates correctly"
        },
        "User successfully processes multiple models with consistent results",
        20,
        0.6
    };

    logger_.info("Initialized " + std::to_string(testing_scenarios_.size()) + " testing scenarios");
}

void UserAcceptanceTesting::initialize_usage_workflows() {
    logger_.info("Initializing usage workflows");

    // Common maker workflow
    usage_workflows_["maker_workflow"] = {
        "maker_workflow",
        "Maker Workflow",
        "Typical workflow for hobbyist makers creating custom objects",
        {UserPersona::MAKER_HOBBYIST},
        {
            "Find or create 3D model",
            "Import into TurboSnail",
            "Adjust for printer specifications",
            "Configure basic settings",
            "Slice and preview",
            "Export to printer",
            "Monitor print progress",
            "Post-process if needed"
        },
        {
            "Using different file formats",
            "Adjusting model orientation",
            "Trying different infill patterns",
            "Experimenting with support settings"
        },
        {
            "Model import issues",
            "Settings complexity",
            "Print failures",
            "Post-processing requirements"
        },
        "Successful print of custom object"
    };

    // Professional prototyping workflow
    usage_workflows_["professional_prototyping"] = {
        "professional_prototyping",
        "Professional Prototyping",
        "Workflow for professional users creating high-quality prototypes",
        {UserPersona::PROFESSIONAL_USER},
        {
            "Import professional 3D model",
            "Analyze model for printability",
            "Optimize orientation and supports",
            "Configure quality settings",
            "Use advanced features",
            "Generate and review G-code",
            "Validate print quality",
            "Document settings for reproduction"
        },
        {
            "Different material types",
            "Various quality requirements",
            "Multiple iterations",
            "Team collaboration"
        },
        {
            "Model complexity",
            "Quality requirements",
            "Time constraints",
            "Reproducibility needs"
        },
        "High-quality prototype meeting professional standards"
    };

    // Educational workflow
    usage_workflows_["educational_workflow"] = {
        "educational_workflow",
        "Educational Workflow",
        "Workflow for educators teaching 3D printing concepts",
        {UserPersona::EDUCATOR},
        {
            "Select educational model",
            "Configure classroom-safe settings",
            "Prepare for demonstration",
            "Slice with visible features",
            "Create teaching materials",
            "Demonstrate printing process",
            "Show post-processing",
            "Discuss results with students"
        },
        {
            "Different age groups",
            "Various skill levels",
            "Different time constraints",
            "Various educational objectives"
        },
        {
            "Time limitations",
            "Student engagement",
            "Safety concerns",
            "Equipment availability"
        },
        "Successful educational demonstration with student engagement"
    };

    // Enterprise production workflow
    usage_workflows_["enterprise_production"] = {
        "enterprise_production",
        "Enterprise Production",
        "Workflow for enterprise-scale 3D printing production",
        {UserPersona::ENTERPRISE_USER},
        {
            "Receive production requirements",
            "Prepare production models",
            "Configure production settings",
            "Set up quality control",
            "Execute batch processing",
            "Monitor production queue",
            "Perform quality checks",
            "Generate production reports"
        },
        {
            "Multiple printers",
            "Different materials",
            "Various order sizes",
            "Different quality requirements"
        },
        {
            "Scalability issues",
            "Quality consistency",
            "Resource management",
            "Production scheduling"
        },
        "Consistent production meeting quality and quantity requirements"
    };

    logger_.info("Initialized " + std::to_string(usage_workflows_.size()) + " usage workflows");
}

// User Persona Management
std::vector<UserProfile> UserAcceptanceTesting::get_defined_personas() const {
    std::vector<UserProfile> profiles;
    for (const auto& [persona, profile] : user_personas_) {
        profiles.push_back(profile);
    }
    return profiles;
}

UserProfile UserAcceptanceTesting::get_persona_profile(UserPersona persona) const {
    auto it = user_personas_.find(persona);
    if (it != user_personas_.end()) {
        return it->second;
    }

    logger_.warning("Persona profile not found: " + std::to_string(static_cast<int>(persona)));
    return UserProfile{}; // Return empty profile
}

std::vector<UserPersona> UserAcceptanceTesting::recommend_personas_for_feature(const std::string& feature) const {
    std::vector<UserPersona> recommendations;

    // Feature-based persona recommendations
    if (feature.find("basic") != std::string::npos || feature.find("simple") != std::string::npos) {
        recommendations.push_back(UserPersona::BEGINNER);
        recommendations.push_back(UserPersona::EDUCATOR);
    }

    if (feature.find("advanced") != std::string::npos || feature.find("professional") != std::string::npos) {
        recommendations.push_back(UserPersona::PROFESSIONAL_USER);
        recommendations.push_back(UserPersona::EXPERT_USER);
    }

    if (feature.find("batch") != std::string::npos || feature.find("enterprise") != std::string::npos) {
        recommendations.push_back(UserPersona::ENTERPRISE_USER);
    }

    if (feature.find("education") != std::string::npos || feature.find("teaching") != std::string::npos) {
        recommendations.push_back(UserPersona::EDUCATOR);
        recommendations.push_back(UserPersona::STUDENT);
    }

    if (recommendations.empty()) {
        // Default to all personas for general features
        for (const auto& [persona, profile] : user_personas_) {
            recommendations.push_back(persona);
        }
    }

    return recommendations;
}

// Testing Session Management
std::string UserAcceptanceTesting::start_testing_session(UserPersona persona, const std::string& user_id) {
    std::string session_id = generate_session_id();

    TestingSession session;
    session.session_id = session_id;
    session.persona = persona;
    session.user_id = user_id;
    session.start_time = std::chrono::system_clock::now();
    session.version = "1.0.0"; // Should be dynamic
    session.environment_info = {
        {"OS", "Windows"}, // Should be dynamic
        {"Architecture", "x64"}, // Should be dynamic
        {"Session Type", "User Acceptance Testing"}
    };

    active_sessions_[session_id] = session;

    logger_.info("Started testing session: " + session_id + " for user: " + user_id + " as " +
                 get_persona_profile(persona).name);

    return session_id;
}

void UserAcceptanceTesting::end_testing_session(const std::string& session_id) {
    auto it = active_sessions_.find(session_id);
    if (it != active_sessions_.end()) {
        it->second.end_time = std::chrono::system_clock::now();
        save_session_data(session_id);

        logger_.info("Ended testing session: " + session_id);

        // Analyze session patterns
        analyze_session_patterns(session_id);
    } else {
        logger_.warning("Attempted to end non-existent session: " + session_id);
    }
}

TestingSession UserAcceptanceTesting::get_session_info(const std::string& session_id) const {
    auto it = active_sessions_.find(session_id);
    if (it != active_sessions_.end()) {
        return it->second;
    }

    logger_.warning("Session not found: " + session_id);
    return TestingSession{};
}

std::vector<TestingSession> UserAcceptanceTesting::get_user_sessions(const std::string& user_id) const {
    std::vector<TestingSession> user_sessions;

    for (const auto& [session_id, session] : active_sessions_) {
        if (session.user_id == user_id) {
            user_sessions.push_back(session);
        }
    }

    return user_sessions;
}

// Task Completion Tracking
void UserAcceptanceTesting::start_task(const std::string& session_id, const std::string& task_id, const std::string& task_name) {
    TaskMetrics metrics;
    metrics.task_id = task_id;
    metrics.task_name = task_name;
    metrics.status = TaskStatus::FAILED; // Will be updated on completion
    metrics.completion_time_seconds = 0.0;
    metrics.error_count = 0;
    metrics.help_requests = 0;
    metrics.start_time = std::chrono::system_clock::now();
    metrics.difficulty_rating = "0";

    std::string full_task_id = session_id + "_" + task_id;
    task_metrics_[full_task_id] = metrics;

    logger_.debug("Started task: " + task_name + " in session: " + session_id);
}

void UserAcceptanceTesting::complete_task(const std::string& session_id, const std::string& task_id, TaskStatus status) {
    std::string full_task_id = session_id + "_" + task_id;
    auto it = task_metrics_.find(full_task_id);

    if (it != task_metrics_.end()) {
        it->second.status = status;
        it->second.end_time = std::chrono::system_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            it->second.end_time - it->second.start_time);
        it->second.completion_time_seconds = duration.count() / 1000.0;

        logger_.info("Completed task: " + it->second.task_name +
                    " in " + std::to_string(it->second.completion_time_seconds) + "s with status: " +
                    std::to_string(static_cast<int>(status)));

        // Update session tasks attempted
        auto session_it = active_sessions_.find(session_id);
        if (session_it != active_sessions_.end()) {
            session_it->second.tasks_attempted.push_back(task_id);
        }
    } else {
        logger_.warning("Task not found for completion: " + full_task_id);
    }
}

void UserAcceptanceTesting::record_task_step(const std::string& session_id, const std::string& task_id, const std::string& step) {
    std::string full_task_id = session_id + "_" + task_id;
    auto it = task_metrics_.find(full_task_id);

    if (it != task_metrics_.end()) {
        it->second.steps_taken.push_back(step);
        logger_.debug("Recorded step for task " + task_id + ": " + step);
    }
}

void UserAcceptanceTesting::record_task_error(const std::string& session_id, const std::string& task_id, const std::string& error) {
    std::string full_task_id = session_id + "_" + task_id;
    auto it = task_metrics_.find(full_task_id);

    if (it != task_metrics_.end()) {
        it->second.error_count++;
        it->second.user_comments.push_back("Error: " + error);
        logger_.warning("Recorded error for task " + task_id + ": " + error);
    }
}

TaskMetrics UserAcceptanceTesting::get_task_metrics(const std::string& session_id, const std::string& task_id) const {
    std::string full_task_id = session_id + "_" + task_id;
    auto it = task_metrics_.find(full_task_id);

    if (it != task_metrics_.end()) {
        return it->second;
    }

    logger_.warning("Task metrics not found: " + full_task_id);
    return TaskMetrics{};
}

std::vector<TaskMetrics> UserAcceptanceTesting::get_session_tasks(const std::string& session_id) const {
    std::vector<TaskMetrics> session_tasks;

    for (const auto& [task_id, metrics] : task_metrics_) {
        if (task_id.find(session_id + "_") == 0) {
            session_tasks.push_back(metrics);
        }
    }

    return session_tasks;
}

// User Feedback Collection
void UserAcceptanceTesting::collect_feedback(const std::string& session_id, const UserFeedback& feedback) {
    UserFeedback session_feedback = feedback;
    session_feedback.session_id = session_id;
    user_feedback_[session_id] = session_feedback;

    logger_.info("Collected feedback for session: " + session_id);
    save_session_data(session_id);

    // Trigger analysis
    analytics_->feedback_history_.push_back(session_feedback);
}

void UserAcceptanceTesting::record_satisfaction_rating(const std::string& session_id, SatisfactionLevel satisfaction) {
    auto it = user_feedback_.find(session_id);
    if (it != user_feedback_.end()) {
        it->second.overall_satisfaction = satisfaction;
        logger_.info("Recorded satisfaction rating for session: " + session_id);
    } else {
        logger_.warning("Attempted to record satisfaction for non-existent session: " + session_id);
    }
}

void UserAcceptanceTesting::record_feature_rating(const std::string& session_id, const std::string& feature, double rating) {
    auto it = user_feedback_.find(session_id);
    if (it != user_feedback_.end()) {
        // Store feature rating in comments for now
        it->second.user_comments.push_back("Feature rating: " + feature + " - " + std::to_string(rating));
        logger_.debug("Recorded feature rating: " + feature + " = " + std::to_string(rating));
    }
}

void UserAcceptanceTesting::record_user_comment(const std::string& session_id, const std::string& comment) {
    auto it = user_feedback_.find(session_id);
    if (it != user_feedback_.end()) {
        it->second.user_comments.push_back(comment);
        logger_.debug("Recorded user comment for session: " + session_id);
    }
}

UserFeedback UserAcceptanceTesting::get_session_feedback(const std::string& session_id) const {
    auto it = user_feedback_.find(session_id);
    if (it != user_feedback_.end()) {
        return it->second;
    }

    logger_.warning("Feedback not found for session: " + session_id);
    return UserFeedback{};
}

// Usability Testing Scenarios
std::vector<TestingScenario> UserAcceptanceTesting::get_available_scenarios() const {
    std::vector<TestingScenario> scenarios;
    for (const auto& [id, scenario] : testing_scenarios_) {
        scenarios.push_back(scenario);
    }
    return scenarios;
}

std::vector<TestingScenario> UserAcceptanceTesting::get_scenarios_for_persona(UserPersona persona) const {
    std::vector<TestingScenario> persona_scenarios;

    for (const auto& [id, scenario] : testing_scenarios_) {
        if (scenario.target_persona == persona) {
            persona_scenarios.push_back(scenario);
        }
    }

    return persona_scenarios;
}

TestingScenario UserAcceptanceTesting::get_scenario(const std::string& scenario_id) const {
    auto it = testing_scenarios_.find(scenario_id);
    if (it != testing_scenarios_.end()) {
        return it->second;
    }

    logger_.warning("Scenario not found: " + scenario_id);
    return TestingScenario{};
}

void UserAcceptanceTesting::execute_scenario(const std::string& session_id, const std::string& scenario_id) {
    auto scenario_it = testing_scenarios_.find(scenario_id);
    auto session_it = active_sessions_.find(session_id);

    if (scenario_it != testing_scenarios_.end() && session_it != active_sessions_.end()) {
        logger_.info("Executing scenario: " + scenario_it->second.name + " for session: " + session_id);

        // Record scenario execution
        session_it->second.environment_info["Current Scenario"] = scenario_id;

        // Start scenario timer
        performance_timer_.start("scenario_execution");

        // Scenario execution logic would go here
        // This would typically involve guiding the user through the scenario steps

    } else {
        logger_.error("Cannot execute scenario - invalid scenario_id or session_id");
    }
}

bool UserAcceptanceTesting::validate_scenario_completion(const std::string& session_id, const std::string& scenario_id) {
    auto scenario = get_scenario(scenario_id);
    auto session_tasks = get_session_tasks(session_id);

    // Check if required tasks were completed
    int completed_tasks = 0;
    for (const auto& task : session_tasks) {
        if (task.status == TaskStatus::COMPLETED_SUCCESSFULLY ||
            task.status == TaskStatus::COMPLETED_WITH_DIFFICULTY) {
            completed_tasks++;
        }
    }

    double completion_rate = scenario.steps.empty() ? 0.0 :
                             static_cast<double>(completed_tasks) / scenario.steps.size();

    bool scenario_completed = completion_rate >= 0.8; // 80% completion threshold

    logger_.info("Scenario validation - " + scenario.name + ": " +
                 std::to_string(completion_rate * 100) + "% completion, " +
                 (scenario_completed ? "PASSED" : "FAILED"));

    return scenario_completed;
}

// Real-World Workflow Testing
std::vector<UsageWorkflow> UserAcceptanceTesting::get_defined_workflows() const {
    std::vector<UsageWorkflow> workflows;
    for (const auto& [id, workflow] : usage_workflows_) {
        workflows.push_back(workflow);
    }
    return workflows;
}

std::vector<UsageWorkflow> UserAcceptanceTesting::get_workflows_for_persona(UserPersona persona) const {
    std::vector<UsageWorkflow> persona_workflows;

    for (const auto& [id, workflow] : usage_workflows_) {
        auto it = std::find(workflow.target_personas.begin(), workflow.target_personas.end(), persona);
        if (it != workflow.target_personas.end()) {
            persona_workflows.push_back(workflow);
        }
    }

    return persona_workflows;
}

void UserAcceptanceTesting::start_workflow(const std::string& session_id, const std::string& workflow_id) {
    auto session_it = active_sessions_.find(session_id);
    if (session_it != active_sessions_.end()) {
        session_it->second.environment_info["Current Workflow"] = workflow_id;
        logger_.info("Started workflow: " + workflow_id + " for session: " + session_id);

        // Record workflow start
        performance_timer_.start("workflow_" + workflow_id);
    }
}

void UserAcceptanceTesting::complete_workflow_step(const std::string& session_id, const std::string& workflow_id, const std::string& step) {
    // Record step completion
    std::string step_key = session_id + "_" + workflow_id + "_step";
    static int step_count = 0;
    step_count++;

    logger_.debug("Completed workflow step: " + step + " for workflow: " + workflow_id);

    // Record step in session
    auto session_it = active_sessions_.find(session_id);
    if (session_it != active_sessions_.end()) {
        session_it->second.tasks_attempted.push_back("Workflow step: " + step);
    }
}

double UserAcceptanceTesting::calculate_workflow_efficiency(const std::string& session_id, const std::string& workflow_id) const {
    auto workflow_time = performance_timer_.get_elapsed_time("workflow_" + workflow_id);

    if (workflow_time == 0.0) {
        return 0.0;
    }

    // Calculate efficiency based on time and error rate
    auto session_tasks = get_session_tasks(session_id);
    int total_errors = 0;
    for (const auto& task : session_tasks) {
        total_errors += task.error_count;
    }

    // Efficiency score: 100% - (error penalty + time penalty)
    double efficiency = 100.0;
    efficiency -= (total_errors * 5.0); // 5% penalty per error
    efficiency -= (workflow_time / 60.0); // 1% penalty per minute over expected

    return std::max(0.0, std::min(100.0, efficiency));
}

// Analytics and Reporting
std::map<std::string, double> UserAcceptanceTesting::generate_usability_metrics() const {
    std::map<std::string, double> metrics;

    // Calculate overall usability metrics
    int total_sessions = active_sessions_.size();
    int completed_sessions = 0;
    double total_satisfaction = 0.0;
    double average_completion_time = 0.0;

    for (const auto& [session_id, session] : active_sessions_) {
        if (session.end_time != std::chrono::system_clock::time_point{}) {
            completed_sessions++;

            auto duration = std::chrono::duration_cast<std::chrono::minutes>(
                session.end_time - session.start_time);
            average_completion_time += duration.count();

            auto feedback_it = user_feedback_.find(session_id);
            if (feedback_it != user_feedback_.end()) {
                total_satisfaction += static_cast<int>(feedback_it->second.overall_satisfaction);
            }
        }
    }

    metrics["session_completion_rate"] = total_sessions > 0 ?
                                        static_cast<double>(completed_sessions) / total_sessions : 0.0;
    metrics["average_session_duration"] = completed_sessions > 0 ?
                                          average_completion_time / completed_sessions : 0.0;
    metrics["average_satisfaction_score"] = completed_sessions > 0 ?
                                           total_satisfaction / completed_sessions : 0.0;

    // Task completion metrics
    int total_tasks = task_metrics_.size();
    int completed_tasks = 0;
    double average_task_time = 0.0;

    for (const auto& [task_id, metrics] : task_metrics_) {
        if (metrics.status == TaskStatus::COMPLETED_SUCCESSFULLY ||
            metrics.status == TaskStatus::COMPLETED_WITH_DIFFICULTY) {
            completed_tasks++;
            average_task_time += metrics.completion_time_seconds;
        }
    }

    metrics["task_completion_rate"] = total_tasks > 0 ?
                                      static_cast<double>(completed_tasks) / total_tasks : 0.0;
    metrics["average_task_time"] = completed_tasks > 0 ?
                                   average_task_time / completed_tasks : 0.0;

    return metrics;
}

std::map<UserPersona, double> UserAcceptanceTesting::calculate_persona_satisfaction() const {
    std::map<UserPersona, double> persona_satisfaction;
    std::map<UserPersona, int> persona_counts;

    for (const auto& [session_id, feedback] : user_feedback_) {
        auto session_it = active_sessions_.find(session_id);
        if (session_it != active_sessions_.end()) {
            UserPersona persona = session_it->second.persona;
            double satisfaction = static_cast<int>(feedback.overall_satisfaction);

            persona_satisfaction[persona] += satisfaction;
            persona_counts[persona]++;
        }
    }

    // Calculate averages
    for (auto& [persona, total_satisfaction] : persona_satisfaction) {
        if (persona_counts[persona] > 0) {
            persona_satisfaction[persona] /= persona_counts[persona];
        }
    }

    return persona_satisfaction;
}

std::vector<std::string> UserAcceptanceTesting::identify_common_pain_points() const {
    std::vector<std::string> pain_points;
    std::map<std::string, int> pain_point_counts;

    // Collect pain points from user feedback
    for (const auto& [session_id, feedback] : user_feedback_) {
        for (const auto& issue : feedback.encountered_issues) {
            pain_point_counts[issue]++;
        }
        for (const auto& dislike : feedback.disliked_features) {
            pain_point_counts[dislike]++;
        }
    }

    // Collect pain points from task errors
    for (const auto& [task_id, metrics] : task_metrics_) {
        for (const auto& comment : metrics.user_comments) {
            if (comment.find("Error") != std::string::npos ||
                comment.find("difficult") != std::string::npos ||
                comment.find("confusing") != std::string::npos) {
                pain_point_counts[comment]++;
            }
        }
    }

    // Sort by frequency and return top pain points
    std::vector<std::pair<std::string, int>> sorted_pain_points(
        pain_point_counts.begin(), pain_point_counts.end());
    std::sort(sorted_pain_points.begin(), sorted_pain_points.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    for (const auto& [pain_point, count] : sorted_pain_points) {
        if (count > 1) { // Only include pain points mentioned multiple times
            pain_points.push_back(pain_point + " (" + std::to_string(count) + " mentions)");
        }
    }

    return pain_points;
}

std::vector<std::string> UserAcceptanceTesting::generate_improvement_recommendations() const {
    std::vector<std::string> recommendations;

    auto metrics = generate_usability_metrics();
    auto pain_points = identify_common_pain_points();
    auto persona_satisfaction = calculate_persona_satisfaction();

    // Generate recommendations based on metrics
    if (metrics["task_completion_rate"] < 0.8) {
        recommendations.push_back("Improve task completion rates through better UI guidance and error handling");
    }

    if (metrics["average_satisfaction_score"] < 3.0) {
        recommendations.push_back("Address user satisfaction issues by prioritizing pain point resolution");
    }

    // Generate recommendations based on persona satisfaction
    for (const auto& [persona, satisfaction] : persona_satisfaction) {
        if (satisfaction < 2.5) {
            std::string persona_name = get_persona_profile(persona).name;
            recommendations.push_back("Focus on improving experience for " + persona_name + " users");
        }
    }

    // Generate recommendations based on pain points
    for (const auto& pain_point : pain_points) {
        if (pain_point.find("interface") != std::string::npos) {
            recommendations.push_back("Improve user interface design and navigation");
        }
        if (pain_point.find("performance") != std::string::npos) {
            recommendations.push_back("Optimize application performance and responsiveness");
        }
        if (pain_point.find("confusing") != std::string::npos) {
            recommendations.push_back("Improve user guidance and help documentation");
        }
    }

    return recommendations;
}

void UserAcceptanceTesting::export_session_report(const std::string& session_id, const std::string& format) {
    auto session = get_session_info(session_id);
    auto tasks = get_session_tasks(session_id);
    auto feedback = get_session_feedback(session_id);

    std::string report_content = generate_session_report(session, tasks, feedback);

    std::string filename = data_storage_path_ + "session_report_" + session_id + "." + format;
    std::ofstream report_file(filename);

    if (report_file.is_open()) {
        report_file << report_content;
        report_file.close();
        logger_.info("Exported session report: " + filename);
    } else {
        logger_.error("Failed to export session report: " + filename);
    }
}

std::string UserAcceptanceTesting::generate_session_report(const TestingSession& session,
                                                          const std::vector<TaskMetrics>& tasks,
                                                          const UserFeedback& feedback) const {
    std::ostringstream report;

    report << "=== TurboSnail User Acceptance Testing Session Report ===\n\n";
    report << "Session ID: " << session.session_id << "\n";
    report << "User ID: " << session.user_id << "\n";
    report << "User Persona: " << get_persona_profile(session.persona).name << "\n";
    report << "Version: " << session.version << "\n";

    auto start_time = std::chrono::system_clock::to_time_t(session.start_time);
    auto end_time = std::chrono::system_clock::to_time_t(session.end_time);
    report << "Start Time: " << std::ctime(&start_time);
    report << "End Time: " << std::ctime(&end_time);

    report << "\n=== Task Completion ===\n";
    for (const auto& task : tasks) {
        report << "Task: " << task.task_name << "\n";
        report << "  Status: " << static_cast<int>(task.status) << "\n";
        report << "  Completion Time: " << task.completion_time_seconds << " seconds\n";
        report << "  Errors: " << task.error_count << "\n";
        report << "  Help Requests: " << task.help_requests << "\n";
        report << "  Steps Taken: " << task.steps_taken.size() << "\n";
        report << "\n";
    }

    report << "=== User Feedback ===\n";
    report << "Overall Satisfaction: " << static_cast<int>(feedback.overall_satisfaction) << "\n";
    report << "Ease of Use Rating: " << feedback.ease_of_use_rating << "\n";
    report << "Feature Completeness: " << feedback.feature_completeness_rating << "\n";
    report << "Performance Rating: " << feedback.performance_rating << "\n";
    report << "Likelihood to Recommend: " << feedback.likelihood_to_recommend << "\n";

    if (!feedback.general_comments.empty()) {
        report << "\nComments: " << feedback.general_comments << "\n";
    }

    if (!feedback.liked_features.empty()) {
        report << "\nLiked Features:\n";
        for (const auto& feature : feedback.liked_features) {
            report << "  - " << feature << "\n";
        }
    }

    if (!feedback.disliked_features.empty()) {
        report << "\nDisliked Features:\n";
        for (const auto& feature : feedback.disliked_features) {
            report << "  - " << feature << "\n";
        }
    }

    if (!feedback.encountered_issues.empty()) {
        report << "\nIssues Encountered:\n";
        for (const auto& issue : feedback.encountered_issues) {
            report << "  - " << issue << "\n";
        }
    }

    return report.str();
}

// Helper Methods
std::string UserAcceptanceTesting::generate_session_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);
    return "session_" + std::to_string(timestamp) + "_" + std::to_string(rand() % 1000);
}

std::string UserAcceptanceTesting::generate_task_id() const {
    return "task_" + std::to_string(rand() % 10000);
}

void UserAcceptanceTesting::save_session_data(const std::string& session_id) {
    std::string filename = data_storage_path_ + "session_" + session_id + ".json";
    // In a real implementation, this would save session data to JSON
    logger_.debug("Saved session data: " + filename);
}

void UserAcceptanceTesting::load_session_data(const std::string& session_id) {
    std::string filename = data_storage_path_ + "session_" + session_id + ".json";
    // In a real implementation, this would load session data from JSON
    logger_.debug("Loaded session data: " + filename);
}

void UserAcceptanceTesting::analyze_session_patterns(const std::string& session_id) {
    logger_.info("Analyzing patterns for session: " + session_id);

    auto session = get_session_info(session_id);
    auto tasks = get_session_tasks(session_id);
    auto feedback = get_session_feedback(session_id);

    // Analyze task completion patterns
    int successful_tasks = 0;
    int difficult_tasks = 0;
    double total_time = 0.0;

    for (const auto& task : tasks) {
        total_time += task.completion_time_seconds;

        if (task.status == TaskStatus::COMPLETED_SUCCESSFULLY) {
            successful_tasks++;
        } else if (task.status == TaskStatus::COMPLETED_WITH_DIFFICULTY) {
            difficult_tasks++;
        }
    }

    // Generate insights
    if (difficult_tasks > successful_tasks) {
        logger_.warning("Session " + session_id + " shows high difficulty rate");
        trigger_immediate_follow_up(session_id);
    }

    if (total_time > 1800.0) { // More than 30 minutes
        logger_.info("Session " + session_id + " took longer than expected");
    }
}

void UserAcceptanceTesting::trigger_immediate_follow_up(const std::string& session_id) {
    logger_.info("Triggering immediate follow-up for session: " + session_id);
    // In a real implementation, this would send an email or notification
    // to gather additional feedback about difficult sessions
}

// Production Readiness Assessment
bool UserAcceptanceTesting::is_production_ready() const {
    auto metrics = generate_usability_metrics();

    // Define production readiness criteria
    bool criteria_met = true;

    if (metrics["session_completion_rate"] < 0.85) {
        logger_.warning("Production readiness: Low session completion rate");
        criteria_met = false;
    }

    if (metrics["task_completion_rate"] < 0.80) {
        logger_.warning("Production readiness: Low task completion rate");
        criteria_met = false;
    }

    if (metrics["average_satisfaction_score"] < 3.5) {
        logger_.warning("Production readiness: Low satisfaction score");
        criteria_met = false;
    }

    return criteria_met;
}

std::vector<std::string> UserAcceptanceTesting::get_production_readiness_criteria() const {
    return {
        "Session completion rate >= 85%",
        "Task completion rate >= 80%",
        "Average satisfaction score >= 3.5",
        "No critical usability issues blocking core functionality",
        "All major user personas can complete basic workflows",
        "Performance meets user expectations",
        "Error recovery is effective and user-friendly"
    };
}

double UserAcceptanceTesting::calculate_user_readiness_score() const {
    auto metrics = generate_usability_metrics();

    // Calculate weighted readiness score
    double score = 0.0;

    // Weight factors for different metrics
    score += metrics["session_completion_rate"] * 0.25;
    score += metrics["task_completion_rate"] * 0.25;
    score += (metrics["average_satisfaction_score"] / 4.0) * 0.25; // Normalize to 0-1
    score += (metrics["average_satisfaction_score"] >= 3.5 ? 1.0 : 0.0) * 0.25;

    return score * 100.0; // Convert to percentage
}

std::vector<std::string> UserAcceptanceTesting::identify_critical_issues() const {
    std::vector<std::string> critical_issues;

    auto metrics = generate_usability_metrics();
    auto pain_points = identify_common_pain_points();

    // Identify critical issues based on metrics
    if (metrics["session_completion_rate"] < 0.5) {
        critical_issues.push_back("CRITICAL: Very low session completion rate indicates major usability problems");
    }

    if (metrics["task_completion_rate"] < 0.5) {
        critical_issues.push_back("CRITICAL: Users cannot complete basic tasks successfully");
    }

    if (metrics["average_satisfaction_score"] < 2.0) {
        critical_issues.push_back("CRITICAL: Very low user satisfaction requires immediate attention");
    }

    // Identify critical issues from pain points
    for (const auto& pain_point : pain_points) {
        if (pain_point.find("CRASH") != std::string::npos ||
            pain_point.find("FATAL") != std::string::npos ||
            pain_point.find("UNABLE") != std::string::npos) {
            critical_issues.push_back("CRITICAL: " + pain_point);
        }
    }

    return critical_issues;
}

} // namespace uat
} // namespace turbo_snail