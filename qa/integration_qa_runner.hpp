/**
 * @file integration_qa_runner.hpp
 * @brief Integration and Quality Assurance runner for TurboSnail
 *
 * This module provides a comprehensive integration and QA framework that:
 * - Coordinates all QA systems
 * - Executes comprehensive test suites
 * - Generates detailed reports
 * - Provides production readiness assessment
 */

#pragma once

#include "automated_build_verification.hpp"
#include "performance_regression_detection.hpp"
#include "comprehensive_memory_leak_detection.hpp"
#include "thread_safety_validation.hpp"
#include "production_readiness_validation.hpp"

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <map>
#include <filesystem>

namespace turbo_snail {
namespace qa {

/**
 * @enum QAExecutionMode
 * @brief QA execution modes
 */
enum class QAExecutionMode {
    QUICK,              // Fast validation for CI/CD
    STANDARD,           // Standard validation for releases
    COMPREHENSIVE,      // Full validation for major releases
    CUSTOM              // Custom validation configuration
};

/**
 * @struct QAConfiguration
 * @brief QA system configuration
 */
struct QAConfiguration {
    QAExecutionMode mode;
    bool enable_build_verification;
    bool enable_performance_regression;
    bool enable_memory_leak_detection;
    bool enable_thread_safety_validation;
    bool enable_production_readiness;
    
    std::string output_directory;
    std::string baseline_directory;
    std::string test_data_directory;
    int max_execution_time_minutes;
    bool generate_html_report;
    bool generate_json_report;
    bool fail_on_errors;
    
    QAConfiguration() : mode(QAExecutionMode::STANDARD),
                        enable_build_verification(true),
                        enable_performance_regression(true),
                        enable_memory_leak_detection(true),
                        enable_thread_safety_validation(true),
                        enable_production_readiness(true),
                        max_execution_time_minutes(60),
                        generate_html_report(true),
                        generate_json_report(true),
                        fail_on_errors(true) {}
};

/**
 * @struct QAExecutionResult
 * @brief Complete QA execution results
 */
struct QAExecutionResult {
    bool success;
    std::chrono::seconds total_execution_time;
    std::chrono::system_clock::time_point execution_timestamp;
    
    BuildVerificationResult build_result;
    std::vector<RegressionAlert> regression_alerts;
    MemoryLeakReport memory_leak_report;
    ThreadSafetyReport thread_safety_report;
    ProductionReadinessReport production_readiness_report;
    
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::map<std::string, bool> component_status;
    
    QAExecutionResult() : success(false) {}
};

/**
 * @class IntegrationQARunner
 * @brief Comprehensive Integration and QA runner
 */
class IntegrationQARunner {
public:
    IntegrationQARunner();
    ~IntegrationQARunner();
    
    // QA execution
    QAExecutionResult run_complete_qa_suite(const QAConfiguration& config = QAConfiguration());
    bool run_quick_validation();
    bool run_standard_validation();
    bool run_comprehensive_validation();
    
    // Component-specific execution
    BuildVerificationResult run_build_verification();
    std::vector<RegressionAlert> run_performance_regression_detection();
    MemoryLeakReport run_memory_leak_detection();
    ThreadSafetyReport run_thread_safety_validation();
    ProductionReadinessReport run_production_readiness_validation();
    
    // Configuration
    void set_qa_configuration(const QAConfiguration& config);
    void set_test_data_directory(const std::string& path);
    void set_output_directory(const std::string& path);
    void enable_parallel_execution(bool enable);
    void set_execution_timeout(int minutes);
    
    // Results and reporting
    const QAExecutionResult& get_last_result() const { return last_result_; }
    std::string generate_comprehensive_report() const;
    std::string generate_html_report() const;
    std::string generate_json_report() const;
    bool save_reports(const std::string& output_dir) const;
    
    // Production readiness assessment
    bool is_production_ready() const;
    std::vector<std::string> get_blocking_issues() const;
    std::vector<std::string> get_recommendations() const;
    double get_quality_score() const;
    
private:
    QAConfiguration config_;
    QAExecutionResult last_result_;
    std::unique_ptr<AutomatedBuildVerifier> build_verifier_;
    std::unique_ptr<PerformanceRegressionDetector> regression_detector_;
    std::unique_ptr<ComprehensiveMemoryLeakDetector> memory_detector_;
    std::unique_ptr<ThreadSafetyValidator> thread_safety_validator_;
    std::unique_ptr<ProductionReadinessValidator> production_validator_;
    
    bool parallel_execution_enabled_;
    std::chrono::system_clock::time_point execution_start_time_;
    
    // QA execution methods
    void initialize_qa_systems();
    void execute_qa_phases();
    void finalize_qa_execution();
    
    // Parallel execution
    void execute_parallel_qa_phases();
    void execute_sequential_qa_phases();
    
    // Result aggregation
    void aggregate_results();
    void assess_production_readiness();
    void generate_recommendations();
    
    // Reporting methods
    std::string generate_execution_summary() const;
    std::string generate_component_status() const;
    std::string generate_quality_assessment() const;
    std::string generate_executive_summary() const;
    
    // Utility methods
    void log_qa_progress(const std::string& phase, const std::string& status);
    void record_execution_time(const std::string& phase, std::chrono::milliseconds duration);
    bool check_execution_timeout() const;
    void cleanup_qa_resources();
};

/**
 * @brief CI/CD integration helpers
 */
class CICDIntegration {
public:
    static bool run_ci_validation();
    static bool run_cd_validation();
    static bool generate_ci_report();
    static bool set_ci_exit_code(const QAExecutionResult& result);
    
    static std::string get_ci_environment();
    static std::string get_build_number();
    static std::string get_git_commit_hash();
    static std::string get_branch_name();
};

/**
 * @brief QA orchestration utilities
 */
class QAOrchestration {
public:
    static bool validate_environment();
    static bool setup_qa_environment();
    static bool cleanup_qa_environment();
    static bool download_test_data(const std::string& url);
    static bool upload_results(const std::string& results_dir);
    
    static std::map<std::string, std::string> get_environment_variables();
    static bool validate_system_requirements();
    static bool validate_dependencies();
    static bool validate_network_connectivity();
};

/**
 * @brief Factory function to create QA runner
 */
std::unique_ptr<IntegrationQARunner> create_integration_qa_runner(const QAConfiguration& config = QAConfiguration());

/**
 * @brief Convenience functions for common QA operations
 */
bool run_quick_qa_check();
bool run_pre_release_validation();
bool run_production_deployment_validation();
bool run_continuous_integration_validation();

} // namespace qa
} // namespace turbo_snail