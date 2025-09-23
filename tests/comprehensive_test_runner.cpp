/**
 * @file comprehensive_test_runner.cpp
 * @brief Comprehensive test runner for TurboSnail validation across all platforms
 *
 * This executable provides:
 * - Complete test suite execution for all testing frameworks
 * - Multi-platform validation support
 * - Production readiness assessment
 * - Comprehensive reporting and analysis
 */

#include "comprehensive_testing_framework.hpp"
#include "enterprise_test_suites.hpp"
#include "automated_testing_pipeline.hpp"
#include "quality_assurance_framework.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>

using namespace turbo_snail::testing;

// Test runner configuration
struct TestRunnerConfig {
    bool run_comprehensive_tests;
    bool run_enterprise_tests;
    bool run_quality_assessment;
    bool run_performance_benchmarks;
    bool run_security_audit;
    bool generate_html_report;
    bool generate_json_report;
    bool generate_xml_report;
    std::string output_directory;
    std::string report_prefix;
    bool verbose_output;
    bool parallel_execution;
    size_t max_threads;
    std::chrono::seconds timeout;

    TestRunnerConfig() : run_comprehensive_tests(true),
                         run_enterprise_tests(true),
                         run_quality_assessment(true),
                         run_performance_benchmarks(true),
                         run_security_audit(true),
                         generate_html_report(true),
                         generate_json_report(true),
                         generate_xml_report(true),
                         output_directory("./test_reports"),
                         report_prefix("turbo_snail_test_report"),
                         verbose_output(true),
                         parallel_execution(true),
                         max_threads(4),
                         timeout(std::chrono::seconds(1800)) {}
};

// Test execution results
struct TestExecutionSummary {
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::chrono::seconds total_duration;

    // Comprehensive testing results
    size_t comprehensive_total_tests;
    size_t comprehensive_passed_tests;
    size_t comprehensive_failed_tests;
    bool comprehensive_passed;

    // Enterprise testing results
    size_t enterprise_total_tests;
    size_t enterprise_passed_tests;
    size_t enterprise_failed_tests;
    bool enterprise_passed;

    // Quality assessment results
    double quality_overall_score;
    QualityThreshold quality_overall_threshold;
    bool quality_passed;
    size_t quality_critical_issues;

    // Performance benchmark results
    double performance_overall_score;
    bool performance_passed;
    size_t performance_regressions;

    // Security audit results
    double security_overall_score;
    bool security_passed;
    size_t security_critical_findings;

    // Overall assessment
    bool overall_success;
    std::string platform_info;
    std::string build_info;
    std::vector<std::string> recommendations;
    std::vector<std::string> critical_issues;

    TestExecutionSummary() : total_duration(0),
                            comprehensive_total_tests(0), comprehensive_passed_tests(0),
                            comprehensive_failed_tests(0), comprehensive_passed(false),
                            enterprise_total_tests(0), enterprise_passed_tests(0),
                            enterprise_failed_tests(0), enterprise_passed(false),
                            quality_overall_score(0.0), quality_overall_threshold(QualityThreshold::POOR),
                            quality_passed(false), quality_critical_issues(0),
                            performance_overall_score(0.0), performance_passed(false),
                            performance_regressions(0), security_overall_score(0.0),
                            security_passed(false), security_critical_findings(0),
                            overall_success(false) {}
};

// Platform detection
std::string detect_platform_info() {
#ifdef _WIN32
    return "Windows x64";
#elif __linux__
    return "Linux x64";
#elif __APPLE__
    return "macOS x64";
#else
    return "Unknown Platform";
#endif
}

// Build information
std::string get_build_info() {
    std::ostringstream info;
    info << "TurboSnail v1.0.0";
    info << " | Built: " << __DATE__ << " " << __TIME__;
    info << " | Compiler: " <<
#ifdef _MSC_VER
        "MSVC " << _MSC_VER;
#elif __GNUC__
        "GCC " << __GNUC__ << "." << __GNUC_MINOR__ << "." << __GNUC_PATCHLEVEL__;
#elif __clang__
        "Clang " << __clang_major__ << "." << __clang_minor__ << "." << __clang_patchlevel__;
#else
        "Unknown";
#endif
    return info.str();
}

// Comprehensive test execution
bool execute_comprehensive_tests(TestExecutionSummary& summary, const TestRunnerConfig& config) {
    std::cout << "\n🧪 Executing Comprehensive Testing Framework..." << std::endl;

    try {
        ComprehensiveTestOrchestrator orchestrator;

        if (config.parallel_execution) {
            orchestrator.set_parallel_execution(true);
            orchestrator.set_max_concurrent_tests(config.max_threads);
        }

        orchestrator.set_test_timeout(config.timeout);

        bool success = orchestrator.run_all_advanced_tests();

        const auto& results = orchestrator.get_results();

        summary.comprehensive_total_tests = results.size();
        summary.comprehensive_passed_tests = std::count_if(results.begin(), results.end(),
            [](const AdvancedTestResult& r) { return r.passed; });
        summary.comprehensive_failed_tests = summary.comprehensive_total_tests - summary.comprehensive_passed_tests;
        summary.comprehensive_passed = success;

        std::cout << "✅ Comprehensive Testing: " << summary.comprehensive_passed_tests << "/"
                  << summary.comprehensive_total_tests << " tests passed" << std::endl;

        return success;

    } catch (const std::exception& e) {
        std::cout << "❌ Comprehensive Testing failed: " << e.what() << std::endl;
        return false;
    }
}

// Enterprise test execution
bool execute_enterprise_tests(TestExecutionSummary& summary, const TestRunnerConfig& config) {
    std::cout << "\n🏢 Executing Enterprise Testing Suite..." << std::endl;

    try {
        EnterpriseTestOrchestrator orchestrator;

        if (config.parallel_execution) {
            orchestrator.set_parallel_execution(true);
        }

        bool success = orchestrator.run_all_enterprise_tests();

        const auto& results = orchestrator.get_enterprise_results();

        summary.enterprise_total_tests = results.size();
        summary.enterprise_passed_tests = std::count_if(results.begin(), results.end(),
            [](const AdvancedTestResult& r) { return r.passed; });
        summary.enterprise_failed_tests = summary.enterprise_total_tests - summary.enterprise_passed_tests;
        summary.enterprise_passed = success;

        std::cout << "✅ Enterprise Testing: " << summary.enterprise_passed_tests << "/"
                  << summary.enterprise_total_tests << " tests passed" << std::endl;

        return success;

    } catch (const std::exception& e) {
        std::cout << "❌ Enterprise Testing failed: " << e.what() << std::endl;
        return false;
    }
}

// Quality assessment execution
bool execute_quality_assessment(TestExecutionSummary& summary, const TestRunnerConfig& config) {
    std::cout << "\n🔍 Executing Quality Assessment..." << std::endl;

    try {
        QualityAssuranceOrchestrator orchestrator;

        auto quality_report = orchestrator.run_quality_assessment();

        summary.quality_overall_score = quality_report.overall_score;
        summary.quality_overall_threshold = quality_report.overall_threshold;
        summary.quality_passed = quality_report.passed_all_checks;
        summary.quality_critical_issues = quality_report.critical_issues;

        std::cout << "✅ Quality Assessment: Score " << std::fixed << std::setprecision(1)
                  << summary.quality_overall_score << " ("
                  << static_cast<int>(summary.quality_overall_threshold) << ")" << std::endl;

        // Add critical issues to summary
        for (const auto& check_result : quality_report.check_results) {
            if (check_result.has_critical_issues) {
                summary.critical_issues.insert(summary.critical_issues.end(),
                    check_result.issues.begin(), check_result.issues.end());
            }
        }

        return quality_report.passed_all_checks;

    } catch (const std::exception& e) {
        std::cout << "❌ Quality Assessment failed: " << e.what() << std::endl;
        return false;
    }
}

// Performance benchmark execution
bool execute_performance_benchmarks(TestExecutionSummary& summary, const TestRunnerConfig& config) {
    std::cout << "\n⚡ Executing Performance Benchmarks..." << std::endl;

    try {
        PerformanceBenchmarking::BenchmarkSuite benchmark_suite;

        QualityCheckConfig benchmark_config;
        benchmark_config.category = QualityCategory::PERFORMANCE_VALIDATION;
        benchmark_config.name = "Performance Benchmarks";
        benchmark_config.timeout = config.timeout;

        benchmark_suite = PerformanceBenchmarking::run_performance_benchmarks(benchmark_config);

        summary.performance_overall_score = benchmark_suite.overall_score;
        summary.performance_passed = !benchmark_suite.has_regressions;
        summary.performance_regressions = benchmark_suite.regression_count;

        std::cout << "✅ Performance Benchmarks: Score " << std::fixed << std::setprecision(1)
                  << summary.performance_overall_score
                  << (benchmark_suite.has_regressions ? " (Regressions detected)" : " (No regressions)") << std::endl;

        return !benchmark_suite.has_regressions;

    } catch (const std::exception& e) {
        std::cout << "❌ Performance Benchmarks failed: " << e.what() << std::endl;
        return false;
    }
}

// Security audit execution
bool execute_security_audit(TestExecutionSummary& summary, const TestRunnerConfig& config) {
    std::cout << "\n🔒 Executing Security Audit..." << std::endl;

    try {
        QualityCheckConfig security_config;
        security_config.category = QualityCategory::SECURITY_AUDIT;
        security_config.name = "Security Audit";
        security_config.timeout = config.timeout;

        auto audit_report = SecurityAuditPreparation::prepare_security_audit(security_config);

        summary.security_overall_score = audit_report.overall_security_score;
        summary.security_passed = audit_report.audit_passed;
        summary.security_critical_findings = audit_report.critical_findings;

        // Add security critical findings to summary
        for (const auto& finding : audit_report.findings) {
            if (finding.severity == "CRITICAL" || finding.severity == "HIGH") {
                summary.critical_issues.push_back("Security: " + finding.description);
            }
        }

        std::cout << "✅ Security Audit: Score " << std::fixed << std::setprecision(1)
                  << summary.security_overall_score
                  << " (" << summary.security_critical_findings << " critical findings)" << std::endl;

        return audit_report.audit_passed;

    } catch (const std::exception& e) {
        std::cout << "❌ Security Audit failed: " << e.what() << std::endl;
        return false;
    }
}

// Report generation
bool generate_reports(const TestExecutionSummary& summary, const TestRunnerConfig& config) {
    std::cout << "\n📊 Generating Test Reports..." << std::endl;

    // Create output directory
    std::filesystem::create_directories(config.output_directory);

    // Generate timestamp for report filenames
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);
    std::ostringstream timestamp_stream;
    timestamp_stream << std::put_time(std::localtime(&timestamp), "%Y%m%d_%H%M%S");

    std::string base_filename = config.output_directory + "/" + config.report_prefix + "_" + timestamp_stream.str();

    bool all_reports_generated = true;

    // Generate HTML report
    if (config.generate_html_report) {
        std::string html_filename = base_filename + ".html";
        std::ofstream html_file(html_filename);

        if (html_file.is_open()) {
            html_file << generate_html_report(summary);
            html_file.close();
            std::cout << "✅ HTML report generated: " << html_filename << std::endl;
        } else {
            std::cout << "❌ Failed to generate HTML report" << std::endl;
            all_reports_generated = false;
        }
    }

    // Generate JSON report
    if (config.generate_json_report) {
        std::string json_filename = base_filename + ".json";
        std::ofstream json_file(json_filename);

        if (json_file.is_open()) {
            json_file << generate_json_report(summary);
            json_file.close();
            std::cout << "✅ JSON report generated: " << json_filename << std::endl;
        } else {
            std::cout << "❌ Failed to generate JSON report" << std::endl;
            all_reports_generated = false;
        }
    }

    // Generate XML report
    if (config.generate_xml_report) {
        std::string xml_filename = base_filename + ".xml";
        std::ofstream xml_file(xml_filename);

        if (xml_file.is_open()) {
            xml_file << generate_xml_report(summary);
            xml_file.close();
            std::cout << "✅ XML report generated: " << xml_filename << std::endl;
        } else {
            std::cout << "❌ Failed to generate XML report" << std::endl;
            all_reports_generated = false;
        }
    }

    return all_reports_generated;
}

// HTML report generation
std::string generate_html_report(const TestExecutionSummary& summary) {
    std::ostringstream html;

    auto timestamp = std::chrono::system_clock::to_time_t(summary.start_time);

    html << "<!DOCTYPE html>" << std::endl;
    html << "<html><head><title>TurboSnail Comprehensive Test Report</title>" << std::endl;
    html << "<style>" << std::endl;
    html << "body { font-family: 'Segoe UI', Arial, sans-serif; margin: 20px; background-color: #f8f9fa; }" << std::endl;
    html << ".header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; padding: 30px; border-radius: 10px; margin-bottom: 30px; }" << std::endl;
    html << ".summary { background: white; padding: 25px; border-radius: 10px; margin-bottom: 25px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }" << std::endl;
    html << ".results-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); gap: 20px; margin: 20px 0; }" << std::endl;
    html << ".result-card { background: white; padding: 20px; border-radius: 10px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }" << std::endl;
    html << ".success { border-left: 5px solid #28a745; }" << std::endl;
    html << ".failure { border-left: 5px solid #dc3545; }" << std::endl;
    html << ".warning { border-left: 5px solid #ffc107; }" << std::endl;
    html << ".metric { display: flex; justify-content: space-between; margin: 10px 0; padding: 8px 0; border-bottom: 1px solid #eee; }" << std::endl;
    html << ".metric-label { font-weight: bold; color: #495057; }" << std::endl;
    html << ".metric-value { color: " << (summary.overall_success ? "#28a745" : "#dc3545") << "; }" << std::endl;
    html << ".status { display: inline-block; padding: 4px 12px; border-radius: 20px; font-size: 12px; font-weight: bold; color: white; }" << std::endl;
    html << ".status-success { background-color: #28a745; }" << std::endl;
    html << ".status-failure { background-color: #dc3545; }" << std::endl;
    html << "</style></head><body>" << std::endl;

    // Header
    html << "<div class='header'>" << std::endl;
    html << "<h1>🚀 TurboSnail Comprehensive Test Report</h1>" << std::endl;
    html << "<p><strong>Generated:</strong> " << std::put_time(std::localtime(&timestamp), "%Y-%m-%d %H:%M:%S") << "</p>" << std::endl;
    html << "<p><strong>Platform:</strong> " << summary.platform_info << "</p>" << std::endl;
    html << "<p><strong>Build:</strong> " << summary.build_info << "</p>" << std::endl;
    html << "<p><strong>Duration:</strong> " << summary.total_duration.count() << " seconds</p>" << std::endl;
    html << "</div>" << std::endl;

    // Overall Summary
    html << "<div class='summary'>" << std::endl;
    html << "<h2>📊 Overall Test Summary</h2>" << std::endl;
    html << "<div class='metric'>" << std::endl;
    html << "<span class='metric-label'>Overall Status:</span>" << std::endl;
    html << "<span class='status " << (summary.overall_success ? "status-success" : "status-failure") << "'>"
         << (summary.overall_success ? "✅ SUCCESS" : "❌ FAILED") << "</span>" << std::endl;
    html << "</div>" << std::endl;
    html << "</div>" << std::endl;

    // Detailed Results
    html << "<div class='results-grid'>" << std::endl;

    // Comprehensive Testing
    html << "<div class='result-card " << (summary.comprehensive_passed ? "success" : "failure") << "'>" << std::endl;
    html << "<h3>🧪 Comprehensive Testing</h3>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Status:</span><span class='metric-value'>"
         << (summary.comprehensive_passed ? "PASSED" : "FAILED") << "</span></div>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Tests Passed:</span><span class='metric-value'>"
         << summary.comprehensive_passed_tests << "/" << summary.comprehensive_total_tests << "</span></div>" << std::endl;
    html << "</div>" << std::endl;

    // Enterprise Testing
    html << "<div class='result-card " << (summary.enterprise_passed ? "success" : "failure") << "'>" << std::endl;
    html << "<h3>🏢 Enterprise Testing</h3>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Status:</span><span class='metric-value'>"
         << (summary.enterprise_passed ? "PASSED" : "FAILED") << "</span></div>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Tests Passed:</span><span class='metric-value'>"
         << summary.enterprise_passed_tests << "/" << summary.enterprise_total_tests << "</span></div>" << std::endl;
    html << "</div>" << std::endl;

    // Quality Assessment
    html << "<div class='result-card " << (summary.quality_passed ? "success" : "failure") . "'>" << std::endl;
    html << "<h3>🔍 Quality Assessment</h3>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Status:</span><span class='metric-value'>"
         << (summary.quality_passed ? "PASSED" : "FAILED") << "</span></div>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Quality Score:</span><span class='metric-value'>"
         << std::fixed << std::setprecision(1) << summary.quality_overall_score << "</span></div>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Critical Issues:</span><span class='metric-value'>"
         << summary.quality_critical_issues << "</span></div>" << std::endl;
    html << "</div>" << std::endl;

    // Performance Benchmarks
    html << "<div class='result-card " << (summary.performance_passed ? "success" : "failure") . "'>" << std::endl;
    html << "<h3>⚡ Performance Benchmarks</h3>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Status:</span><span class='metric-value'>"
         << (summary.performance_passed ? "PASSED" : "FAILED") << "</span></div>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Performance Score:</span><span class='metric-value'>"
         << std::fixed << std::setprecision(1) << summary.performance_overall_score << "</span></div>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Regressions:</span><span class='metric-value'>"
         << summary.performance_regressions << "</span></div>" << std::endl;
    html << "</div>" << std::endl;

    // Security Audit
    html << "<div class='result-card " << (summary.security_passed ? "success" : "failure") . "'>" << std::endl;
    html << "<h3>🔒 Security Audit</h3>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Status:</span><span class='metric-value'>"
         << (summary.security_passed ? "PASSED" : "FAILED") << "</span></div>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Security Score:</span><span class='metric-value'>"
         << std::fixed << std::setprecision(1) << summary.security_overall_score << "</span></div>" << std::endl;
    html << "<div class='metric'><span class='metric-label'>Critical Findings:</span><span class='metric-value'>"
         << summary.security_critical_findings << "</span></div>" << std::endl;
    html << "</div>" << std::endl;

    html << "</div>" << std::endl;

    // Critical Issues
    if (!summary.critical_issues.empty()) {
        html << "<div class='summary'>" << std::endl;
        html << "<h2>⚠️ Critical Issues</h2>" << std::endl;
        html << "<ul>" << std::endl;
        for (const auto& issue : summary.critical_issues) {
            html << "<li>" << issue << "</li>" << std::endl;
        }
        html << "</ul>" << std::endl;
        html << "</div>" << std::endl;
    }

    // Recommendations
    if (!summary.recommendations.empty()) {
        html << "<div class='summary'>" << std::endl;
        html << "<h2>💡 Recommendations</h2>" << std::endl;
        html << "<ul>" << std::endl;
        for (const auto& recommendation : summary.recommendations) {
            html << "<li>" << recommendation << "</li>" << std::endl;
        }
        html << "</ul>" << std::endl;
        html << "</div>" << std::endl;
    }

    html << "</body></html>" << std::endl;

    return html.str();
}

// JSON report generation
std::string generate_json_report(const TestExecutionSummary& summary) {
    nlohmann::json report;

    auto timestamp = std::chrono::system_clock::to_time_t(summary.start_time);

    report["timestamp"] = std::put_time(std::localtime(&timestamp), "%Y-%m-%d %H:%M:%S");
    report["platform"] = summary.platform_info;
    report["build_info"] = summary.build_info;
    report["duration_seconds"] = summary.total_duration.count();
    report["overall_success"] = summary.overall_success;

    // Comprehensive testing
    report["comprehensive_testing"] = {
        {"passed", summary.comprehensive_passed},
        {"total_tests", summary.comprehensive_total_tests},
        {"passed_tests", summary.comprehensive_passed_tests},
        {"failed_tests", summary.comprehensive_failed_tests}
    };

    // Enterprise testing
    report["enterprise_testing"] = {
        {"passed", summary.enterprise_passed},
        {"total_tests", summary.enterprise_total_tests},
        {"passed_tests", summary.enterprise_passed_tests},
        {"failed_tests", summary.enterprise_failed_tests}
    };

    // Quality assessment
    report["quality_assessment"] = {
        {"passed", summary.quality_passed},
        {"overall_score", summary.quality_overall_score},
        {"threshold", static_cast<int>(summary.quality_overall_threshold)},
        {"critical_issues", summary.quality_critical_issues}
    };

    // Performance benchmarks
    report["performance_benchmarks"] = {
        {"passed", summary.performance_passed},
        {"overall_score", summary.performance_overall_score},
        {"regressions", summary.performance_regressions}
    };

    // Security audit
    report["security_audit"] = {
        {"passed", summary.security_passed},
        {"overall_score", summary.security_overall_score},
        {"critical_findings", summary.security_critical_findings}
    };

    // Issues and recommendations
    report["critical_issues"] = summary.critical_issues;
    report["recommendations"] = summary.recommendations;

    return report.dump(4);
}

// XML report generation
std::string generate_xml_report(const TestExecutionSummary& summary) {
    std::ostringstream xml;

    auto timestamp = std::chrono::system_clock::to_time_t(summary.start_time);

    xml << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" << std::endl;
    xml << "<testreport>" << std::endl;
    xml << "  <timestamp>" << std::put_time(std::localtime(&timestamp), "%Y-%m-%d %H:%M:%S") << "</timestamp>" << std::endl;
    xml << "  <platform>" << summary.platform_info << "</platform>" << std::endl;
    xml << "  <build_info>" << summary.build_info << "</build_info>" << std::endl;
    xml << "  <duration_seconds>" << summary.total_duration.count() << "</duration_seconds>" << std::endl;
    xml << "  <overall_success>" << (summary.overall_success ? "true" : "false") << "</overall_success>" << std::endl;

    xml << "  <comprehensive_testing>" << std::endl;
    xml << "    <passed>" << (summary.comprehensive_passed ? "true" : "false") << "</passed>" << std::endl;
    xml << "    <total_tests>" << summary.comprehensive_total_tests << "</total_tests>" << std::endl;
    xml << "    <passed_tests>" << summary.comprehensive_passed_tests << "</passed_tests>" << std::endl;
    xml << "    <failed_tests>" << summary.comprehensive_failed_tests << "</failed_tests>" << std::endl;
    xml << "  </comprehensive_testing>" << std::endl;

    xml << "  <enterprise_testing>" << std::endl;
    xml << "    <passed>" << (summary.enterprise_passed ? "true" : "false") << "</passed>" << std::endl;
    xml << "    <total_tests>" << summary.enterprise_total_tests << "</total_tests>" << std::endl;
    xml << "    <passed_tests>" << summary.enterprise_passed_tests << "</passed_tests>" << std::endl;
    xml << "    <failed_tests>" << summary.enterprise_failed_tests << "</failed_tests>" << std::endl;
    xml << "  </enterprise_testing>" << std::endl;

    xml << "  <quality_assessment>" << std::endl;
    xml << "    <passed>" << (summary.quality_passed ? "true" : "false") << "</passed>" << std::endl;
    xml << "    <overall_score>" << summary.quality_overall_score << "</overall_score>" << std::endl;
    xml << "    <threshold>" << static_cast<int>(summary.quality_overall_threshold) << "</threshold>" << std::endl;
    xml << "    <critical_issues>" << summary.quality_critical_issues << "</critical_issues>" << std::endl;
    xml << "  </quality_assessment>" << std::endl;

    xml << "  <performance_benchmarks>" << std::endl;
    xml << "    <passed>" << (summary.performance_passed ? "true" : "false") << "</passed>" << std::endl;
    xml << "    <overall_score>" << summary.performance_overall_score << "</overall_score>" << std::endl;
    xml << "    <regressions>" << summary.performance_regressions << "</regressions>" << std::endl;
    xml << "  </performance_benchmarks>" << std::endl;

    xml << "  <security_audit>" << std::endl;
    xml << "    <passed>" << (summary.security_passed ? "true" : "false") << "</passed>" << std::endl;
    xml << "    <overall_score>" << summary.security_overall_score << "</overall_score>" << std::endl;
    xml << "    <critical_findings>" << summary.security_critical_findings << "</critical_findings>" << std::endl;
    xml << "  </security_audit>" << std::endl;

    xml << "  <critical_issues>" << std::endl;
    for (const auto& issue : summary.critical_issues) {
        xml << "    <issue>" << issue << "</issue>" << std::endl;
    }
    xml << "  </critical_issues>" << std::endl;

    xml << "  <recommendations>" << std::endl;
    for (const auto& recommendation : summary.recommendations) {
        xml << "    <recommendation>" << recommendation << "</recommendation>" << std::endl;
    }
    xml << "  </recommendations>" << std::endl;

    xml << "</testreport>" << std::endl;

    return xml.str();
}

// Print usage information
void print_usage(const std::string& program_name) {
    std::cout << "TurboSnail Comprehensive Test Runner" << std::endl;
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --help, -h                 Show this help message" << std::endl;
    std::cout << "  --comprehensive            Run comprehensive tests (default: true)" << std::endl;
    std::cout << "  --enterprise               Run enterprise tests (default: true)" << std::endl;
    std::cout << "  --quality                  Run quality assessment (default: true)" << std::endl;
    std::cout << "  --performance              Run performance benchmarks (default: true)" << std::endl;
    std::cout << "  --security                 Run security audit (default: true)" << std::endl;
    std::cout << "  --html                     Generate HTML report (default: true)" << std::endl;
    std::cout << "  --json                     Generate JSON report (default: true)" << std::endl;
    std::cout << "  --xml                      Generate XML report (default: true)" << std::endl;
    std::cout << "  --output-dir <dir>         Output directory for reports (default: ./test_reports)" << std::endl;
    std::cout << "  --report-prefix <prefix>   Report file prefix (default: turbo_snail_test_report)" << std::endl;
    std::cout << "  --verbose, -v              Enable verbose output (default: true)" << std::endl;
    std::cout << "  --parallel                 Enable parallel execution (default: true)" << std::endl;
    std::cout << "  --threads <count>          Maximum number of threads (default: 4)" << std::endl;
    std::cout << "  --timeout <seconds>        Test execution timeout (default: 1800)" << std::endl;
    std::cout << std::endl;
}

// Parse command line arguments
TestRunnerConfig parse_arguments(int argc, char* argv[]) {
    TestRunnerConfig config;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            exit(0);
        } else if (arg == "--no-comprehensive") {
            config.run_comprehensive_tests = false;
        } else if (arg == "--no-enterprise") {
            config.run_enterprise_tests = false;
        } else if (arg == "--no-quality") {
            config.run_quality_assessment = false;
        } else if (arg == "--no-performance") {
            config.run_performance_benchmarks = false;
        } else if (arg == "--no-security") {
            config.run_security_audit = false;
        } else if (arg == "--no-html") {
            config.generate_html_report = false;
        } else if (arg == "--no-json") {
            config.generate_json_report = false;
        } else if (arg == "--no-xml") {
            config.generate_xml_report = false;
        } else if (arg == "--output-dir" && i + 1 < argc) {
            config.output_directory = argv[++i];
        } else if (arg == "--report-prefix" && i + 1 < argc) {
            config.report_prefix = argv[++i];
        } else if (arg == "--quiet" || arg == "-q") {
            config.verbose_output = false;
        } else if (arg == "--no-parallel") {
            config.parallel_execution = false;
        } else if (arg == "--threads" && i + 1 < argc) {
            config.max_threads = std::stoul(argv[++i]);
        } else if (arg == "--timeout" && i + 1 < argc) {
            config.timeout = std::chrono::seconds(std::stoul(argv[++i]));
        }
    }

    return config;
}

// Main function
int main(int argc, char* argv[]) {
    std::cout << "🚀 TurboSnail Comprehensive Test Runner" << std::endl;
    std::cout << "=========================================" << std::endl;

    // Parse command line arguments
    TestRunnerConfig config = parse_arguments(argc, argv);

    if (config.verbose_output) {
        std::cout << "Configuration:" << std::endl;
        std::cout << "  Platform: " << detect_platform_info() << std::endl;
        std::cout << "  Output Directory: " << config.output_directory << std::endl;
        std::cout << "  Parallel Execution: " << (config.parallel_execution ? "Enabled" : "Disabled") << std::endl;
        std::cout << "  Max Threads: " << config.max_threads << std::endl;
        std::cout << "  Timeout: " << config.timeout.count() << " seconds" << std::endl;
        std::cout << std::endl;
    }

    TestExecutionSummary summary;
    summary.start_time = std::chrono::system_clock::now();
    summary.platform_info = detect_platform_info();
    summary.build_info = get_build_info();

    // Execute test suites
    bool all_tests_passed = true;

    if (config.run_comprehensive_tests) {
        all_tests_passed &= execute_comprehensive_tests(summary, config);
    }

    if (config.run_enterprise_tests) {
        all_tests_passed &= execute_enterprise_tests(summary, config);
    }

    if (config.run_quality_assessment) {
        all_tests_passed &= execute_quality_assessment(summary, config);
    }

    if (config.run_performance_benchmarks) {
        all_tests_passed &= execute_performance_benchmarks(summary, config);
    }

    if (config.run_security_audit) {
        all_tests_passed &= execute_security_audit(summary, config);
    }

    // Calculate overall success
    summary.end_time = std::chrono::system_clock::now();
    summary.total_duration = std::chrono::duration_cast<std::chrono::seconds>(summary.end_time - summary.start_time);
    summary.overall_success = all_tests_passed && summary.critical_issues.empty();

    // Generate recommendations
    if (!summary.overall_success) {
        summary.recommendations.push_back("Address all test failures before proceeding with release");
    }

    if (summary.quality_critical_issues > 0) {
        summary.recommendations.push_back("Resolve all critical quality issues");
    }

    if (summary.security_critical_findings > 0) {
        summary.recommendations.push_back("Address all critical security findings");
    }

    if (summary.performance_regressions > 0) {
        summary.recommendations.push_back("Investigate and fix performance regressions");
    }

    // Generate reports
    bool reports_generated = generate_reports(summary, config);

    // Print final summary
    std::cout << "\n" << std::string(50, '=') << std::endl;
    std::cout << "🏁 EXECUTION SUMMARY" << std::endl;
    std::cout << std::string(50, '=') << std::endl;
    std::cout << "Total Duration: " << summary.total_duration.count() << " seconds" << std::endl;
    std::cout << "Overall Status: " << (summary.overall_success ? "✅ SUCCESS" : "❌ FAILED") << std::endl;
    std::cout << "Critical Issues: " << summary.critical_issues.size() << std::endl;
    std::cout << "Reports Generated: " << (reports_generated ? "✅ YES" : "❌ NO") << std::endl;

    if (!summary.overall_success) {
        std::cout << "\n⚠️  ACTION REQUIRED: Fix the issues listed above before proceeding" << std::endl;
        return 1;
    }

    std::cout << "\n🎉 All tests passed! TurboSnail is ready for production deployment." << std::endl;
    return 0;
}