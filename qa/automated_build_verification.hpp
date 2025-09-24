/**
 * @file automated_build_verification.hpp
 * @brief Automated build verification system for TurboSnail
 *
 * This module provides comprehensive build verification including:
 * - Dependency validation
 * - Build artifact verification
 * - Integration testing
 * - Performance validation
 * - Quality gate enforcement
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <map>
#include <filesystem>

namespace turbo_snail {
namespace qa {

/**
 * @struct BuildVerificationResult
 * @brief Results from build verification
 */
struct BuildVerificationResult {
    bool build_successful;
    bool dependencies_valid;
    bool artifacts_valid;
    bool integration_tests_passed;
    bool performance_meets_baseline;
    bool quality_gates_passed;
    
    std::chrono::seconds build_duration;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::map<std::string, bool> component_status;
    
    BuildVerificationResult() : build_successful(false), dependencies_valid(false),
                             artifacts_valid(false), integration_tests_passed(false),
                             performance_meets_baseline(false), quality_gates_passed(false) {}
};

/**
 * @struct QualityGate
 * @brief Quality gate configuration
 */
struct QualityGate {
    std::string name;
    double threshold;
    bool mandatory;
    std::string description;
    
    QualityGate(const std::string& n, double t, bool m, const std::string& d)
        : name(n), threshold(t), mandatory(m), description(d) {}
};

/**
 * @class AutomatedBuildVerifier
 * @brief Comprehensive build verification system
 */
class AutomatedBuildVerifier {
public:
    AutomatedBuildVerifier();
    ~AutomatedBuildVerifier();
    
    // Build verification
    BuildVerificationResult verify_build(const std::string& build_config = "Release");
    bool verify_dependencies();
    bool verify_artifacts();
    bool run_integration_tests();
    bool validate_performance();
    bool enforce_quality_gates();
    
    // Configuration
    void set_build_directory(const std::string& path);
    void set_test_data_directory(const std::string& path);
    void add_quality_gate(const QualityGate& gate);
    void set_performance_baseline(const std::string& baseline_file);
    
    // Results and reporting
    const BuildVerificationResult& get_last_result() const { return last_result_; }
    std::string generate_build_report() const;
    bool save_build_report(const std::string& filename) const;
    
private:
    std::string build_dir_;
    std::string test_data_dir_;
    std::string baseline_file_;
    std::vector<QualityGate> quality_gates_;
    BuildVerificationResult last_result_;
    
    // Build verification methods
    bool execute_cmake_build(const std::string& config);
    bool validate_executable_artifacts();
    bool validate_library_dependencies();
    bool run_component_integration_tests();
    bool compare_with_baseline();
    
    // Quality gate validation
    bool validate_test_coverage();
    bool validate_performance_metrics();
    bool validate_code_quality();
    bool validate_security_checks();
    
    // Utility methods
    std::vector<std::string> get_build_artifacts() const;
    std::map<std::string, double> collect_performance_metrics() const;
    bool check_quality_gate(const QualityGate& gate, double value);
    void log_build_progress(const std::string& message);
};

/**
 * @brief Factory function to create build verifier
 */
std::unique_ptr<AutomatedBuildVerifier> create_build_verifier();

} // namespace qa
} // namespace turbo_snail