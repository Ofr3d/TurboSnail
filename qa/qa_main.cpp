/**
 * @file qa_main.cpp
 * @brief Main entry point for TurboSnail Quality Assurance Framework
 */

#include "comprehensive_qa_framework.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>

using namespace turbo_snail::qa;

void print_header() {
    std::cout << R"(
╔══════════════════════════════════════════════════════════════╗
║              TURBOSNAIL QUALITY ASSURANCE FRAMEWORK           ║
║                    Enterprise-Grade Testing System             ║
╚══════════════════════════════════════════════════════════════╝
)" << std::endl;
}

void print_usage() {
    std::cout << R"(
Usage: turbo_snail_qa_framework [OPTIONS]

OPTIONS:
  --help, -h              Show this help message
  --all                   Run comprehensive quality assessment
  --unit-tests           Run unit tests only
  --integration-tests     Run integration tests only
  --performance-tests     Run performance tests only
  --security-tests       Run security tests only
  --memory-tests         Run memory tests only
  --report FILE           Generate report and save to FILE
  --timeout MS           Set test timeout in milliseconds
  --verbose               Enable verbose output
  --continuous           Enable continuous monitoring
  --thresholds FILE       Load custom thresholds from FILE

EXAMPLES:
  turbo_snail_qa_framework --all
  turbo_snail_qa_framework --unit-tests --verbose
  turbo_snail_qa_framework --performance-tests --report perf_report.html
  turbo_snail_qa_framework --all --continuous --timeout 300000
)" << std::endl;
}

void print_quality_assessment(const QualityAssessment& assessment) {
    std::cout << "\n=== QUALITY ASSESSMENT RESULTS ===\n" << std::endl;

    std::cout << "Overall Status: ";
    switch (assessment.overall_status) {
        case QualityGateStatus::PASSED:
            std::cout << "✅ PASSED" << std::endl;
            break;
        case QualityGateStatus::PASSED_WITH_WARNINGS:
            std::cout << "⚠️  PASSED WITH WARNINGS" << std::endl;
            break;
        case QualityGateStatus::FAILED:
            std::cout << "❌ FAILED" << std::endl;
            break;
        case QualityGateStatus::BLOCKED:
            std::cout << "🚫 BLOCKED" << std::endl;
            break;
    }

    std::cout << "Overall Score: " << std::fixed << std::setprecision(1)
              << assessment.overall_score << "/100" << std::endl;

    std::cout << "\nComponent Scores:" << std::endl;
    std::cout << "  Code Quality:     " << std::fixed << std::setprecision(1)
              << assessment.code_quality_score << "/100" << std::endl;
    std::cout << "  Performance:      " << std::fixed << std::setprecision(1)
              << assessment.performance_score << "/100" << std::endl;
    std::cout << "  Reliability:      " << std::fixed << std::setprecision(1)
              << assessment.reliability_score << "/100" << std::endl;
    std::cout << "  Security:         " << std::fixed << std::setprecision(1)
              << assessment.security_score << "/100" << std::endl;

    if (!assessment.passed_criteria.empty()) {
        std::cout << "\n✅ Passed Criteria (" << assessment.passed_criteria.size() << "):" << std::endl;
        for (const auto& criteria : assessment.passed_criteria) {
            std::cout << "  • " << criteria << std::endl;
        }
    }

    if (!assessment.warning_criteria.empty()) {
        std::cout << "\n⚠️  Warning Criteria (" << assessment.warning_criteria.size() << "):" << std::endl;
        for (const auto& criteria : assessment.warning_criteria) {
            std::cout << "  • " << criteria << std::endl;
        }
    }

    if (!assessment.failed_criteria.empty()) {
        std::cout << "\n❌ Failed Criteria (" << assessment.failed_criteria.size() << "):" << std::endl;
        for (const auto& criteria : assessment.failed_criteria) {
            std::cout << "  • " << criteria << std::endl;
        }
    }

    if (!assessment.blocking_issues.empty()) {
        std::cout << "\n🚫 Blocking Issues (" << assessment.blocking_issues.size() << "):" << std::endl;
        for (const auto& issue : assessment.blocking_issues) {
            std::cout << "  • " << issue << std::endl;
        }
    }

    if (!assessment.recommendations.empty()) {
        std::cout << "\n💡 Recommendations:" << std::endl;
        for (const auto& recommendation : assessment.recommendations) {
            std::cout << "  • " << recommendation << std::endl;
        }
    }

    if (!assessment.critical_actions.empty()) {
        std::cout << "\n🚨 Critical Actions Required:" << std::endl;
        for (const auto& action : assessment.critical_actions) {
            std::cout << "  • " << action << std::endl;
        }
    }
}

int main(int argc, char* argv[]) {
    print_header();

    if (argc < 2) {
        print_usage();
        return 1;
    }

    // Parse command line arguments
    std::vector<std::string> args(argv, argv + argc);
    bool run_all = false;
    bool run_unit_tests = false;
    bool run_integration_tests = false;
    bool run_performance_tests = false;
    bool run_security_tests = false;
    bool run_memory_tests = false;
    bool verbose = false;
    bool continuous = false;
    std::string report_file;
    std::string thresholds_file;
    std::chrono::milliseconds timeout(300000);  // 5 minutes default

    for (size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "--help" || args[i] == "-h") {
            print_usage();
            return 0;
        } else if (args[i] == "--all") {
            run_all = true;
        } else if (args[i] == "--unit-tests") {
            run_unit_tests = true;
        } else if (args[i] == "--integration-tests") {
            run_integration_tests = true;
        } else if (args[i] == "--performance-tests") {
            run_performance_tests = true;
        } else if (args[i] == "--security-tests") {
            run_security_tests = true;
        } else if (args[i] == "--memory-tests") {
            run_memory_tests = true;
        } else if (args[i] == "--verbose") {
            verbose = true;
        } else if (args[i] == "--continuous") {
            continuous = true;
        } else if (args[i] == "--report" && i + 1 < args.size()) {
            report_file = args[++i];
        } else if (args[i] == "--timeout" && i + 1 < args.size()) {
            timeout = std::chrono::milliseconds(std::stoi(args[++i]));
        } else if (args[i] == "--thresholds" && i + 1 < args.size()) {
            thresholds_file = args[++i];
        } else {
            std::cerr << "Unknown option: " << args[i] << std::endl;
            print_usage();
            return 1;
        }
    }

    // Default to all tests if no specific test type requested
    if (!run_all && !run_unit_tests && !run_integration_tests &&
        !run_performance_tests && !run_security_tests && !run_memory_tests) {
        run_all = true;
    }

    try {
        // Initialize QA framework
        auto qa_framework = std::make_unique<ComprehensiveQAFramework>();

        if (!qa_framework->initialize()) {
            std::cerr << "❌ Failed to initialize QA framework" << std::endl;
            return 1;
        }

        std::cout << "✅ QA Framework initialized successfully" << std::endl;

        // Load custom thresholds if specified
        if (!thresholds_file.empty()) {
            std::cout << "📋 Loading custom thresholds from: " << thresholds_file << std::endl;
            // TODO: Implement threshold loading
        }

        // Set configuration
        qa_framework->set_test_timeout(timeout);

        if (verbose) {
            std::cout << "🔧 Configuration:" << std::endl;
            std::cout << "  Timeout: " << timeout.count() << "ms" << std::endl;
            std::cout << "  Verbose output: " << (verbose ? "Enabled" : "Disabled") << std::endl;
            std::cout << "  Continuous monitoring: " << (continuous ? "Enabled" : "Disabled") << std::endl;
        }

        QualityAssessment assessment;

        // Run tests based on arguments
        auto start_time = std::chrono::steady_clock::now();

        if (run_all) {
            std::cout << "\n🚀 Running comprehensive quality assessment..." << std::endl;
            assessment = qa_framework->run_comprehensive_assessment();
        } else {
            std::cout << "\n🚀 Running selected tests..." << std::endl;

            bool all_tests_passed = true;

            if (run_unit_tests) {
                std::cout << "  Running unit tests..." << std::endl;
                all_tests_passed &= qa_framework->run_unit_tests();
            }

            if (run_integration_tests) {
                std::cout << "  Running integration tests..." << std::endl;
                all_tests_passed &= qa_framework->run_integration_tests();
            }

            if (run_performance_tests) {
                std::cout << "  Running performance tests..." << std::endl;
                all_tests_passed &= qa_framework->run_performance_tests();
            }

            if (run_security_tests) {
                std::cout << "  Running security tests..." << std::endl;
                all_tests_passed &= qa_framework->run_security_tests();
            }

            if (run_memory_tests) {
                std::cout << "  Running memory tests..." << std::endl;
                all_tests_passed &= qa_framework->run_memory_tests();
            }

            // Get current metrics for assessment
            assessment = qa_framework->evaluate_quality_gates();
        }

        auto end_time = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);

        std::cout << "\n⏱️  Total execution time: " << duration.count() << " seconds" << std::endl;

        // Print results
        print_quality_assessment(assessment);

        // Generate report if requested
        if (!report_file.empty()) {
            std::cout << "\n📄 Generating report: " << report_file << std::endl;
            std::string report = qa_framework->generate_quality_report();

            std::ofstream report_stream(report_file);
            if (report_stream.is_open()) {
                report_stream << report;
                report_stream.close();
                std::cout << "✅ Report saved successfully" << std::endl;
            } else {
                std::cerr << "❌ Failed to save report" << std::endl;
            }
        }

        // Start continuous monitoring if requested
        if (continuous) {
            std::cout << "\n🔄 Starting continuous monitoring..." << std::endl;
            qa_framework->start_continuous_monitoring();
            std::cout << "✅ Continuous monitoring started. Press Ctrl+C to stop." << std::endl;

            // Keep running until interrupted
            while (true) {
                std::this_thread::sleep_for(std::chrono::seconds(30));
                auto metrics = qa_framework->get_current_metrics();
                std::cout << "📊 Current quality score: " << metrics.overall_quality_score << "/100" << std::endl;
            }
        }

        // Return appropriate exit code
        switch (assessment.overall_status) {
            case QualityGateStatus::PASSED:
            case QualityGateStatus::PASSED_WITH_WARNINGS:
                return 0;
            case QualityGateStatus::FAILED:
                return 1;
            case QualityGateStatus::BLOCKED:
                return 2;
        }

    } catch (const std::exception& e) {
        std::cerr << "❌ Exception occurred: " << e.what() << std::endl;
        return 3;
    } catch (...) {
        std::cerr << "❌ Unknown exception occurred" << std::endl;
        return 4;
    }

    return 0;
}