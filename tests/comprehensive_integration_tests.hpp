/**
 * @file comprehensive_integration_tests.hpp
 * @brief Complete integration test automation for TurboSnail
 *
 * This module provides comprehensive integration testing for all workflows:
 * - End-to-end slicing pipeline validation
 * - Multi-format file processing automation
 * - GPU acceleration integration testing
 * - Multi-material workflow validation
 * - Printer connectivity integration
 * - UI interaction and user workflows
 * - Configuration and preset management
 * - Error handling and recovery scenarios
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <future>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <fstream>
#include <filesystem>

#include "testing_framework.hpp"
#include "../engine/slice_engine.hpp"
#include "../engine/gpu_slicer.hpp"
#include "../input/multi_format_loader.hpp"
#include "../output/gcode_generator.hpp"
#include "../config/gcode/print_config.hpp"
#include "../application/slicer_app.hpp"

namespace turbo_snail {
namespace testing {

/**
 * @brief Integration test scenarios
 */
enum class IntegrationScenario {
    STL_TO_GCODE,             // Complete STL to G-code workflow
    GPU_ACCELERATION,         // GPU acceleration integration
    MULTI_FORMAT_PROCESSING,  // Multiple file format processing
    MULTI_MATERIAL_WORKFLOW,  // Multi-material AMS/MMU integration
    PRINTER_CONNECTIVITY,     // Printer discovery and communication
    UI_WORKFLOW,             // UI interaction and user workflows
    CONFIGURATION_MANAGEMENT, // Configuration and preset management
    ERROR_RECOVERY,           // Error handling and recovery scenarios
    PERFORMANCE_WORKFLOW,     // Performance-optimized workflows
    BATCH_PROCESSING,        // Batch file processing
    CLOUD_INTEGRATION,       // Cloud sync and management
    MOBILE_API_INTEGRATION   // Mobile ecosystem integration
};

/**
 * @brief Integration test configuration
 */
struct IntegrationTestConfig {
    IntegrationScenario scenario;
    std::string test_name;
    std::string description;
    std::chrono::milliseconds timeout;
    std::vector<std::string> input_files;
    std::unordered_map<std::string, std::string> parameters;
    bool enable_gpu_acceleration;
    bool enable_performance_monitoring;
    bool enable_memory_tracking;
    bool enable_network_simulation;
    bool enable_error_injection;

    IntegrationTestConfig() : scenario(IntegrationScenario::STL_TO_GCODE),
                             timeout(std::chrono::milliseconds(30000)),
                             enable_gpu_acceleration(true),
                             enable_performance_monitoring(true),
                             enable_memory_tracking(true),
                             enable_network_simulation(false),
                             enable_error_injection(false) {}
};

/**
 * @brief Integration test result with detailed metrics
 */
struct IntegrationTestResult {
    IntegrationTestConfig config;
    TestResult result;
    std::chrono::milliseconds execution_time;
    std::string message;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;

    // Performance metrics
    double total_processing_time_ms;
    double memory_usage_peak_mb;
    double cpu_utilization_percent;
    double gpu_utilization_percent;
    size_t files_processed;
    size_t errors_encountered;

    // Workflow-specific metrics
    std::unordered_map<std::string, double> workflow_metrics;
    std::unordered_map<std::string, std::string> additional_info;

    IntegrationTestResult() : result(TestResult::PASSED), execution_time(0),
                             total_processing_time_ms(0), memory_usage_peak_mb(0),
                             cpu_utilization_percent(0), gpu_utilization_percent(0),
                             files_processed(0), errors_encountered(0) {}
};

/**
 * @brief End-to-end slicing workflow tests
 */
class EndToEndWorkflowTests {
public:
    static IntegrationTestResult test_complete_stl_to_gcode_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_obj_to_gcode_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_3mf_to_gcode_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_step_to_gcode_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_batch_processing_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_error_recovery_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_parameter_validation_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_quality_preset_workflow(const IntegrationTestConfig& config);

private:
    static bool validate_gcode_output(const std::string& gcode, const std::string& expected_patterns);
    static bool validate_slicing_parameters(const config::PrintConfig& config);
    static bool validate_workflow_completeness(const IntegrationTestResult& result);
    static std::vector<std::string> extract_workflow_phases(const IntegrationTestConfig& config);
};

/**
 * @brief GPU acceleration integration tests
 */
class GPUAccelerationIntegrationTests {
public:
    static IntegrationTestResult test_gpu_cpu_fallback_integration(const IntegrationTestConfig& config);
    static IntegrationTestResult test_gpu_performance_scaling(const IntegrationTestConfig& config);
    static IntegrationTestResult test_gpu_memory_management(const IntegrationTestConfig& config);
    static IntegrationTestResult test_gpu_concurrent_processing(const IntegrationTestConfig& config);
    static IntegrationTestResult test_gpu_error_recovery(const IntegrationTestConfig& config);
    static IntegrationTestResult test_gpu_resource_optimization(const IntegrationTestConfig& config);

private:
    static bool validate_gpu_speedup(const IntegrationTestResult& result);
    static bool validate_memory_efficiency(const IntegrationTestResult& result);
    static bool validate_concurrent_operations(const IntegrationTestResult& result);
    static void simulate_gpu_failure();
    static void simulate_memory_pressure();
};

/**
 * @brief Multi-format file processing tests
 */
class MultiFormatProcessingTests {
public:
    static IntegrationTestResult test_format_detection_automation(const IntegrationTestConfig& config);
    static IntegrationTestResult test_cross_format_consistency(const IntegrationTestConfig& config);
    static IntegrationTestResult test_large_file_processing(const IntegrationTestConfig& config);
    static IntegrationTestResult test_corrupted_file_handling(const IntegrationTestConfig& config);
    static IntegrationTestResult test_format_conversion_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_metadata_preservation(const IntegrationTestConfig& config);

private:
    static bool validate_format_detection(const std::string& file_path, const std::string& expected_format);
    static bool validate_cross_format_consistency(const std::vector<std::string>& output_files);
    static bool validate_metadata_preservation(const std::string& original_file, const std::string& processed_file);
    static std::string generate_corrupted_file(const std::string& original_format);
};

/**
 * @brief Multi-material workflow tests
 */
class MultiMaterialWorkflowTests {
public:
    static IntegrationTestResult test_ams_system_integration(const IntegrationTestConfig& config);
    static IntegrationTestResult test_mmu_workflow_validation(const IntegrationTestConfig& config);
    static IntegrationTestResult test_material_change_optimization(const IntegrationTestConfig& config);
    static IntegrationTestResult test_purge_tower_generation(const IntegrationTestConfig& config);
    static IntegrationTestResult test_multi_material_quality_validation(const IntegrationTestConfig& config);
    static IntegrationTestResult test_spool_management_integration(const IntegrationTestConfig& config);

private:
    static bool validate_material_change_positions(const std::string& gcode);
    static bool validate_purge_tower_structure(const std::string& gcode);
    static bool validate_multi_material_quality(const std::vector<std::string>& output_files);
    static std::vector<config::MaterialProfile> create_test_material_profiles();
};

/**
 * @brief Printer connectivity integration tests
 */
class PrinterConnectivityTests {
public:
    static IntegrationTestResult test_printer_discovery_automation(const IntegrationTestConfig& config);
    static IntegrationTestResult test_bambu_protocol_integration(const IntegrationTestConfig& config);
    static IntegrationTestResult test_prusa_protocol_integration(const IntegrationTestConfig& config);
    static IntegrationTestResult test_klipper_protocol_integration(const IntegrationTestConfig& config);
    static IntegrationTestResult test_printer_status_monitoring(const IntegrationTestConfig& config);
    static IntegrationTestResult test_remote_print_management(const IntegrationTestConfig& config);
    static IntegrationTestResult test_connection_recovery(const IntegrationTestConfig& config);

private:
    static bool validate_printer_discovery(const std::vector<std::string>& discovered_printers);
    static bool validate_protocol_compatibility(const std::string& protocol, const std::string& printer_model);
    static bool validate_status_monitoring(const std::unordered_map<std::string, std::string>& status_data);
    static void simulate_network_disconnection();
    static void simulate_printer_failure();
};

/**
 * @brief UI interaction and workflow tests
 */
class UIWorkflowTests {
public:
    static IntegrationTestResult test_file_loading_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_parameter_adjustment_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_preview_generation_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_slice_and_preview_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_settings_persistence_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_theme_switching_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_keyboard_navigation_workflow(const IntegrationTestConfig& config);

private:
    static bool validate_ui_responsiveness(const IntegrationTestResult& result);
    static bool validate_workflow_consistency(const std::vector<std::string>& ui_actions);
    static bool validate_settings_persistence(const config::PrintConfig& saved_config);
    static std::vector<std::string> simulate_user_actions(const IntegrationTestConfig& config);
};

/**
 * @brief Configuration management tests
 */
class ConfigurationManagementTests {
public:
    static IntegrationTestResult test_profile_loading_integration(const IntegrationTestConfig& config);
    static IntegrationTestResult test_parameter_synchronization(const IntegrationTestConfig& config);
    static IntegrationTestResult test_preset_optimization_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_configuration_migration(const IntegrationTestConfig& config);
    static IntegrationTestResult test_profile_validation_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_settings_backup_recovery(const IntegrationTestConfig& config);

private:
    static bool validate_profile_compatibility(const std::vector<config::PrintConfig>& profiles);
    static bool validate_parameter_synchronization(const config::PrintConfig& source, const config::PrintConfig& target);
    static bool validate_configuration_migration(const std::string& old_version, const std::string& new_version);
    static config::PrintConfig create_test_configuration();
};

/**
 * @brief Performance-optimized workflow tests
 */
class PerformanceWorkflowTests {
public:
    static IntegrationTestResult test_optimized_slicing_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_memory_efficient_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_parallel_processing_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_cache_efficiency_workflow(const IntegrationTestConfig& config);
    static IntegrationTestResult test_real_time_optimization_workflow(const IntegrationTestConfig& config);

private:
    static bool validate_performance_optimization(const IntegrationTestResult& result);
    static bool validate_memory_efficiency(const IntegrationTestResult& result);
    static bool validate_parallel_processing(const IntegrationTestResult& result);
    static bool validate_cache_efficiency(const IntegrationTestResult& result);
};

/**
 * @brief Error handling and recovery tests
 */
class ErrorHandlingTests {
public:
    static IntegrationTestResult test_file_error_recovery(const IntegrationTestConfig& config);
    static IntegrationTestResult test_parameter_error_recovery(const IntegrationTestConfig& config);
    static IntegrationTestResult test_resource_error_recovery(const IntegrationTestConfig& config);
    static IntegrationTestResult test_network_error_recovery(const IntegrationTestConfig& config);
    static IntegrationTestResult test_gpu_error_recovery(const IntegrationTestConfig& config);
    static IntegrationTestResult test_system_error_recovery(const IntegrationTestConfig& config);

private:
    static bool validate_error_recovery_mechanism(const IntegrationTestResult& result);
    static bool validate_user_guidance_provided(const std::vector<std::string>& error_messages);
    static bool validate_system_stability_post_recovery(const IntegrationTestResult& result);
    static void simulate_file_corruption();
    static void simulate_memory_exhaustion();
    static void simulate_network_failure();
};

/**
 * @brief Comprehensive integration test orchestrator
 */
class ComprehensiveIntegrationTestSuite {
public:
    ComprehensiveIntegrationTestSuite();
    ~ComprehensiveIntegrationTestSuite();

    // Test execution
    bool run_all_integration_tests(const TestConfig& config = TestConfig());
    bool run_scenario_tests(IntegrationScenario scenario, const TestConfig& config = TestConfig());
    bool run_specific_test(const std::string& test_name, const TestConfig& config = TestConfig());

    // Test configuration
    void add_integration_test(const IntegrationTestConfig& config,
                             std::function<IntegrationTestResult(const IntegrationTestConfig&)> test_func);
    void set_test_timeout(std::chrono::milliseconds timeout) { global_timeout_ = timeout; }
    void set_max_concurrent_tests(size_t max_tests) { max_concurrent_tests_ = max_tests; }
    void enable_performance_monitoring(bool enable) { performance_monitoring_enabled_ = enable; }
    void enable_error_injection(bool enable) { error_injection_enabled_ = enable; }

    // Results and reporting
    const std::vector<IntegrationTestResult>& get_results() const { return results_; }
    std::string generate_integration_test_report() const;
    bool save_integration_test_report(const std::string& filename) const;

    // Performance analysis
    std::unordered_map<std::string, double> calculate_performance_metrics() const;
    std::vector<std::string> identify_performance_bottlenecks() const;
    std::vector<std::string> generate_optimization_recommendations() const;

    // Test coverage analysis
    double calculate_integration_coverage() const;
    std::unordered_map<IntegrationScenario, double> get_scenario_coverage() const;

private:
    // Test storage
    std::vector<std::pair<IntegrationTestConfig, std::function<IntegrationTestResult(const IntegrationTestConfig&)>>> tests_;
    std::vector<IntegrationTestResult> results_;

    // Configuration
    std::chrono::milliseconds global_timeout_;
    size_t max_concurrent_tests_;
    bool performance_monitoring_enabled_;
    bool error_injection_enabled_;

    // Execution control
    mutable std::mutex results_mutex_;
    std::atomic<bool> stop_execution_;
    std::vector<std::thread> active_threads_;

    // Performance monitoring
    class PerformanceMonitor* performance_monitor_;

    // Test registration
    void register_all_integration_tests();
    void register_end_to_end_tests();
    void register_gpu_acceleration_tests();
    void register_multi_format_tests();
    void register_multi_material_tests();
    void register_printer_connectivity_tests();
    void register_ui_workflow_tests();
    void register_configuration_tests();
    void register_performance_workflow_tests();
    void register_error_handling_tests();

    // Test execution
    IntegrationTestResult execute_integration_test(const IntegrationTestConfig& config,
                                                 std::function<IntegrationTestResult(const IntegrationTestConfig&)> test_func);
    void execute_tests_concurrently(const std::vector<size_t>& test_indices, const TestConfig& base_config);
    bool should_continue_execution() const;

    // Performance monitoring
    void start_performance_monitoring();
    void stop_performance_monitoring();
    std::unordered_map<std::string, double> collect_performance_metrics();

    // Error injection
    void inject_error(const std::string& error_type);
    void simulate_failure_scenario(const std::string& scenario);

    // Report generation
    std::string generate_html_report() const;
    std::string generate_xml_report() const;
    std::string generate_performance_analysis() const;

    // Analysis helpers
    void analyze_test_results();
    double calculate_success_rate() const;
    std::vector<std::string> identify_common_failures() const;
};

/**
 * @brief Automated workflow validation system
 */
class AutomatedWorkflowValidator {
public:
    struct WorkflowStep {
        std::string step_name;
        std::string description;
        std::function<bool()> validation_func;
        std::chrono::milliseconds timeout;
        bool critical;
    };

    struct WorkflowDefinition {
        std::string workflow_name;
        std::string description;
        std::vector<WorkflowStep> steps;
        std::unordered_map<std::string, std::string> parameters;
    };

    static bool validate_workflow(const WorkflowDefinition& workflow);
    static IntegrationTestResult validate_slicing_workflow(const WorkflowDefinition& workflow);
    static IntegrationTestResult validate_printing_workflow(const WorkflowDefinition& workflow);
    static IntegrationTestResult validate_configuration_workflow(const WorkflowDefinition& workflow);

private:
    static bool execute_workflow_step(const WorkflowStep& step);
    static bool handle_workflow_failure(const WorkflowStep& step, const std::string& error);
    static void log_workflow_progress(const WorkflowDefinition& workflow, size_t current_step);
};

/**
 * @brief Integration test data generator
 */
class IntegrationTestDataGenerator {
public:
    static std::vector<std::string> generate_test_file_suite(const std::string& base_path);
    static std::vector<config::PrintConfig> generate_test_configurations();
    static std::vector<IntegrationTestConfig> generate_integration_test_scenarios();
    static WorkflowDefinition generate_complex_workflow_definition();
    static std::unordered_map<std::string, std::string> generate_error_scenarios();

private:
    static std::string create_test_stl_file(const std::string& filename, size_t triangle_count);
    static std::string create_test_obj_file(const std::string& filename, size_t vertex_count);
    static std::string create_test_3mf_file(const std::string& filename, size_t model_count);
};

/**
 * @brief Global integration test suite instance
 */
extern ComprehensiveIntegrationTestSuite g_integration_test_suite;

/**
 * @brief Convenience functions for integration test execution
 */
bool run_comprehensive_integration_tests(const TestConfig& config = TestConfig());
bool validate_integration_workflows(const std::vector<std::string>& workflow_names);
std::string generate_integration_test_summary();
bool validate_production_readiness();

} // namespace testing
} // namespace turbo_snail