/**
 * @file ai_integration_layer.hpp
 * @brief AI Integration Layer for TurboSnail Toolpath Optimization
 *
 * Seamless integration of AI optimization with existing G-code generation pipeline:
 * - Bridge between AI optimizers and toolpath planning
 * - Configuration management for AI features
 * - Performance monitoring and validation
 * - Compatibility with existing printer profiles
 */

#pragma once

#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <chrono>

#include "ai_toolpath_optimizer.hpp"
#include "smart_corner_optimizer.hpp"
#include "real_time_adaptation_system.hpp"
#include "toolpath_planner.hpp"
#include "../output/gcode_generator.hpp"
#include "../core/config/printer_profile.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace ai {

/**
 * @brief AI integration configuration
 */
struct AIIntegrationConfig {
    // AI optimization levels
    OptimizationLevel optimization_level = OptimizationLevel::ADVANCED;
    AdaptationMode adaptation_mode = AdaptationMode::BALANCED;

    // Feature toggles
    bool enable_ai_optimization = true;
    bool enable_corner_optimization = true;
    bool enable_real_time_adaptation = false;
    bool enable_overextrusion_prevention = true;
    bool enable_vibration_damping = true;
    bool enable_quality_prediction = true;

    // Performance settings
    bool enable_performance_monitoring = true;
    bool enable_validation_system = true;
    bool enable_progress_reporting = true;

    // Output settings
    bool include_ai_comments_in_gcode = true;
    bool export_optimization_reports = true;
    bool enable_detailed_logging = true;

    // Compatibility settings
    bool maintain_backward_compatibility = true;
    bool enable_legacy_fallback = true;
    std::string compatibility_mode = "enhanced"; // "legacy", "enhanced", "ai_only"

    // Resource management
    size_t max_memory_usage_mb = 1024;    // Maximum memory usage
    int max_processing_threads = 4;       // Maximum threads for parallel processing
    bool enable_gpu_acceleration = false;  // Enable GPU processing if available

    // Learning and adaptation
    bool enable_online_learning = true;
    std::string model_data_path = "./ai_models/";
    bool save_training_data = false;
    std::string training_data_path = "./training_data/";
};

/**
 * @brief Integration performance metrics
 */
struct IntegrationPerformanceMetrics {
    // Processing metrics
    double total_processing_time = 0.0;          // Total time spent in AI optimization
    double optimization_time = 0.0;              // Time spent in optimization algorithms
    double integration_time = 0.0;                // Time spent in integration layer
    double gcode_generation_time = 0.0;          // Time spent in G-code generation

    // Quality metrics
    double quality_improvement_score = 0.0;       // Overall quality improvement (0-1)
    double speed_improvement_score = 0.0;        // Overall speed improvement (0-1)
    double reliability_score = 1.0;                // System reliability score (0-1)

    // Resource usage
    size_t peak_memory_usage_mb = 0;             // Peak memory usage
    double cpu_utilization = 0.0;                 // CPU utilization percentage
    int active_threads = 0;                       // Number of active threads

    // AI-specific metrics
    size_t segments_optimized = 0;               // Number of segments AI-optimized
    size_t corners_handled = 0;                   // Number of corners specially handled
    size_t adaptations_made = 0;                  // Number of real-time adaptations
    double average_confidence = 0.0;              // Average AI confidence score

    // Error handling
    size_t optimization_errors = 0;              // Number of optimization errors
    size_t fallback_to_legacy = 0;               // Number of times fell back to legacy mode
    std::vector<std::string> error_messages;     // Error message history

    // Timing breakdown
    std::chrono::system_clock::time_point processing_start;
    std::chrono::system_clock::time_point processing_end;
};

/**
 * @brief Integration validation result
 */
struct IntegrationValidationResult {
    bool is_valid = true;
    double validation_score = 1.0;               // Overall validation score (0-1)
    std::vector<std::string> validation_issues;  // Issues found during validation
    std::vector<std::string> recommendations;     // Recommendations for improvement

    // Compatibility checks
    bool printer_profile_compatible = true;       // Compatible with printer profile
    bool gcode_compatible = true;                 // Generated G-code is compatible
    bool performance_acceptable = true;           // Performance is within acceptable limits
    bool quality_standards_met = true;           // Quality standards are met

    // Detailed validation metrics
    double speed_optimization_valid = 1.0;      // Speed optimization validation
    double quality_optimization_valid = 1.0;    // Quality optimization validation
    double corner_handling_valid = 1.0;          // Corner handling validation
    double adaptation_system_valid = 1.0;        // Adaptation system validation
};

/**
 * @brief AI Integration Layer - Main integration interface
 */
class AIIntegrationLayer {
public:
    /**
     * @brief Constructor
     * @param config Integration configuration
     */
    explicit AIIntegrationLayer(const AIIntegrationConfig& config = AIIntegrationConfig());

    /**
     * @brief Destructor
     */
    ~AIIntegrationLayer();

    /**
     * @brief Initialize the AI integration layer
     * @param base_toolpath_planner Base toolpath planner (legacy system)
     * @param base_gcode_generator Base G-code generator
     * @return True if initialization successful
     */
    bool initialize(std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
                   std::shared_ptr<output::GCodeGenerator> base_gcode_generator);

    /**
     * @brief Process toolpaths with AI optimization
     * @param layers Input layers
     * @param base_params Base toolpath parameters
     * @param printer_profile Printer profile for compatibility
     * @return AI-optimized toolpaths
     */
    geometry::ToolpathPlanningResult process_toolpaths(
        const std::vector<geometry::Layer>& layers,
        const geometry::ToolpathParameters& base_params,
        const config::PrinterProfile& printer_profile);

    /**
     * @brief Generate G-code with AI optimizations
     * @param optimized_toolpaths AI-optimized toolpaths
     * @param gcode_settings G-code generation settings
     * @return Generated G-code with AI optimizations
     */
    output::GCodeResult generate_optimized_gcode(
        const geometry::ToolpathPlanningResult& optimized_toolpaths,
        const output::GCodeSettings& gcode_settings);

    /**
     * @brief Get integration performance metrics
     * @return Performance metrics
     */
    IntegrationPerformanceMetrics get_performance_metrics() const;

    /**
     * @brief Validate the integration system
     * @return Validation result
     */
    IntegrationValidationResult validate_integration() const;

    /**
     * @brief Export integration report
     * @param filepath Output file path
     * @return True if export successful
     */
    bool export_integration_report(const std::string& filepath) const;

    /**
     * @brief Update configuration
     * @param new_config New configuration
     */
    void update_configuration(const AIIntegrationConfig& new_config);

    /**
     * @brief Get current configuration
     * @return Current configuration
     */
    AIIntegrationConfig get_configuration() const;

    /**
     * @brief Enable/disable specific AI features
     * @param feature_name Name of the feature
     * @param enabled Whether to enable the feature
     */
    void set_feature_enabled(const std::string& feature_name, bool enabled);

    /**
     * @brief Check if a feature is enabled
     * @param feature_name Name of the feature
     * @return True if feature is enabled
     */
    bool is_feature_enabled(const std::string& feature_name) const;

    /**
     * @brief Set progress callback for processing
     * @param callback Progress callback function
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Set status callback for real-time updates
     * @param callback Status callback function
     */
    void set_status_callback(std::function<void(const std::string&)> callback);

private:
    // Core processing methods
    geometry::ToolpathPlanningResult apply_ai_optimization(
        const std::vector<geometry::Layer>& layers,
        const geometry::ToolpathParameters& base_params);

    geometry::ToolpathPlanningResult apply_legacy_fallback(
        const std::vector<geometry::Layer>& layers,
        const geometry::ToolpathParameters& base_params);

    // AI system management
    bool initialize_ai_systems();
    bool initialize_ai_optimizer();
    bool initialize_corner_optimizer();
    bool initialize_adaptation_system();
    bool validate_printer_compatibility(const config::PrinterProfile& profile);

    // Processing coordination
    void coordinate_optimization_pipeline(const std::vector<geometry::Layer>& layers);
    void monitor_processing_performance();
    void handle_optimization_errors(const std::string& error_message);

    // Validation and compatibility
    IntegrationValidationResult validate_toolpath_result(
        const geometry::ToolpathPlanningResult& result) const;

    IntegrationValidationResult validate_gcode_result(
        const output::GCodeResult& result) const;

    bool validate_printer_profile_compatibility(
        const config::PrinterProfile& profile) const;

    // Performance monitoring
    void update_performance_metrics(const std::string& operation, double duration);
    void calculate_final_performance_metrics();
    void log_performance_summary();

    // Configuration management
    void apply_configuration_changes();
    void validate_configuration();
    std::vector<std::string> get_supported_features() const;

    // G-code enhancement
    output::GCodeResult enhance_gcode_with_ai_data(
        const output::GCodeResult& base_result,
        const geometry::ToolpathPlanningResult& optimized_toolpaths);

    std::string generate_ai_gcode_comments(
        const geometry::ToolpathPlanningResult& optimized_toolpaths) const;

    // Resource management
    bool check_resource_availability();
    void manage_memory_usage();
    void optimize_thread_usage();

    // Error handling and recovery
    void handle_integration_error(const std::string& error_message);
    bool attempt_recovery(const std::string& error_type);
    void log_integration_error(const std::string& error_message);

    // Utility methods
    void update_progress(double progress, const std::string& status = "");
    void update_status(const std::string& status);
    void log_integration_event(const std::string& event);

    // Member variables
    AIIntegrationConfig config_;
    IntegrationPerformanceMetrics performance_metrics_;
    IntegrationValidationResult last_validation_result_;

    // External system references
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner_;
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator_;

    // AI system components
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer_;
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer_;
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system_;

    // Processing state
    bool is_initialized_ = false;
    bool is_processing_ = false;
    std::string current_operation_ = "idle";
    double current_progress_ = 0.0;

    // Callbacks
    std::function<void(double)> progress_callback_;
    std::function<void(const std::string&)> status_callback_;

    // Error handling
    std::vector<std::string> error_history_;
    size_t consecutive_errors_ = 0;
    bool error_recovery_mode_ = false;

    // Feature flags
    std::unordered_map<std::string, bool> feature_flags_;
};

/**
 * @brief Factory functions for creating configured integration layers
 */

/**
 * @brief Create basic AI integration layer
 * @param base_toolpath_planner Base toolpath planner
 * @param base_gcode_generator Base G-code generator
 * @return Basic AI integration layer
 */
std::unique_ptr<AIIntegrationLayer> create_basic_ai_integration(
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator);

/**
 * @brief Create advanced AI integration layer
 * @param base_toolpath_planner Base toolpath planner
 * @param base_gcode_generator Base G-code generator
 * @return Advanced AI integration layer
 */
std::unique_ptr<AIIntegrationLayer> create_advanced_ai_integration(
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator);

/**
 * @brief Create ultimate AI integration layer with all features
 * @param base_toolpath_planner Base toolpath planner
 * @param base_gcode_generator Base G-code generator
 * @return Ultimate AI integration layer
 */
std::unique_ptr<AIIntegrationLayer> create_ultimate_ai_integration(
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator);

/**
 * @brief Create custom AI integration layer with specific configuration
 * @param config Custom configuration
 * @param base_toolpath_planner Base toolpath planner
 * @param base_gcode_generator Base G-code generator
 * @return Custom AI integration layer
 */
std::unique_ptr<AIIntegrationLayer> create_custom_ai_integration(
    const AIIntegrationConfig& config,
    std::shared_ptr<geometry::ToolpathPlanner> base_toolpath_planner,
    std::shared_ptr<output::GCodeGenerator> base_gcode_generator);

} // namespace ai
} // namespace turbo_snail