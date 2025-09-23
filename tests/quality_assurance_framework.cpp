/**
 * @file quality_assurance_framework.cpp
 * @brief Implementation of quality assurance framework
 */

#include "quality_assurance_framework.hpp"
#include <algorithm>
#include <thread>
#include <future>
#include <iomanip>
#include <ctime>
#include <sstream>
#include <filesystem>
#include <fstream>
#include <regex>
#include <random>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <numeric>
#include <map>

namespace turbo_snail {
namespace testing {

// QualityAssuranceOrchestrator implementation
QualityAssuranceOrchestrator::QualityAssuranceOrchestrator()
    : monitoring_active_(false), monitoring_interval_(std::chrono::seconds(3600)),
      pipeline_integration_(nullptr) {

    // Initialize default thresholds
    thresholds_[QualityCategory::CODE_REVIEW] = QualityThreshold::GOOD;
    thresholds_[QualityCategory::STATIC_ANALYSIS] = QualityThreshold::GOOD;
    thresholds_[QualityCategory::DYNAMIC_ANALYSIS] = QualityThreshold::GOOD;
    thresholds_[QualityCategory::MEMORY_SAFETY] = QualityThreshold::GOOD;
    thresholds_[QualityCategory::PERFORMANCE_VALIDATION] = QualityThreshold::GOOD;
    thresholds_[QualityCategory::SECURITY_AUDIT] = QualityThreshold::GOOD;
    thresholds_[QualityCategory::COMPLIANCE_VALIDATION] = QualityThreshold::GOOD;
    thresholds_[QualityCategory::DOCUMENTATION_QUALITY] = QualityThreshold::ACCEPTABLE;
    thresholds_[QualityCategory::TEST_COVERAGE] = QualityThreshold::GOOD;
    thresholds_[QualityCategory::BUILD_QUALITY] = QualityThreshold::GOOD;

    register_default_quality_checks();
}

QualityAssuranceOrchestrator::~QualityAssuranceOrchestrator() {
    if (monitoring_active_) {
        stop_continuous_monitoring();
    }

    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
}

void QualityAssuranceOrchestrator::register_default_quality_checks() {
    log_quality_event("Registering default quality checks");

    // Add default quality checks
    auto default_gates = QualityGateDefinitions::get_default_quality_gates();
    for (const auto& gate : default_gates) {
        add_quality_check(gate);
    }
}

QualityReport QualityAssuranceOrchestrator::run_quality_assessment() {
    log_quality_event("Starting comprehensive quality assessment");

    QualityReport report;
    report.report_id = "QA_" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
    report.generated_at = std::chrono::system_clock::now();
    report.project_version = "1.0.0";

    // Execute all enabled quality checks
    for (const auto& check_config : quality_checks_) {
        if (check_config.enabled) {
            auto check_result = execute_quality_check(check_config);
            report.check_results.push_back(check_result);

            if (!check_result.passed) {
                report.total_issues += check_result.issues.size();
                if (check_result.has_critical_issues) {
                    report.critical_issues++;
                }
            }

            report.warning_count += check_result.warnings.size();
        }
    }

    // Calculate overall score
    report.overall_score = calculate_overall_quality_score(report);
    report.overall_threshold = score_to_threshold(report.overall_score);
    report.passed_all_checks = (report.critical_issues == 0) &&
                               (report.total_issues <= 10); // Allow minor issues

    // Generate recommendations
    report.summary_recommendations = generate_quality_improvement_recommendations(report);

    // Store in history
    update_historical_reports(report);

    log_quality_event("Quality assessment completed - Score: " + std::to_string(report.overall_score) +
                     ", Threshold: " + std::to_string(static_cast<int>(report.overall_threshold)));

    return report;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_quality_check(const QualityCheckConfig& config) {
    log_quality_event("Executing quality check: " + config.name);

    QualityCheckResult result;
    result.config = config;
    auto start_time = std::chrono::steady_clock::now();

    try {
        switch (config.category) {
            case QualityCategory::CODE_REVIEW:
                result = execute_code_review_check(config);
                break;
            case QualityCategory::STATIC_ANALYSIS:
                result = execute_static_analysis_check(config);
                break;
            case QualityCategory::DYNAMIC_ANALYSIS:
                result = execute_dynamic_analysis_check(config);
                break;
            case QualityCategory::MEMORY_SAFETY:
                result = execute_memory_safety_check(config);
                break;
            case QualityCategory::PERFORMANCE_VALIDATION:
                result = execute_performance_benchmark_check(config);
                break;
            case QualityCategory::SECURITY_AUDIT:
                result = execute_security_audit_check(config);
                break;
            case QualityCategory::TEST_COVERAGE:
                result = execute_test_coverage_check(config);
                break;
            case QualityCategory::DOCUMENTATION_QUALITY:
                result = execute_documentation_quality_check(config);
                break;
            case QualityCategory::BUILD_QUALITY:
                result = execute_build_quality_check(config);
                break;
            default:
                result.passed = false;
                result.issues.push_back("Unknown quality check category");
                break;
        }

        // Validate against threshold
        result.passed = validate_threshold(result.achieved_threshold, config.minimum_threshold);

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Quality check execution failed: " + std::string(e.what()));
        result.has_critical_issues = true;
    }

    auto end_time = std::chrono::steady_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);

    log_quality_event("Quality check completed: " + config.name + " - " +
                     (result.passed ? "PASSED" : "FAILED") + " (" +
                     std::to_string(result.execution_time.count()) + "s)");

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_code_review_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        auto review_result = CodeReviewAutomation::perform_code_review(config);

        result.score = (review_result.complexity_score + review_result.maintainability_score + review_result.readability_score) / 3.0;
        result.achieved_threshold = score_to_threshold(result.score);

        // Convert issues to quality check format
        for (const auto& issue : review_result.issues) {
            std::string issue_desc = issue.file_path + ":" + std::to_string(issue.line_number) +
                                   " - " + issue.description + " [" + issue.severity + "]";
            result.issues.push_back(issue_desc);

            if (issue.severity == "CRITICAL" || issue.severity == "HIGH") {
                result.has_critical_issues = true;
            }
        }

        result.metrics["complexity_score"] = review_result.complexity_score;
        result.metrics["maintainability_score"] = review_result.maintainability_score;
        result.metrics["readability_score"] = review_result.readability_score;
        result.metrics["files_reviewed"] = static_cast<double>(review_result.files_reviewed);
        result.metrics["total_issues"] = static_cast<double>(review_result.issues.size());

        result.recommendations = CodeReviewAutomation::suggest_refactoring(".");

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Code review failed: " + std::string(e.what()));
    }

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_static_analysis_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        auto analysis_result = StaticAnalysisFramework::run_cppcheck_analysis(config);

        result.score = (analysis_result.security_score + analysis_result.performance_score + analysis_result.reliability_score) / 3.0;
        result.achieved_threshold = score_to_threshold(result.score);

        // Convert issues to quality check format
        for (const auto& issue : analysis_result.issues) {
            std::string issue_desc = issue.file_path + ":" + std::to_string(issue.line_number) +
                                   " - " + issue.description + " [" + issue.severity + "]";
            result.issues.push_back(issue_desc);

            if (issue.severity == "error" || issue.severity == "critical") {
                result.has_critical_issues = true;
            }
        }

        result.metrics["security_score"] = analysis_result.security_score;
        result.metrics["performance_score"] = analysis_result.performance_score;
        result.metrics["reliability_score"] = analysis_result.reliability_score;
        result.metrics["total_warnings"] = static_cast<double>(analysis_result.total_warnings);
        result.metrics["total_errors"] = static_cast<double>(analysis_result.total_errors);

        result.recommendations = StaticAnalysisFramework::get_static_analysis_recommendations(analysis_result);

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Static analysis failed: " + std::string(e.what()));
    }

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_dynamic_analysis_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        auto analysis_result = DynamicAnalysisFramework::run_address_sanitizer(config);

        result.score = analysis_result.stability_score;
        result.achieved_threshold = score_to_threshold(result.score);

        // Convert issues to quality check format
        for (const auto& error : analysis_result.runtime_errors) {
            result.issues.push_back("Runtime error: " + error);
            result.has_critical_issues = true;
        }

        for (const auto& leak : analysis_result.memory_leaks) {
            result.issues.push_back("Memory leak: " + leak);
            result.has_critical_issues = true;
        }

        for (const auto& issue : analysis_result.thread_issues) {
            result.issues.push_back("Thread safety issue: " + issue);
            result.has_critical_issues = true;
        }

        result.metrics["stability_score"] = analysis_result.stability_score;
        result.metrics["total_executions"] = static_cast<double>(analysis_result.total_executions);
        result.metrics["failed_executions"] = static_cast<double>(analysis_result.failed_executions);
        result.metrics["runtime_errors"] = static_cast<double>(analysis_result.runtime_errors.size());
        result.metrics["memory_leaks"] = static_cast<double>(analysis_result.memory_leaks.size());
        result.metrics["thread_issues"] = static_cast<double>(analysis_result.thread_issues.size());

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Dynamic analysis failed: " + std::string(e.what()));
    }

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_memory_safety_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        auto analysis_result = DynamicAnalysisFramework::run_memory_sanitizer(config);

        result.score = analysis_result.stability_score;
        result.achieved_threshold = score_to_threshold(result.score);

        // Convert memory issues to quality check format
        for (const auto& error : analysis_result.runtime_errors) {
            if (error.find("memory") != std::string::npos || error.find("buffer") != std::string::npos) {
                result.issues.push_back("Memory safety issue: " + error);
                result.has_critical_issues = true;
            }
        }

        result.metrics["memory_errors"] = static_cast<double>(result.issues.size());
        result.metrics["stability_score"] = analysis_result.stability_score;

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Memory safety check failed: " + std::string(e.what()));
    }

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_performance_benchmark_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        auto benchmark_suite = PerformanceBenchmarking::run_performance_benchmarks(config);

        result.score = benchmark_suite.overall_score;
        result.achieved_threshold = score_to_threshold(result.score);

        // Check for regressions
        if (benchmark_suite.has_regressions) {
            result.issues.push_back("Performance regressions detected: " + std::to_string(benchmark_suite.regression_count) + " regressions");
            result.has_critical_issues = (benchmark_suite.regression_count > 2);
        }

        result.metrics["overall_score"] = benchmark_suite.overall_score;
        result.metrics["total_benchmarks"] = static_cast<double>(benchmark_suite.results.size());
        result.metrics["regression_count"] = static_cast<double>(benchmark_suite.regression_count);
        result.metrics["execution_time"] = static_cast<double>(benchmark_suite.total_execution_time.count());

        result.recommendations = PerformanceBenchmarking::get_performance_recommendations(benchmark_suite);

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Performance benchmark failed: " + std::string(e.what()));
    }

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_security_audit_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        auto audit_report = SecurityAuditPreparation::prepare_security_audit(config);

        result.score = audit_report.overall_security_score;
        result.achieved_threshold = score_to_threshold(result.score);

        // Convert security findings to issues
        for (const auto& finding : audit_report.findings) {
            std::string issue_desc = finding.description + " [" + finding.severity + "]";
            result.issues.push_back(issue_desc);

            if (finding.severity == "CRITICAL" || finding.severity == "HIGH") {
                result.has_critical_issues = true;
            }
        }

        result.metrics["security_score"] = audit_report.overall_security_score;
        result.metrics["critical_findings"] = static_cast<double>(audit_report.critical_findings);
        result.metrics["high_findings"] = static_cast<double>(audit_report.high_findings);
        result.metrics["medium_findings"] = static_cast<double>(audit_report.medium_findings);
        result.metrics["low_findings"] = static_cast<double>(audit_report.low_findings);

        result.recommendations = audit_report.security_recommendations;

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Security audit failed: " + std::string(e.what()));
    }

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_test_coverage_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        auto coverage_report = CoverageAnalyzer::analyze_coverage();

        result.score = coverage_report.line_coverage;
        result.achieved_threshold = score_to_threshold(result.score);

        // Check coverage threshold
        if (coverage_report.line_coverage < 80.0) {
            result.issues.push_back("Test coverage below threshold: " + std::to_string(coverage_report.line_coverage) + "%");
            result.has_critical_issues = (coverage_report.line_coverage < 70.0);
        }

        result.metrics["line_coverage"] = coverage_report.line_coverage;
        result.metrics["function_coverage"] = coverage_report.function_coverage;
        result.metrics["branch_coverage"] = coverage_report.branch_coverage;
        result.metrics["total_lines"] = static_cast<double>(coverage_report.total_lines);
        result.metrics["covered_lines"] = static_cast<double>(coverage_report.covered_lines);

        // Identify coverage gaps
        auto coverage_gaps = CoverageAnalyzer::get_coverage_gaps(coverage_report);
        for (const auto& gap : coverage_gaps) {
            result.warnings.push_back("Coverage gap: " + gap);
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Coverage analysis failed: " + std::string(e.what()));
    }

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_documentation_quality_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        // Placeholder for documentation quality analysis
        // In a real implementation, this would analyze documentation files

        result.score = 75.0; // Example score
        result.achieved_threshold = score_to_threshold(result.score);

        // Check for missing documentation
        std::vector<std::string> missing_docs = {
            "API documentation incomplete",
            "User guide needs updates",
            "Installation guide missing"
        };

        for (const auto& doc_issue : missing_docs) {
            result.warnings.push_back(doc_issue);
        }

        result.metrics["documentation_score"] = result.score;
        result.metrics["documentation_files"] = 25.0; // Example value
        result.metrics["api_coverage"] = 80.0; // Example value

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Documentation quality check failed: " + std::string(e.what()));
    }

    return result;
}

QualityCheckResult QualityAssuranceOrchestrator::execute_build_quality_check(const QualityCheckConfig& config) {
    QualityCheckResult result;

    try {
        // Placeholder for build quality analysis
        // In a real implementation, this would check build stability and reproducibility

        result.score = 90.0; // Example score
        result.achieved_threshold = score_to_threshold(result.score);

        result.metrics["build_success_rate"] = 95.0;
        result.metrics["build_time_seconds"] = 120.0;
        result.metrics["build_size_mb"] = 25.5;
        result.metrics["dependency_count"] = 42.0;

        // Check build issues
        if (result.metrics["build_success_rate"] < 90.0) {
            result.issues.push_back("Build success rate too low: " + std::to_string(result.metrics["build_success_rate"]) + "%");
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.issues.push_back("Build quality check failed: " + std::string(e.what()));
    }

    return result;
}

bool QualityAssuranceOrchestrator::validate_quality_gates(const QualityReport& report) {
    log_quality_event("Validating quality gates");

    bool all_gates_passed = true;

    // Check overall threshold
    if (report.overall_threshold == QualityThreshold::POOR) {
        log_quality_event("❌ Overall quality threshold not met");
        all_gates_passed = false;
    }

    // Check critical issues
    if (report.critical_issues > 0) {
        log_quality_event("❌ Critical quality issues found");
        all_gates_passed = false;
    }

    // Check individual check thresholds
    for (const auto& check_result : report.check_results) {
        if (!check_result.passed && check_result.config.blocking) {
            log_quality_event("❌ Blocking quality check failed: " + check_result.config.name);
            all_gates_passed = false;
        }
    }

    return all_gates_passed;
}

std::vector<std::string> QualityAssuranceOrchestrator::get_quality_gate_violations(const QualityReport& report) {
    std::vector<std::string> violations;

    if (report.overall_threshold == QualityThreshold::POOR) {
        violations.push_back("Overall quality below acceptable threshold");
    }

    if (report.critical_issues > 0) {
        violations.push_back("Critical quality issues detected");
    }

    for (const auto& check_result : report.check_results) {
        if (!check_result.passed && check_result.config.blocking) {
            violations.push_back("Blocking quality check failed: " + check_result.config.name);
        }
    }

    return violations;
}

bool QualityAssuranceOrchestrator::meets_release_readiness(const QualityReport& report) {
    log_quality_event("Checking release readiness");

    // Release readiness criteria
    bool meets_criteria = true;

    // No critical issues
    if (report.critical_issues > 0) {
        log_quality_event("❌ Release blocked by critical issues");
        meets_criteria = false;
    }

    // Minimum quality score
    if (report.overall_score < 80.0) {
        log_quality_event("❌ Release blocked by quality score: " + std::to_string(report.overall_score));
        meets_criteria = false;
    }

    // All blocking checks must pass
    for (const auto& check_result : report.check_results) {
        if (!check_result.passed && check_result.config.blocking) {
            log_quality_event("❌ Release blocked by check: " + check_result.config.name);
            meets_criteria = false;
        }
    }

    // Security audit must pass
    bool security_audit_passed = false;
    for (const auto& check_result : report.check_results) {
        if (check_result.config.category == QualityCategory::SECURITY_AUDIT && check_result.passed) {
            security_audit_passed = true;
            break;
        }
    }

    if (!security_audit_passed) {
        log_quality_event("❌ Release blocked by security audit");
        meets_criteria = false;
    }

    return meets_criteria;
}

bool QualityAssuranceOrchestrator::start_continuous_monitoring() {
    if (monitoring_active_) {
        return true;
    }

    monitoring_active_ = true;
    monitoring_thread_ = std::thread(&QualityAssuranceOrchestrator::monitoring_worker, this);

    log_quality_event("Started continuous quality monitoring");
    return true;
}

bool QualityAssuranceOrchestrator::stop_continuous_monitoring() {
    if (!monitoring_active_) {
        return true;
    }

    monitoring_active_ = false;
    monitoring_thread_.join();

    log_quality_event("Stopped continuous quality monitoring");
    return true;
}

void QualityAssuranceOrchestrator::monitoring_worker() {
    while (monitoring_active_) {
        try {
            // Collect current metrics
            auto metrics = QualityMetricsCollector::collect_current_metrics();
            QualityMetricsCollector::save_metrics_snapshot(metrics);

            // Check for anomalies
            auto historical_metrics = QualityMetricsCollector::get_historical_metrics();
            if (QualityMetricsCollector::detect_metric_anomalies(historical_metrics)) {
                log_quality_event("⚠️ Quality metrics anomaly detected");
            }

            // Sleep for monitoring interval
            std::this_thread::sleep_for(monitoring_interval_);

        } catch (const std::exception& e) {
            log_quality_event("Monitoring worker error: " + std::string(e.what()));
            std::this_thread::sleep_for(std::chrono::seconds(60)); // Wait before retrying
        }
    }
}

double QualityAssuranceOrchestrator::calculate_overall_quality_score(const QualityReport& report) {
    if (report.check_results.empty()) {
        return 0.0;
    }

    double total_score = 0.0;
    double total_weight = 0.0;

    for (const auto& check_result : report.check_results) {
        double weight = 1.0; // Default weight

        // Assign weights based on category importance
        switch (check_result.config.category) {
            case QualityCategory::SECURITY_AUDIT:
                weight = 2.0; // Security is most important
                break;
            case QualityCategory::MEMORY_SAFETY:
            case QualityCategory::DYNAMIC_ANALYSIS:
                weight = 1.5; // Safety and reliability are important
                break;
            case QualityCategory::TEST_COVERAGE:
            case QualityCategory::STATIC_ANALYSIS:
                weight = 1.2; // Coverage and static analysis are important
                break;
            default:
                weight = 1.0;
                break;
        }

        total_score += check_result.score * weight;
        total_weight += weight;
    }

    return total_weight > 0.0 ? total_score / total_weight : 0.0;
}

std::vector<std::string> QualityAssuranceOrchestrator::generate_quality_improvement_recommendations(const QualityReport& report) {
    std::vector<std::string> recommendations;

    // Analyze failed checks
    for (const auto& check_result : report.check_results) {
        if (!check_result.passed) {
            switch (check_result.config.category) {
                case QualityCategory::TEST_COVERAGE:
                    recommendations.push_back("Increase test coverage to meet minimum threshold");
                    break;
                case QualityCategory::SECURITY_AUDIT:
                    recommendations.push_back("Address security vulnerabilities before release");
                    break;
                case QualityCategory::PERFORMANCE_VALIDATION:
                    recommendations.push_back("Investigate and fix performance regressions");
                    break;
                case QualityCategory::CODE_REVIEW:
                    recommendations.push_back("Improve code quality based on review findings");
                    break;
                default:
                    recommendations.push_back("Address issues in " + check_result.config.name);
                    break;
            }
        }
    }

    // Add general recommendations based on overall score
    if (report.overall_score < 70.0) {
        recommendations.push_back("Significant quality improvements needed before release");
    } else if (report.overall_score < 85.0) {
        recommendations.push_back("Consider addressing minor quality issues before release");
    }

    // Add specific recommendations based on issue types
    if (report.critical_issues > 0) {
        recommendations.push_back("Address all critical issues immediately");
    }

    return recommendations;
}

bool QualityAssuranceOrchestrator::integrate_with_pipeline(AutomatedTestingPipeline* pipeline) {
    if (!pipeline) {
        return false;
    }

    pipeline_integration_ = pipeline;
    log_quality_event("Integrated quality assurance with testing pipeline");
    return true;
}

void QualityAssuranceOrchestrator::update_historical_reports(const QualityReport& report) {
    std::lock_guard<std::mutex> lock(reports_mutex_);
    historical_reports_.push_back(report);

    // Keep only last 50 reports
    if (historical_reports_.size() > 50) {
        historical_reports_.erase(historical_reports_.begin());
    }
}

bool QualityAssuranceOrchestrator::has_quality_regression(const QualityReport& current, const QualityReport& baseline) {
    // Check for quality regression compared to baseline
    return (current.overall_score < baseline.overall_score - 10.0) || // 10% drop
           (current.critical_issues > baseline.critical_issues) ||
           (current.total_issues > baseline.total_issues * 1.5); // 50% increase in issues
}

std::string QualityAssuranceOrchestrator::generate_detailed_report(const QualityReport& report) {
    return generate_html_report(report);
}

std::string QualityAssuranceOrchestrator::generate_html_report(const QualityReport& report) {
    std::ostringstream html;

    html << "<!DOCTYPE html>" << std::endl;
    html << "<html><head><title>TurboSnail Quality Assurance Report</title>" << std::endl;
    html << "<style>" << std::endl;
    html << "body { font-family: 'Segoe UI', Arial, sans-serif; margin: 20px; background-color: #f8f9fa; }" << std::endl;
    html << ".qa-header { background: linear-gradient(135deg, #2c3e50 0%, #34495e 100%); color: white; padding: 30px; border-radius: 10px; margin-bottom: 30px; }" << std::endl;
    html << ".qa-summary { background: white; padding: 25px; border-radius: 10px; margin-bottom: 25px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }" << std::endl;
    html << ".qa-check { margin: 20px 0; padding: 20px; border-radius: 10px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }" << std::endl;
    html << ".check-passed { background: linear-gradient(135deg, #d4edda 0%, #c3e6cb 100%); border-left: 5px solid #28a745; }" << std::endl;
    html << ".check-failed { background: linear-gradient(135deg, #f8d7da 0%, #f5c6cb 100%); border-left: 5px solid #dc3545; }" << std::endl;
    html << ".quality-badge { display: inline-block; padding: 6px 12px; border-radius: 20px; font-size: 12px; font-weight: bold; margin-right: 8px; color: white; }" << std::endl;
    html << ".badge-excellent { background: linear-gradient(135deg, #28a745 0%, #20c997 100%); }" << std::endl;
    html << ".badge-good { background: linear-gradient(135deg, #17a2b8 0%, #138496 100%); }" << std::endl;
    html << ".badge-acceptable { background: linear-gradient(135deg, #ffc107 0%, #e0a800 100%); }" << std::endl;
    html << ".badge-marginal { background: linear-gradient(135deg, #fd7e14 0%, #e55a00 100%); }" << std::endl;
    html << ".badge-poor { background: linear-gradient(135deg, #dc3545 0%, #c82333 100%); }" << std::endl;
    html << ".metrics-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 20px; margin: 20px 0; }" << std::endl;
    html << ".metric-card { background: white; padding: 20px; border-radius: 10px; text-align: center; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }" << std::endl;
    html << ".metric-value { font-size: 24px; font-weight: bold; color: #2c3e50; }" << std::endl;
    html << ".metric-label { color: #6c757d; margin-top: 5px; }" << std::endl;
    html << "</style></head><body>" << std::endl;

    // Header
    html << "<div class='qa-header'>" << std::endl;
    html << "<h1>🔍 TurboSnail Quality Assurance Report</h1>" << std::endl;
    html << "<p><strong>Report ID:</strong> " << report.report_id << "</p>" << std::endl;
    html << "<p><strong>Generated:</strong> " << std::put_time(std::localtime(&(const time_t&)(std::chrono::system_clock::to_time_t(report.generated_at))), "%Y-%m-%d %H:%M:%S") << "</p>" << std::endl;
    html << "<p><strong>Project Version:</strong> " << report.project_version << "</p>" << std::endl;
    html << "</div>" << std::endl;

    // Executive Summary
    html << "<div class='qa-summary'>" << std::endl;
    html << "<h2>📊 Quality Executive Summary</h2>" << std::endl;

    html << "<div class='metrics-grid'>" << std::endl;
    html << "<div class='metric-card'>" << std::endl;
    html << "<div class='metric-value'>" << std::fixed << std::setprecision(1) << report.overall_score << "</div>" << std::endl;
    html << "<div class='metric-label'>Overall Quality Score</div>" << std::endl;
    html << "</div>" << std::endl;

    html << "<div class='metric-card'>" << std::endl;
    html << "<div class='metric-value'>" << report.check_results.size() << "</div>" << std::endl;
    html << "<div class='metric-label'>Quality Checks</div>" << std::endl;
    html << "</div>" << std::endl;

    html << "<div class='metric-card'>" << std::endl;
    html << "<div class='metric-value' style='color: " << (report.critical_issues == 0 ? "#28a745" : "#dc3545") << ";'>"
         << report.critical_issues << "</div>" << std::endl;
    html << "<div class='metric-label'>Critical Issues</div>" << std::endl;
    html << "</div>" << std::endl;

    html << "<div class='metric-card'>" << std::endl;
    html << "<div class='metric-value'>" << report.total_issues << "</div>" << std::endl;
    html << "<div class='metric-label'>Total Issues</div>" << std::endl;
    html << "</div>" << std::endl;

    html << "<div class='metric-card'>" << std::endl;
    const char* threshold_class = "badge-poor";
    switch (report.overall_threshold) {
        case QualityThreshold::EXCELLENT: threshold_class = "badge-excellent"; break;
        case QualityThreshold::GOOD: threshold_class = "badge-good"; break;
        case QualityThreshold::ACCEPTABLE: threshold_class = "badge-acceptable"; break;
        case QualityThreshold::MARGINAL: threshold_class = "badge-marginal"; break;
        case QualityThreshold::POOR: threshold_class = "badge-poor"; break;
    }
    html << "<span class='quality-badge " << threshold_class << "'>" << static_cast<int>(report.overall_threshold) << "</span>" << std::endl;
    html << "<div class='metric-label'>Quality Level</div>" << std::endl;
    html << "</div>" << std::endl;

    html << "<div class='metric-card'>" << std::endl;
    html << "<div class='metric-value' style='color: " << (report.passed_all_checks ? "#28a745" : "#dc3545") << ";'>"
         << (report.passed_all_checks ? "✅" : "❌") << "</div>" << std::endl;
    html << "<div class='metric-label'>Release Ready</div>" << std::endl;
    html << "</div>" << std::endl;
    html << "</div>" << std::endl;

    // Quality Check Results
    html << "<h2>🧪 Quality Check Results</h2>" << std::endl;

    for (const auto& check_result : report.check_results) {
        const char* css_class = check_result.passed ? "check-passed" : "check-failed";

        const char* threshold_class = "badge-poor";
        switch (check_result.achieved_threshold) {
            case QualityThreshold::EXCELLENT: threshold_class = "badge-excellent"; break;
            case QualityThreshold::GOOD: threshold_class = "badge-good"; break;
            case QualityThreshold::ACCEPTABLE: threshold_class = "badge-acceptable"; break;
            case QualityThreshold::MARGINAL: threshold_class = "badge-marginal"; break;
            case QualityThreshold::POOR: threshold_class = "badge-poor"; break;
        }

        html << "<div class='qa-check " << css_class << "'>" << std::endl;
        html << "<h3>" << check_result.config.name << "</h3>" << std::endl;
        html << "<div>" << std::endl;
        html << "<span class='quality-badge " << threshold_class << "'>"
             << static_cast<int>(check_result.achieved_threshold) << "</span>" << std::endl;
        html << "<span style='margin-left: 10px; font-weight: bold;'>Score: "
             << std::fixed << std::setprecision(1) << check_result.score << "</span>" << std::endl;
        html << "</div>" << std::endl;
        html << "<p><strong>Status:</strong> " << (check_result.passed ? "✅ PASSED" : "❌ FAILED") << "</p>" << std::endl;
        html << "<p><strong>Execution Time:</strong> " << check_result.execution_time.count() << "s</p>" << std::endl;

        if (!check_result.issues.empty()) {
            html << "<p><strong>Issues:</strong></p>" << std::endl;
            html << "<ul>" << std::endl;
            for (const auto& issue : check_result.issues) {
                html << "<li>" << issue << "</li>" << std::endl;
            }
            html << "</ul>" << std::endl;
        }

        if (!check_result.metrics.empty()) {
            html << "<p><strong>Metrics:</strong></p>" << std::endl;
            html << "<ul>" << std::endl;
            for (const auto& [key, value] : check_result.metrics) {
                html << "<li><strong>" << key << ":</strong> " << std::fixed << std::setprecision(2) << value << "</li>" << std::endl;
            }
            html << "</ul>" << std::endl;
        }

        html << "</div>" << std::endl;
    }

    // Recommendations
    if (!report.summary_recommendations.empty()) {
        html << "<h2>💡 Quality Improvement Recommendations</h2>" << std::endl;
        html << "<div class='qa-summary'>" << std::endl;
        html << "<ul>" << std::endl;
        for (const auto& recommendation : report.summary_recommendations) {
            html << "<li>" << recommendation << "</li>" << std::endl;
        }
        html << "</ul>" << std::endl;
        html << "</div>" << std::endl;
    }

    html << "</body></html>" << std::endl;
    return html.str();
}

// Helper methods
bool QualityAssuranceOrchestrator::validate_threshold(QualityThreshold achieved, QualityThreshold minimum) const {
    return static_cast<int>(achieved) >= static_cast<int>(minimum);
}

double QualityAssuranceOrchestrator::threshold_to_score(QualityThreshold threshold) const {
    switch (threshold) {
        case QualityThreshold::EXCELLENT: return 95.0;
        case QualityThreshold::GOOD: return 85.0;
        case QualityThreshold::ACCEPTABLE: return 75.0;
        case QualityThreshold::MARGINAL: return 60.0;
        case QualityThreshold::POOR: return 0.0;
        default: return 0.0;
    }
}

QualityThreshold QualityAssuranceOrchestrator::score_to_threshold(double score) const {
    if (score >= 95.0) return QualityThreshold::EXCELLENT;
    if (score >= 85.0) return QualityThreshold::GOOD;
    if (score >= 75.0) return QualityThreshold::ACCEPTABLE;
    if (score >= 60.0) return QualityThreshold::MARGINAL;
    return QualityThreshold::POOR;
}

void QualityAssuranceOrchestrator::log_quality_event(const std::string& event) {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    std::cout << "[QA] " << oss.str() << " - " << event << std::endl;
}

// CodeReviewAutomation implementation
CodeReviewAutomation::ReviewResult CodeReviewAutomation::perform_code_review(const QualityCheckConfig& config) {
    ReviewResult result;

    try {
        // Get files to review
        std::vector<std::string> files_to_review;
        for (const auto& pattern : config.file_patterns) {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(".")) {
                if (std::filesystem::is_regular_file(entry) &&
                    entry.path().string().find(pattern) != std::string::npos) {
                    if (!should_exclude_file(entry.path().string(), config.exclude_patterns)) {
                        files_to_review.push_back(entry.path().string());
                    }
                }
            }
        }

        result.files_reviewed = files_to_review.size();

        // Analyze each file
        for (const auto& file_path : files_to_review) {
            if (file_path.ends_with(".cpp") || file_path.ends_with(".hpp")) {
                auto cpp_issues = analyze_cpp_code(file_path);
                result.issues.insert(result.issues.end(), cpp_issues.begin(), cpp_issues.end());
            } else if (file_path.ends_with(".py")) {
                auto py_issues = analyze_python_code(file_path);
                result.issues.insert(result.issues.end(), py_issues.begin(), py_issues.end());
            } else if (file_path.ends_with(".js") || file_path.ends_with(".ts")) {
                auto js_issues = analyze_javascript_code(file_path);
                result.issues.insert(result.issues.end(), js_issues.begin(), js_issues.end());
            }

            // Calculate complexity
            double complexity = calculate_complexity_metric(file_path);
            result.total_lines_reviewed += std::count_if(std::ifstream(file_path).rdbuf(),
                [](char c) { return c == '\n'; });
        }

        // Calculate scores
        result.complexity_score = 85.0; // Example score
        result.maintainability_score = 80.0; // Example score
        result.readability_score = 75.0; // Example score

        // Count issues by type
        for (const auto& issue : result.issues) {
            result.issue_counts[issue.severity]++;
        }

    } catch (const std::exception& e) {
        // Return empty result on error
    }

    return result;
}

std::vector<CodeReviewAutomation::CodeIssue> CodeReviewAutomation::analyze_cpp_code(const std::string& file_path) {
    std::vector<CodeIssue> issues;

    try {
        std::ifstream file(file_path);
        std::string line;
        size_t line_number = 0;

        while (std::getline(file, line)) {
            line_number++;

            // Check for common code smells
            if (line.find("TODO") != std::string::npos || line.find("FIXME") != std::string::npos) {
                CodeIssue issue;
                issue.file_path = file_path;
                issue.line_number = line_number;
                issue.severity = "LOW";
                issue.rule_id = "TODO_COMMENT";
                issue.description = "TODO comment found - should be addressed";
                issue.recommendation = "Complete the TODO or create a proper issue";
                issue.auto_fixable = false;
                issues.push_back(issue);
            }

            // Check for very long lines
            if (line.length() > 120) {
                CodeIssue issue;
                issue.file_path = file_path;
                issue.line_number = line_number;
                issue.severity = "LOW";
                issue.rule_id = "LONG_LINE";
                issue.description = "Line too long (" + std::to_string(line.length()) + " characters)";
                issue.recommendation = "Break long lines into multiple lines";
                issue.auto_fixable = true;
                issues.push_back(issue);
            }

            // Check for magic numbers
            std::regex magic_number_regex(R"(\b\d+\.\d+\b|\b\d+\b)(?![a-zA-Z_])");
            std::sregex_iterator it(line.begin(), line.end(), magic_number_regex);
            std::sregex_iterator end;

            for (auto i = it; i != end; ++i) {
                std::string number = i->str();
                if (number != "0" && number != "1" && number != "2") {
                    CodeIssue issue;
                    issue.file_path = file_path;
                    issue.line_number = line_number;
                    issue.severity = "LOW";
                    issue.rule_id = "MAGIC_NUMBER";
                    issue.description = "Magic number detected: " + number;
                    issue.recommendation = "Replace magic number with named constant";
                    issue.auto_fixable = true;
                    issues.push_back(issue);
                }
            }
        }

    } catch (const std::exception& e) {
        // Ignore file reading errors
    }

    return issues;
}

std::vector<CodeReviewAutomation::CodeIssue> CodeReviewAutomation::analyze_python_code(const std::string& file_path) {
    // Placeholder for Python code analysis
    return {};
}

std::vector<CodeReviewAutomation::CodeIssue> CodeReviewAutomation::analyze_javascript_code(const std::string& file_path) {
    // Placeholder for JavaScript code analysis
    return {};
}

double CodeReviewAutomation::calculate_complexity_metric(const std::string& file_path) {
    // Placeholder for cyclomatic complexity calculation
    return 5.0; // Example complexity score
}

bool CodeReviewAutomation::should_exclude_file(const std::string& file_path, const std::vector<std::string>& exclude_patterns) {
    for (const auto& pattern : exclude_patterns) {
        if (file_path.find(pattern) != std::string::npos) {
            return true;
        }
    }
    return false;
}

// QualityGateDefinitions implementation
std::vector<QualityCheckConfig> QualityGateDefinitions::get_default_quality_gates() {
    return {
        create_code_review_gate(),
        create_static_analysis_gate(),
        create_dynamic_analysis_gate(),
        create_performance_gate(),
        create_security_gate(),
        create_coverage_gate(),
        create_documentation_gate(),
        create_build_quality_gate()
    };
}

QualityCheckConfig QualityGateDefinitions::create_code_review_gate() {
    QualityCheckConfig config;
    config.category = QualityCategory::CODE_REVIEW;
    config.name = "Code Review Quality";
    config.description = "Automated code review and quality analysis";
    config.minimum_threshold = QualityThreshold::GOOD;
    config.blocking = false;
    config.file_patterns = {"*.cpp", "*.hpp", "*.c", "*.h"};
    config.exclude_patterns = {"tests/", "third_party/", "build/"};
    return config;
}

QualityCheckConfig QualityGateDefinitions::create_static_analysis_gate() {
    QualityCheckConfig config;
    config.category = QualityCategory::STATIC_ANALYSIS;
    config.name = "Static Analysis";
    config.description = "Static code analysis for security and quality";
    config.minimum_threshold = QualityThreshold::GOOD;
    config.blocking = true;
    config.file_patterns = {"*.cpp", "*.hpp", "*.c", "*.h"};
    return config;
}

QualityCheckConfig QualityGateDefinitions::create_dynamic_analysis_gate() {
    QualityCheckConfig config;
    config.category = QualityCategory::DYNAMIC_ANALYSIS;
    config.name = "Dynamic Analysis";
    config.description = "Dynamic analysis for runtime issues";
    config.minimum_threshold = QualityThreshold::GOOD;
    config.blocking = true;
    return config;
}

QualityCheckConfig QualityGateDefinitions::create_performance_gate() {
    QualityCheckConfig config;
    config.category = QualityCategory::PERFORMANCE_VALIDATION;
    config.name = "Performance Validation";
    config.description = "Performance benchmarking and regression detection";
    config.minimum_threshold = QualityThreshold::GOOD;
    config.blocking = false;
    return config;
}

QualityCheckConfig QualityGateDefinitions::create_security_gate() {
    QualityCheckConfig config;
    config.category = QualityCategory::SECURITY_AUDIT;
    config.name = "Security Audit";
    config.description = "Security vulnerability assessment";
    config.minimum_threshold = QualityThreshold::GOOD;
    config.blocking = true;
    return config;
}

QualityCheckConfig QualityGateDefinitions::create_coverage_gate() {
    QualityCheckConfig config;
    config.category = QualityCategory::TEST_COVERAGE;
    config.name = "Test Coverage";
    config.description = "Code coverage analysis";
    config.minimum_threshold = QualityThreshold::GOOD;
    config.blocking = false;
    return config;
}

QualityCheckConfig QualityGateDefinitions::create_documentation_gate() {
    QualityCheckConfig config;
    config.category = QualityCategory::DOCUMENTATION_QUALITY;
    config.name = "Documentation Quality";
    config.description = "Documentation completeness and quality";
    config.minimum_threshold = QualityThreshold::ACCEPTABLE;
    config.blocking = false;
    return config;
}

QualityCheckConfig QualityGateDefinitions::create_build_quality_gate() {
    QualityCheckConfig config;
    config.category = QualityCategory::BUILD_QUALITY;
    config.name = "Build Quality";
    config.description = "Build system quality and stability";
    config.minimum_threshold = QualityThreshold::GOOD;
    config.blocking = true;
    return config;
}

// Global quality assurance orchestrator
QualityAssuranceOrchestrator g_quality_orchestrator;

// Convenience functions
QualityReport run_quality_assessment() {
    return g_quality_orchestrator.run_quality_assessment();
}

bool validate_release_readiness() {
    auto report = g_quality_orchestrator.run_quality_assessment();
    return g_quality_orchestrator.meets_release_readiness(report);
}

bool start_quality_monitoring() {
    return g_quality_orchestrator.start_continuous_monitoring();
}

bool stop_quality_monitoring() {
    return g_quality_orchestrator.stop_continuous_monitoring();
}

std::string get_quality_report() {
    auto report = g_quality_orchestrator.run_quality_assessment();
    return g_quality_orchestrator.generate_detailed_report(report);
}

std::vector<std::string> get_quality_recommendations() {
    auto report = g_quality_orchestrator.run_quality_assessment();
    return report.summary_recommendations;
}

bool meets_quality_thresholds() {
    auto report = g_quality_orchestrator.run_quality_assessment();
    return g_quality_orchestrator.validate_quality_gates(report);
}

} // namespace testing
} // namespace turbo_snail