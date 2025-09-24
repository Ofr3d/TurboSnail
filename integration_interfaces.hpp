/**
 * @file integration_interfaces.hpp
 * @brief Integration interfaces for TurboSnail parallel development
 *
 * This file defines the API contracts and data structures for communication
 * between all 14 specialized agents working on the TurboSnail project.
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <chrono>
#include <variant>

namespace turbo_snail {
namespace integration {

//============================================================================
// Core Data Types (Shared across all agents)
//============================================================================

/**
 * @brief Unique identifier for any entity in the system
 */
using EntityID = std::string;

/**
 * @brief Timestamp with microsecond precision
 */
using Timestamp = std::chrono::microseconds;

/**
 * @brief Version information for compatibility checking
 */
struct VersionInfo {
    int major;
    int minor;
    int patch;
    std::string build_id;

    bool is_compatible(const VersionInfo& other) const {
        return major == other.major && minor >= other.minor;
    }
};

/**
 * @brief Result status for all operations
 */
enum class ResultStatus {
    SUCCESS,
    PARTIAL_SUCCESS,
    FAILURE,
    BLOCKED,
    RETRY_LATER
};

/**
 * @brief Standard result wrapper for all API calls
 */
template<typename T>
struct APIResult {
    ResultStatus status;
    T data;
    std::string message;
    Timestamp timestamp;

    bool is_success() const { return status == ResultStatus::SUCCESS; }
    bool is_failure() const { return status == ResultStatus::FAILURE; }
    bool can_retry() const { return status == ResultStatus::RETRY_LATER; }
};

//============================================================================
// Core Slicing Pipeline → GUI/UX Interfaces
//============================================================================

/**
 * @brief Mesh geometry data for visualization
 */
struct MeshGeometry {
    std::vector<float> vertices;
    std::vector<uint32_t> indices;
    std::vector<float> normals;
    std::vector<float> uvs;
    bounding_box_t bounds;
    size_t triangle_count;
};

/**
 * @brief Layer information for 3D visualization
 */
struct LayerData {
    int layer_number;
    double height;
    double thickness;
    std::vector<polygon_2d_t> polygons;
    std::vector<toolpath_segment_t> toolpaths;
    std::vector<support_structure_t> supports;
    double print_time_seconds;
    double material_volume_mm3;
};

/**
 * @brief Slicing progress and metrics
 */
struct SlicingProgress {
    double completion_percentage;
    std::string current_stage;
    size_t processed_triangles;
    size_t total_triangles;
    double elapsed_time_ms;
    double estimated_remaining_time_ms;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
};

/**
 * @brief Complete slicing results for GUI visualization
 */
struct SlicingResults {
    EntityID mesh_id;
    MeshGeometry geometry;
    std::vector<LayerData> layers;
    SlicingProgress progress;

    // Metrics for right panel
    struct Metrics {
        double total_print_time_minutes;
        double total_material_grams;
        double total_material_cost;
        size_t total_layer_count;
        double model_height_mm;
        double model_volume_mm3;
        double surface_area_mm2;

        // Quality metrics
        double overhang_angle_degrees;
        double support_volume_percentage;
        double bridging_distance_mm;

        // Performance metrics
        double slicing_time_ms;
        size_t peak_memory_usage_mb;
    } metrics;

    // Visualization state
    struct Visualization {
        bool show_layers;
        bool show_toolpaths;
        bool show_supports;
        bool show_overhangs;
        int highlighted_layer;
        float layer_opacity;

        // Color schemes
        struct Colors {
            float model_color[4];
            float support_color[4];
            float toolpath_color[4];
            float overhang_color[4];
        } colors;
    } visualization;
};

//============================================================================
// GUI/UX → Core Slicing Pipeline Interfaces
//============================================================================

/**
 * @brief User parameter updates with validation
 */
struct ParameterUpdate {
    std::string parameter_name;
    std::variant<double, int, bool, std::string> value;
    std::string validation_result;
    bool is_valid;
    bool requires_recalculation;

    // Context for validation
    struct Context {
        std::string material_profile;
        std::string printer_profile;
        std::string quality_preset;
        mesh_properties_t mesh_properties;
    } context;
};

/**
 * @brief User interaction events
 */
enum class UserInteraction {
    MESH_LOADED,
    MESH_TRANSFORMED,
    PARAMETER_CHANGED,
    SLICING_REQUESTED,
    PREVIEW_LAYER_CHANGED,
    EXPORT_REQUESTED,
    SETTINGS_RESET
};

/**
 * @brief User action with associated data
 */
struct UserAction {
    UserInteraction interaction_type;
    Timestamp timestamp;
    EntityID target_id;

    union {
        struct {
            std::string file_path;
            double scale_factor;
        } mesh_load;

        struct {
            ParameterUpdate parameter;
        } parameter_change;

        struct {
            int layer_number;
            bool show_all_layers;
        } layer_preview;

        struct {
            std::string export_path;
            std::string format;
        } export_request;
    } data;
};

/**
 * @brief GUI state for synchronization
 */
struct GUIState {
    struct Window {
        int width;
        int height;
        bool is_maximized;
        bool is_fullscreen;
    } window;

    struct Theme {
        std::string name;
        float primary_color[4];
        float secondary_color[4];
        float background_color[4];
        float text_color[4];
    } theme;

    struct Panels {
        bool left_sidebar_visible;
        bool right_panel_visible;
        bool top_ribbon_visible;
        float left_sidebar_width;
        float right_panel_width;
        float top_ribbon_height;
    } panels;

    struct Settings {
        std::string current_material;
        std::string current_printer;
        std::string current_quality;
        std::map<std::string, std::string> custom_parameters;
    } settings;
};

//============================================================================
// Performance Validation → All Teams Interfaces
//============================================================================

/**
 * @brief Performance metrics for any component
 */
struct PerformanceMetrics {
    struct Timing {
        double execution_time_ms;
        double cpu_time_ms;
        double gpu_time_ms;
        double io_time_ms;
    } timing;

    struct Memory {
        size_t peak_usage_mb;
        size_t current_usage_mb;
        size_t leak_detected_mb;
        std::vector<memory_allocation_t> allocations;
    } memory;

    struct GPU {
        double utilization_percentage;
        size_t memory_used_mb;
        size_t memory_total_mb;
        std::string gpu_name;
        bool is_acceleration_active;
    } gpu;

    struct Quality {
        double accuracy_score;
        double precision_score;
        double recall_score;
        std::vector<quality_issue_t> issues;
    } quality;

    Timestamp measurement_time;
    std::string component_name;
    VersionInfo component_version;
};

/**
 * @brief Benchmark results for comparison
 */
struct BenchmarkResults {
    std::string benchmark_name;
    std::vector<PerformanceMetrics> metrics;

    struct Comparison {
        double improvement_percentage;
        bool is_regression;
        bool is_significant;
        std::string analysis;
    } comparison;

    struct SystemInfo {
        std::string cpu_model;
        size_t cpu_cores;
        size_t ram_gb;
        std::string gpu_model;
        std::string os_version;
    } system_info;
};

/**
 * @brief Optimization recommendations
 */
struct OptimizationRecommendation {
    enum class Priority {
        CRITICAL,
        HIGH,
        MEDIUM,
        LOW
    };

    Priority priority;
    std::string component;
    std::string issue_description;
    std::string solution;
    double estimated_improvement_percentage;
    int implementation_complexity; // 1-10 scale
    bool is_quick_win;

    struct Implementation {
        std::vector<std::string> steps;
        std::vector<std::string> affected_files;
        std::vector<std::string> dependencies;
        double estimated_effort_hours;
    } implementation;
};

//============================================================================
// Production Readiness → All Teams Interfaces
//============================================================================

/**
 * @brief Test results for any component
 */
struct TestResults {
    enum class TestType {
        UNIT,
        INTEGRATION,
        SYSTEM,
        PERFORMANCE,
        SECURITY,
        ACCEPTANCE
    };

    TestType test_type;
    std::string test_name;
    ResultStatus status;

    struct Execution {
        int total_tests;
        int passed_tests;
        int failed_tests;
        int skipped_tests;
        double execution_time_ms;
    } execution;

    struct Coverage {
        double line_coverage_percentage;
        double branch_coverage_percentage;
        double function_coverage_percentage;
        std::vector<std::string> uncovered_lines;
    } coverage;

    struct Issues {
        std::vector<std::string> failures;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
    } issues;

    Timestamp completion_time;
};

/**
 * @brief Deployment readiness status
 */
struct DeploymentReadiness {
    enum class ReadinessLevel {
        NOT_READY,
        MINIMAL_VIABLE,
        PRODUCTION_READY,
        ENTERPRISE_READY
    };

    ReadinessLevel overall_readiness;

    struct ComponentStatus {
        std::string component_name;
        ReadinessLevel readiness;
        std::vector<std::string> blocking_issues;
        std::vector<std::string> recommendations;
        double quality_score; // 0.0 - 1.0
    };

    std::vector<ComponentStatus> components;

    struct Checklist {
        bool unit_tests_passing;
        bool integration_tests_passing;
        bool performance_benchmarks_met;
        bool security_scan_clean;
        bool documentation_complete;
        bool deployment_automation_ready;
        bool rollback_procedure_ready;
        bool monitoring_configured;
    } checklist;

    Timestamp assessment_time;
};

/**
 * @brief Security assessment results
 */
struct SecurityAssessment {
    enum class Severity {
        CRITICAL,
        HIGH,
        MEDIUM,
        LOW,
        INFO
    };

    struct Vulnerability {
        Severity severity;
        std::string cve_id;
        std::string description;
        std::string affected_component;
        std::string remediation;
        bool is_exploitable;
    };

    std::vector<Vulnerability> vulnerabilities;

    struct Compliance {
        bool gdpr_compliant;
        bool ccpa_compliant;
        bool soc2_compliant;
        bool iso27001_compliant;
        std::vector<std::string> compliance_gaps;
    } compliance;

    struct ScanInfo {
        std::string scanner_version;
        Timestamp scan_time;
        std::string scan_scope;
        int files_scanned;
    } scan_info;
};

//============================================================================
// Quality Assurance → All Teams Interfaces
//============================================================================

/**
 * @brief Quality metrics for any deliverable
 */
struct QualityMetrics {
    struct CodeQuality {
        double cyclomatic_complexity;
        double maintainability_index;
        double technical_debt_ratio;
        int code_smells;
        int duplicated_lines;
        std::vector<std::string> quality_issues;
    } code_quality;

    struct UserExperience {
        double ease_of_use_score;
        double learnability_score;
        double efficiency_score;
        double satisfaction_score;
        std::vector<std::string> usability_issues;
    } user_experience;

    struct Reliability {
        double mtbf_hours; // Mean time between failures
        double availability_percentage;
        int bug_count;
        int critical_bug_count;
        std::vector<std::string> known_issues;
    } reliability;

    Timestamp assessment_time;
    std::string assessor;
    double overall_quality_score; // 0.0 - 1.0
};

/**
 * @brief User acceptance testing results
 */
struct UATResults {
    std::string test_scenario;
    std::string user_profile;
    ResultStatus overall_result;

    struct TaskResult {
        std::string task_description;
        bool completed_successfully;
        double completion_time_seconds;
        int clicks_required;
        std::string user_feedback;
        std::vector<std::string> issues_encountered;
    };

    std::vector<TaskResult> task_results;

    struct Satisfaction {
        int overall_satisfaction; // 1-10 scale
        int ease_of_use; // 1-10 scale
        int efficiency; // 1-10 scale
        int recommendation_likelihood; // 1-10 scale
        std::string qualitative_feedback;
    } satisfaction;

    Timestamp test_date;
};

//============================================================================
// Project Management → All Teams Interfaces
//============================================================================

/**
 * @brief Project milestone status
 */
struct MilestoneStatus {
    std::string milestone_name;
    std::string description;
    Timestamp planned_date;
    Timestamp actual_date;
    ResultStatus status;

    struct Deliverables {
        std::vector<std::string> completed;
        std::vector<std::string> in_progress;
        std::vector<std::string> blocked;
        std::vector<std::string> not_started;
    } deliverables;

    struct Dependencies {
        std::vector<std::string> resolved;
        std::vector<std::string> pending;
        std::vector<std::string> at_risk;
    } dependencies;

    double completion_percentage;
    std::string status_notes;
};

/**
 * @brief Team resource allocation
 */
struct ResourceAllocation {
    struct TeamInfo {
        std::string team_name;
        int allocated_members;
        int active_members;
        double capacity_utilization; // 0.0 - 1.0
        std::vector<std::string> current_tasks;
        std::vector<std::string> upcoming_tasks;
    };

    std::vector<TeamInfo> teams;

    struct Constraints {
        bool has_resource_constraints;
        std::vector<std::string> bottlenecks;
        std::vector<std::string> resource_requests;
        double budget_utilization; // 0.0 - 1.0
    } constraints;

    Timestamp assessment_date;
};

//============================================================================
// API Contract Definitions
//============================================================================

/**
 * @brief Interface for Core Slicing Pipeline
 */
class ICoreSlicingPipeline {
public:
    virtual ~ICoreSlicingPipeline() = default;

    // Mesh processing
    virtual APIResult<MeshGeometry> load_mesh(const std::string& file_path) = 0;
    virtual APIResult<SlicingResults> slice_mesh(const MeshGeometry& mesh, const ParameterUpdate& parameters) = 0;
    virtual APIResult<SlicingProgress> get_slicing_progress(EntityID mesh_id) = 0;

    // Configuration
    virtual APIResult<std::vector<std::string>> get_available_materials() = 0;
    virtual APIResult<std::vector<std::string>> get_available_printers() = 0;
    virtual APIResult<std::vector<std::string>> get_quality_presets() = 0;

    // Version info
    virtual VersionInfo get_version() const = 0;
};

/**
 * @brief Interface for GUI/UX Components
 */
class IGUIUXComponents {
public:
    virtual ~IGUIUXComponents() = default;

    // Visualization
    virtual void update_visualization(const SlicingResults& results) = 0;
    virtual void show_progress(const SlicingProgress& progress) = 0;
    virtual void handle_user_action(const UserAction& action) = 0;

    // State management
    virtual GUIState get_gui_state() const = 0;
    virtual void set_gui_state(const GUIState& state) = 0;

    // Settings
    virtual void update_parameters(const std::vector<ParameterUpdate>& updates) = 0;
    virtual APIResult<std::vector<ParameterUpdate>> get_parameter_changes() = 0;

    // Version info
    virtual VersionInfo get_version() const = 0;
};

/**
 * @brief Interface for Performance Validation
 */
class IPerformanceValidation {
public:
    virtual ~IPerformanceValidation() = default;

    // Benchmarking
    virtual APIResult<BenchmarkResults> run_benchmark(const std::string& benchmark_name) = 0;
    virtual APIResult<PerformanceMetrics> measure_component(const std::string& component_name) = 0;

    // Analysis
    virtual std::vector<OptimizationRecommendation> get_optimization_recommendations() = 0;
    virtual APIResult<bool> is_performance_regression(const BenchmarkResults& current) = 0;

    // Monitoring
    virtual void start_monitoring(const std::string& component_name) = 0;
    virtual APIResult<PerformanceMetrics> get_current_metrics(const std::string& component_name) = 0;

    // Version info
    virtual VersionInfo get_version() const = 0;
};

/**
 * @brief Interface for Production Readiness
 */
class IProductionReadiness {
public:
    virtual ~IProductionReadiness() = default;

    // Testing
    virtual APIResult<TestResults> run_tests(TestResults::TestType test_type) = 0;
    virtual APIResult<DeploymentReadiness> assess_readiness() = 0;

    // Security
    virtual APIResult<SecurityAssessment> run_security_scan() = 0;
    virtual APIResult<bool> is_security_compliant() = 0;

    // Deployment
    virtual APIResult<bool> deploy_to_environment(const std::string& environment) = 0;
    virtual APIResult<bool> rollback_deployment() = 0;

    // Version info
    virtual VersionInfo get_version() const = 0;
};

/**
 * @brief Interface for Quality Assurance
 */
class IQualityAssurance {
public:
    virtual ~IQualityAssurance() = default;

    // Quality assessment
    virtual APIResult<QualityMetrics> assess_quality(const std::string& component_name) = 0;
    virtual APIResult<UATResults> run_uat(const std::string& scenario_name) = 0;

    // Standards compliance
    virtual APIResult<bool> meets_quality_standards(const std::string& standard_name) = 0;
    virtual std::vector<std::string> get_quality_issues(const std::string& component_name) = 0;

    // Reporting
    virtual std::string generate_quality_report() = 0;
    virtual APIResult<bool> is_release_ready() = 0;

    // Version info
    virtual VersionInfo get_version() const = 0;
};

/**
 * @brief Interface for Project Management
 */
class IProjectManagement {
public:
    virtual ~IProjectManagement() = default;

    // Milestone tracking
    virtual APIResult<MilestoneStatus> get_milestone_status(const std::string& milestone_name) = 0;
    virtual APIResult<bool> update_milestone_status(const MilestoneStatus& status) = 0;

    // Resource management
    virtual APIResult<ResourceAllocation> get_resource_allocation() = 0;
    virtual APIResult<bool> allocate_resources(const ResourceAllocation& allocation) = 0;

    // Reporting
    virtual std::string generate_progress_report() = 0;
    virtual std::vector<std::string> get_blocking_issues() = 0;

    // Version info
    virtual VersionInfo get_version() const = 0;
};

//============================================================================
// Event Bus for Cross-Team Communication
//============================================================================

/**
 * @brief Event types for cross-team communication
 */
enum class EventType {
    MESH_LOADED,
    SLICING_STARTED,
    SLICING_PROGRESS,
    SLICING_COMPLETED,
    SLICING_FAILED,
    PARAMETER_CHANGED,
    GUI_STATE_CHANGED,
    PERFORMANCE_WARNING,
    QUALITY_ISSUE_DETECTED,
    TEST_RESULTS_AVAILABLE,
    MILESTONE_UPDATED,
    RESOURCE_ALLOCATION_CHANGED
};

/**
 * @brief Event data wrapper
 */
struct Event {
    EventType type;
    Timestamp timestamp;
    EntityID source_id;
    EntityID target_id;
    std::variant<
        MeshGeometry,
        SlicingProgress,
        SlicingResults,
        ParameterUpdate,
        GUIState,
        PerformanceMetrics,
        QualityMetrics,
        TestResults,
        MilestoneStatus,
        ResourceAllocation
    > data;

    std::map<std::string, std::string> metadata;
};

/**
 * @brief Event subscriber interface
 */
class IEventSubscriber {
public:
    virtual ~IEventSubscriber() = default;
    virtual void handle_event(const Event& event) = 0;
    virtual std::vector<EventType> get_subscribed_types() const = 0;
};

/**
 * @brief Event publisher interface
 */
class IEventPublisher {
public:
    virtual ~IEventPublisher() = default;
    virtual void publish_event(const Event& event) = 0;
    virtual void subscribe(IEventSubscriber* subscriber) = 0;
    virtual void unsubscribe(IEventSubscriber* subscriber) = 0;
};

} // namespace integration
} // namespace turbo_snail