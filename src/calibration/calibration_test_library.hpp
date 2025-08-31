#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/presets/preset_manager.hpp"
#include "../ai/optimization/genetic_optimizer.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

namespace mako {
namespace calibration {

/**
 * @brief Advanced Calibration Test Library
 * 
 * Comprehensive calibration system surpassing OrcaSlicer with:
 * - AI-guided calibration workflows
 * - Automated result analysis
 * - Smart parameter optimization
 * - Progressive calibration sequences
 * - Multi-material calibration
 * - Real-time feedback integration
 */
class CalibrationTestLibrary {
public:
    /**
     * @brief Calibration test categories
     */
    enum class CalibrationCategory {
        // Basic calibration tests
        FIRST_LAYER_CALIBRATION,    // Bed leveling and adhesion
        FLOW_RATE_CALIBRATION,      // Extrusion multiplier tuning
        TEMPERATURE_CALIBRATION,    // Optimal temperature finding
        RETRACTION_CALIBRATION,     // Retraction distance/speed
        
        // Advanced mechanical tests
        DIMENSIONAL_ACCURACY,       // Size and tolerance testing
        BRIDGE_CALIBRATION,         // Bridging capability
        OVERHANG_CALIBRATION,       // Overhang angle limits
        SUPPORT_CALIBRATION,        // Support settings optimization
        
        // Speed and quality tests
        SPEED_CALIBRATION,          // Maximum reliable speeds
        ACCELERATION_TUNING,        // Motion system limits
        JERK_CALIBRATION,          // Jerk/junction deviation
        PRESSURE_ADVANCE,          // Linear advance calibration
        
        // Material-specific tests
        MATERIAL_CHARACTERIZATION,  // Complete material profiling
        ADHESION_TESTS,            // Bed adhesion optimization
        WARPING_TESTS,             // Warping prevention
        STRINGING_TESTS,           // Stringing elimination
        
        // AI-enhanced calibration
        AI_GUIDED_OPTIMIZATION,     // Full AI-driven calibration
        MULTI_OBJECTIVE_TUNING,     // Quality vs speed optimization
        FAILURE_MODE_ANALYSIS,      // Identifying failure causes
        PREDICTIVE_CALIBRATION,     // AI-predicted optimal settings
        
        // Advanced features
        MULTI_MATERIAL_CALIBRATION, // Multi-color/material tests
        COMPOSITE_TESTING,          // Advanced material testing
        SURFACE_FINISH_OPTIMIZATION,// Surface quality tuning
        POST_PROCESSING_TESTS       // Post-processing integration
    };
    
    /**
     * @brief Individual calibration test definition
     */
    struct CalibrationTest {
        std::string id;                    // Unique test identifier
        std::string name;                  // Display name
        std::string description;           // Detailed description
        CalibrationCategory category;      // Test category
        
        // Test characteristics
        std::vector<std::string> prerequisites;      // Required prior tests
        std::vector<std::string> tested_parameters;  // Parameters being calibrated
        std::string difficulty_level;     // "beginner", "intermediate", "advanced"
        std::chrono::minutes estimated_time;         // Estimated completion time
        
        // Test model information
        std::string model_file_path;       // Path to test model STL
        geometry::Point3D model_dimensions; // Model size
        double material_usage_grams;       // Estimated material usage
        
        // Parameter ranges to test
        struct ParameterRange {
            std::string parameter_name;
            double min_value;
            double max_value;
            double step_size;
            int total_variations;
        };
        std::vector<ParameterRange> parameter_ranges;
        
        // Test execution settings
        bool requires_manual_measurement;  // Needs user measurement
        bool supports_auto_analysis;      // AI can analyze results
        bool generates_gcode_variations;   // Creates multiple test prints
        
        // Analysis and results
        struct ExpectedOutcome {
            std::string success_criteria;
            std::vector<std::string> measurement_points;
            std::string analysis_method;  // "visual", "measurement", "ai_analysis"
        } expected_outcome;
        
        // UI and guidance
        std::string preparation_instructions; // Setup instructions
        std::string execution_guide;         // How to run the test
        std::string result_interpretation;   // How to read results
        std::vector<std::string> troubleshooting_tips;
        
        // Advanced features
        bool supports_multi_material = false;
        bool requires_camera = false;
        bool supports_real_time_monitoring = false;
        std::string ai_analysis_model;      // AI model for result analysis
    };
    
    /**
     * @brief Calibration workflow - sequence of related tests
     */
    struct CalibrationWorkflow {
        std::string id;
        std::string name;
        std::string description;
        std::vector<std::string> test_sequence;    // Ordered list of test IDs
        std::string target_outcome;               // Overall workflow goal
        
        // Workflow characteristics
        std::chrono::hours total_estimated_time;
        std::string skill_level_required;
        bool is_ai_guided;                        // AI provides guidance
        bool supports_automation;                // Can run with minimal intervention
        
        // Prerequisites and requirements
        std::vector<std::string> required_equipment;
        std::vector<std::string> optional_equipment;
        std::string material_requirements;
        
        // Progress tracking
        struct WorkflowStep {
            std::string test_id;
            bool is_optional;
            std::string completion_criteria;
            std::vector<std::string> next_step_conditions;
        };
        std::vector<WorkflowStep> workflow_steps;
    };
    
    /**
     * @brief Calibration results and analysis
     */
    struct CalibrationResult {
        std::string test_id;
        std::string test_run_id;              // Unique run identifier
        std::chrono::system_clock::time_point timestamp;
        
        // Test parameters and settings
        std::unordered_map<std::string, double> tested_parameters;
        std::string printer_model;
        std::string material_type;
        std::string filament_brand;
        
        // Measurements and observations
        std::unordered_map<std::string, double> measurements;
        std::vector<std::string> visual_observations;
        std::vector<std::string> image_paths;     // Photos of test results
        
        // Analysis results
        double success_score;                    // Overall success (0-1)
        std::string optimal_value_found;         // Best parameter value
        std::vector<std::string> recommendations;
        
        // AI analysis (if available)
        struct AIAnalysis {
            double confidence_level;
            std::string analysis_summary;
            std::vector<std::string> detected_issues;
            std::unordered_map<std::string, double> suggested_adjustments;
            std::string quality_assessment;
        } ai_analysis;
        
        // Quality metrics
        double dimensional_accuracy = 0.0;
        double surface_quality = 0.0;
        double print_reliability = 0.0;
        
        // Notes and comments
        std::string user_notes;
        std::vector<std::string> observed_problems;
        std::string recommended_next_steps;
    };
    
    /**
     * @brief Constructor
     */
    CalibrationTestLibrary();
    
    /**
     * @brief Initialize calibration library
     * @return true if initialization successful
     */
    bool initialize();
    
    // Test Discovery and Selection
    
    /**
     * @brief Get all available calibration tests
     * @param category Filter by category (empty for all)
     * @return Vector of available tests
     */
    std::vector<CalibrationTest> get_available_tests(
        CalibrationCategory category = static_cast<CalibrationCategory>(-1)) const;
    
    /**
     * @brief Get recommended tests for specific scenario
     * @param printer_model Target printer
     * @param material_type Target material
     * @param user_experience User experience level
     * @param available_time Available time for calibration
     * @return Recommended calibration sequence
     */
    std::vector<CalibrationTest> get_recommended_tests(
        const std::string& printer_model,
        const std::string& material_type,
        const std::string& user_experience = "intermediate",
        std::chrono::hours available_time = std::chrono::hours(2)) const;
    
    /**
     * @brief Get AI-optimized calibration workflow
     * @param optimization_goal Goal ("speed", "quality", "reliability", "balanced")
     * @param current_setup Current printer and material setup
     * @return AI-generated optimal workflow
     */
    CalibrationWorkflow generate_ai_workflow(
        const std::string& optimization_goal,
        const std::unordered_map<std::string, std::string>& current_setup) const;
    
    /**
     * @brief Get prerequisite tests for a specific test
     * @param test_id Target test identifier
     * @return Required prerequisite tests
     */
    std::vector<CalibrationTest> get_prerequisite_tests(const std::string& test_id) const;
    
    // Test Execution
    
    /**
     * @brief Generate calibration test models
     * @param test_id Test identifier
     * @param parameter_variations Parameter values to test
     * @return Vector of generated test models
     */
    std::vector<geometry::Mesh> generate_test_models(
        const std::string& test_id,
        const std::unordered_map<std::string, std::vector<double>>& parameter_variations) const;
    
    /**
     * @brief Generate G-code for calibration test
     * @param test_id Test identifier
     * @param base_preset Base preset to modify
     * @param parameter_values Specific parameter values for this test
     * @return Generated G-code
     */
    std::string generate_calibration_gcode(
        const std::string& test_id,
        const presets::PresetManager::PresetContent& base_preset,
        const std::unordered_map<std::string, double>& parameter_values) const;
    
    /**
     * @brief Start calibration test execution
     * @param test_id Test to execute
     * @param settings Test execution settings
     * @return Test run identifier
     */
    std::string start_calibration_test(
        const std::string& test_id,
        const std::unordered_map<std::string, std::string>& settings);
    
    /**
     * @brief Monitor calibration test progress
     * @param test_run_id Test run identifier
     * @return Current progress and status
     */
    struct TestProgress {
        double completion_percentage;
        std::string current_phase;
        std::vector<std::string> completed_variations;
        std::vector<std::string> remaining_variations;
        std::chrono::minutes estimated_remaining_time;
    };
    
    TestProgress get_test_progress(const std::string& test_run_id) const;
    
    // AI-Enhanced Result Analysis
    
    /**
     * @brief Analyze calibration test results with AI
     * @param test_run_id Test run identifier
     * @param measurement_data Manual measurements from user
     * @param image_paths Paths to result photos
     * @return AI analysis results
     */
    CalibrationResult::AIAnalysis analyze_results_with_ai(
        const std::string& test_run_id,
        const std::unordered_map<std::string, double>& measurement_data,
        const std::vector<std::string>& image_paths) const;
    
    /**
     * @brief Auto-detect optimal parameter value from test results
     * @param test_results Results from parameter sweep
     * @param optimization_criteria What to optimize for
     * @return Optimal parameter value and confidence
     */
    std::pair<double, double> detect_optimal_parameter(
        const std::vector<CalibrationResult>& test_results,
        const std::string& optimization_criteria) const;
    
    /**
     * @brief Generate calibration report
     * @param test_results All test results
     * @param format Report format ("pdf", "html", "json")
     * @return Path to generated report
     */
    std::string generate_calibration_report(
        const std::vector<CalibrationResult>& test_results,
        const std::string& format = "pdf") const;
    
    // Advanced Calibration Features
    
    /**
     * @brief Multi-material calibration sequence
     * @param materials List of materials to calibrate
     * @param printer_config Printer configuration
     * @return Multi-material calibration workflow
     */
    CalibrationWorkflow generate_multi_material_workflow(
        const std::vector<std::string>& materials,
        const std::unordered_map<std::string, std::string>& printer_config) const;
    
    /**
     * @brief Failure mode analysis
     * @param failed_prints Information about failed prints
     * @return Diagnostic tests to identify issues
     */
    std::vector<CalibrationTest> diagnose_print_failures(
        const std::vector<std::string>& failed_prints) const;
    
    /**
     * @brief Predictive calibration based on similar setups
     * @param printer_model Target printer
     * @param material_type Target material
     * @return Predicted optimal parameters from similar setups
     */
    std::unordered_map<std::string, double> predict_optimal_parameters(
        const std::string& printer_model,
        const std::string& material_type) const;
    
    // Built-in Calibration Tests
    
    /**
     * @brief Load standard calibration test library
     */
    void load_standard_tests();
    
    /**
     * @brief Load advanced/experimental tests
     */
    void load_advanced_tests();
    
    /**
     * @brief Get specific built-in test by name
     * @param test_name Name of built-in test
     * @return Test definition
     */
    CalibrationTest get_builtin_test(const std::string& test_name) const;
    
    // Community and Sharing
    
    /**
     * @brief Share calibration results with community
     * @param results Results to share
     * @param include_settings Whether to include printer/material settings
     * @return true if shared successfully
     */
    bool share_results_with_community(const CalibrationResult& results,
                                     bool include_settings = false);
    
    /**
     * @brief Get community calibration data
     * @param printer_model Printer model
     * @param material_type Material type
     * @return Community-averaged optimal parameters
     */
    std::unordered_map<std::string, double> get_community_data(
        const std::string& printer_model,
        const std::string& material_type) const;
    
    // Event Callbacks
    
    using CalibrationStartedCallback = std::function<void(const std::string& test_id)>;
    using CalibrationCompletedCallback = std::function<void(const CalibrationResult& result)>;
    using ProgressUpdateCallback = std::function<void(const TestProgress& progress)>;
    
    void set_calibration_started_callback(CalibrationStartedCallback callback);
    void set_calibration_completed_callback(CalibrationCompletedCallback callback);
    void set_progress_update_callback(ProgressUpdateCallback callback);
    
private:
    std::unordered_map<std::string, CalibrationTest> available_tests_;
    std::unordered_map<std::string, CalibrationWorkflow> workflows_;
    std::unordered_map<std::string, CalibrationResult> test_results_;
    std::unordered_map<std::string, TestProgress> active_tests_;
    
    // AI analysis models
    std::unique_ptr<ai::neural::PathPredictor> result_analyzer_;
    
    // Callbacks
    CalibrationStartedCallback calibration_started_callback_;
    CalibrationCompletedCallback calibration_completed_callback_;
    ProgressUpdateCallback progress_update_callback_;
    
    // Internal methods
    void initialize_standard_tests();
    void initialize_advanced_tests();
    CalibrationTest create_flow_rate_test();
    CalibrationTest create_temperature_tower_test();
    CalibrationTest create_retraction_test();
    CalibrationTest create_dimensional_accuracy_test();
    CalibrationTest create_ai_guided_optimization_test();
    
    // Test model generators
    geometry::Mesh generate_temperature_tower_model(const std::vector<int>& temperatures);
    geometry::Mesh generate_flow_rate_test_model(const std::vector<double>& flow_rates);
    geometry::Mesh generate_retraction_test_model(const std::vector<double>& distances);
    geometry::Mesh generate_dimensional_test_model(const std::vector<double>& scales);
    
    // Analysis helpers
    double calculate_dimensional_accuracy(const std::unordered_map<std::string, double>& measurements);
    double assess_surface_quality_from_images(const std::vector<std::string>& image_paths);
    std::vector<std::string> detect_print_issues_ai(const std::vector<std::string>& image_paths);
};

} // namespace calibration
} // namespace mako