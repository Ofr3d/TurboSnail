#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"
#include "../printer/communication/printer_interface.hpp"

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace calibration {

/**
 * @brief Comprehensive test framework for calibration workflows
 *
 * This framework provides automated testing, validation, and quality assurance
 * for all calibration types and workflows.
 */
class CalibrationTestFramework {
public:
    CalibrationTestFramework();
    ~CalibrationTestFramework() = default;

    // Framework initialization
    bool initialize();
    bool shutdown();
    bool is_initialized() const;

    // Test suite management
    bool register_test_suite(const std::string& suite_name, const std::vector<std::string>& test_names);
    bool unregister_test_suite(const std::string& suite_name);
    std::vector<std::string> get_registered_test_suites() const;

    // Test execution
    bool run_single_test(const std::string& test_name);
    bool run_test_suite(const std::string& suite_name);
    bool run_all_tests();

    // Test results
    struct TestResult {
        std::string test_name;
        bool passed;
        double execution_time_seconds;
        std::vector<std::string> error_messages;
        std::vector<std::string> warnings;
        std::map<std::string, double> performance_metrics;
        std::chrono::system_clock::time_point execution_time;
    };

    std::vector<TestResult> get_test_results() const;
    TestResult get_test_result(const std::string& test_name) const;
    std::string generate_test_report(const std::string& format = "html") const;

    // Test configuration
    void set_test_timeout(double timeout_seconds);
    void set_test_parallelization(int max_parallel_tests);
    void enable_verbose_logging(bool enable);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @flow Calibration workflow testing
 */
class WorkflowTestSuite {
public:
    WorkflowTestSuite();
    ~WorkflowTestSuite() = default;

    // Workflow validation tests
    bool test_flow_calibration_workflow();
    bool test_pressure_advance_calibration_workflow();
    bool test_vibration_calibration_workflow();
    bool test_temperature_calibration_workflow();
    bool test_bed_leveling_calibration_workflow();
    bool test_linear_advance_calibration_workflow();
    bool test_retraction_calibration_workflow();

    // Workflow integration tests
    bool test_multi_calibration_workflow();
    bool test_sequential_calibration_workflow();
    bool test_parallel_calibration_workflow();

    // Workflow stress tests
    bool test_workflow_timeout_handling();
    bool test_workflow_error_recovery();
    bool test_workflow_resource_management();

    // Performance tests
    bool test_workflow_execution_time();
    bool test_workflow_memory_usage();
    bool test_workflow_cpu_utilization();

    // Compatibility tests
    bool test_printer_compatibility_matrix();
    bool test_material_compatibility_matrix();
    bool test_firmware_compatibility_matrix();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Accuracy and precision testing
 */
class AccuracyTestSuite {
public:
    AccuracyTestSuite();
    ~AccuracyTestSuite() = default;

    // Calibration accuracy tests
    bool test_flow_calibration_accuracy();
    bool test_pressure_advance_calibration_accuracy();
    bool test_temperature_calibration_accuracy();
    bool test_bed_leveling_calibration_accuracy();

    // Measurement precision tests
    bool test_repeatability_across_runs();
    bool test_repeatability_across_conditions();
    bool test_measurement_consistency();

    // Error analysis tests
    bool test_systematic_error_detection();
    bool test_random_error_quantification();
    bool test_error_compensation_effectiveness();

    // Reference standard tests
    bool test_against_known_standards();
    bool test_calibration_traceability();
    bool test_uncertainty_propagation();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Real-world scenario testing
 */
class RealWorldTestSuite {
public:
    RealWorldTestSuite();
    ~RealWorldTestSuite() = default;

    // Printer-specific tests
    bool test_bambu_a1_calibration();
    bool test_bambu_x1c_calibration();
    bool test_prusa_mk4_calibration();
    bool test_ender_3_calibration();
    bool test_custom_printer_calibration();

    // Material-specific tests
    bool test_pla_calibration();
    bool test_abs_calibration();
    bool test_petg_calibration();
    bool test_tpu_calibration();
    bool test_specialty_material_calibration();

    // Environmental condition tests
    bool test_temperature_variation_effects();
    bool test_humidity_effects();
    bool test_vibration_environment_effects();
    bool test_electrical_noise_effects();

    // Long-term stability tests
    bool test_calibration_stability_over_time();
    bool test_parameter_drift_detection();
    bool test_recalibration_frequency_optimization();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Integration testing with printer communication
 */
class IntegrationTestSuite {
public:
    IntegrationTestSuite();
    ~IntegrationTestSuite() = default;

    // Printer communication tests
    bool test_printer_connection_stability();
    bool test_command_execution_reliability();
    bool test_data_transmission_integrity();
    bool test_error_handling_and_recovery();

    // Real-time monitoring tests
    bool test_sensor_data_accuracy();
    bool test_monitoring_performance();
    bool test_alert_system_functionality();
    bool test_data_logging_reliability();

    // Safety system tests
    bool test_emergency_stop_functionality();
    bool test_safety_limit_enforcement();
    bool test_hardware_protection();
    bool test_user_safety_features();

    // Multi-printer tests
    bool test_simultaneous_multi_printer_calibration();
    bool test_printer_switching_during_calibration();
    bool test_cross_printer_calibration_consistency();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Performance and benchmark testing
 */
class PerformanceTestSuite {
public:
    PerformanceTestSuite();
    ~PerformanceTestSuite() = default;

    // Speed performance tests
    bool test_calibration_execution_speed();
    bool test_pattern_generation_speed();
    bool test_data_processing_speed();
    bool test_ui_response_speed();

    // Resource utilization tests
    bool test_memory_usage_efficiency();
    bool test_cpu_utilization();
    bool test_disk_io_performance();
    bool test_network_bandwidth_usage();

    // Scalability tests
    bool test_large_dataset_handling();
    bool test_multi_user_concurrent_access();
    bool test_system_scalability();
    bool test_database_performance();

    // Benchmark tests
    bool test_against_industry_standards();
    bool test_competitive_benchmarking();
    bool test_regression_performance();
    bool test_optimization_effectiveness();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief User experience testing
 */
class UserExperienceTestSuite {
public:
    UserExperienceTestSuite();
    ~UserExperienceTestSuite() = default;

    // UI usability tests
    bool test_wizard_intuitiveness();
    bool test_parameter_adjustment_ease();
    bool test_result_clarity();
    bool test_error_message_helpfulness();

    // Workflow experience tests
    bool test_calibration_flow_logic();
    bool test_step_progression_naturalness();
    bool test_help_system_effectiveness();
    bool test_user_satisfaction_metrics();

    // Learning curve tests
    bool test_beginner_friendliness();
    bool test_expert_functionality_access();
    bool test_learning_resource_availability();
    bool test_skill_progression_support();

    // Accessibility tests
    bool test_visual_accessibility();
    bool test_motor_impairment_support();
    bool test_cognitive_accessibility();
    bool test_multi_language_support();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Automated regression testing
 */
class RegressionTestSuite {
public:
    RegressionTestSuite();
    ~RegressionTestSuite() = default;

    // Feature regression tests
    bool test_all_calibration_types_functional();
    bool test_parameter_ranges_valid();
    bool test_result_accuracy_maintained();
    bool test_ui_functionality_intact();

    // Performance regression tests
    bool test_execution_time_regression();
    bool test_memory_usage_regression();
    bool test_accuracy_regression();
    bool test_stability_regression();

    // Compatibility regression tests
    bool test_printer_compatibility_maintained();
    bool test_material_compatibility_maintained();
    bool test_file_format_compatibility();
    bool test_api_compatibility();

    // Continuous integration tests
    bool test_automated_build_process();
    bool test_automated_deployment();
    bool test_automated_testing_pipeline();
    bool test_automated_reporting();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Stress and load testing
 */
class StressTestSuite {
public:
    StressTestSuite();
    ~StressTestSuite() = default;

    // System stress tests
    bool test_high_concurrent_calibrations();
    bool test_large_calibration_datasets();
    bool test_extended_operation_periods();
    bool test_resource_constraint_scenarios();

    // Error condition tests
    bool test_network_disconnection_handling();
    bool test_power_failure_recovery();
    bool test_hardware_failure_simulation();
    bool test_software_crash_recovery();

    // Edge case tests
    bool test_extreme_parameter_values();
    bool test_invalid_input_handling();
    bool test_corrupted_data_recovery();
    bool test_unsupported_device_handling();

    // Load testing
    bool test_database_load_capacity();
    bool test_network_bandwidth_limits();
    bool test_memory_pressure_scenarios();
    bool test_cpu_overload_scenarios();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @test Quality assurance and validation
 */
class QualityAssuranceTestSuite {
public:
    QualityAssuranceTestSuite();
    ~QualityAssuranceTestSuite() = default;

    // Code quality tests
    bool test_code_coverage_metrics();
    bool test_static_analysis_results();
    bool test_memory_leak_detection();
    bool test_thread_safety_verification();

    // Documentation quality tests
    bool test_documentation_completeness();
    bool test_api_documentation_accuracy();
    bool test_user_guide_quality();
    bool test_error_message_clarity();

    // Security quality tests
    bool test_data_encryption_strength();
    bool test_access_control_effectiveness();
    bool test_input_validation_thoroughness();
    bool test_audit_logging_completeness();

    // Compliance tests
    bool test_regulatory_compliance();
    bool test_industry_standard_compliance();
    bool test_quality_certification_requirements();
    bool test_customer_expectation_alignment();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Field testing and validation
 */
class FieldTestSuite {
public:
    FieldTestSuite();
    ~FieldTestSuite() = default;

    // Real-world deployment tests
    bool test_production_environment_deployment();
    bool test_customer_site_integration();
    bool test_field_update_procedures();
    bool test_remote_diagnostics_capability();

    // User acceptance tests
    bool test_customer_satisfaction_levels();
    bool test_user_adoption_rates();
    bool test_productivity_improvement_metrics();
    bool test_error_reduction_metrics();

    // Long-term reliability tests
    bool test_extended_operation_reliability();
    bool test_maintenance_frequency_optimization();
    bool test_component_lifecycle_validation();
    bool test_total_cost_of_ownership_analysis();

    // Market validation tests
    bool test_competitive_differentiation();
    bool test_market_positioning_validation();
    bool test_pricing_model_acceptance();
    bool test_feature_prioritization_validation();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace turbo_snail