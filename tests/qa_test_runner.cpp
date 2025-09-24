/**
 * @file qa_test_runner.cpp
 * @brief Main entry point for comprehensive quality assurance testing
 *
 * This file provides the main entry point for running the comprehensive
 * quality assurance framework. It integrates with existing test systems
 * and provides command-line interface for different testing scenarios.
 */

#include "comprehensive_qa_framework.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

using namespace turbo_snail::qa;

// Command line option structure
struct CommandLineOptions {
    bool run_comprehensive = false;
    bool run_quick_validation = false;
    bool run_release_validation = false;
    bool run_unit_tests_only = false;
    bool run_integration_tests_only = false;
    bool run_performance_tests_only = false;
    bool run_security_tests_only = false;
    bool generate_report_only = false;
    bool start_monitoring = false;
    bool verbose = false;
    std::string output_file = "";
    std::string config_file = "";
    std::string report_format = "html";
};

// Parse command line arguments
CommandLineOptions parse_command_line(int argc, char* argv[]) {
    CommandLineOptions options;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--comprehensive" || arg == "-c") {
            options.run_comprehensive = true;
        } else if (arg == "--quick" || arg == "-q") {
            options.run_quick_validation = true;
        } else if (arg == "--release" || arg == "-r") {
            options.run_release_validation = true;
        } else if (arg == "--unit" || arg == "-u") {
            options.run_unit_tests_only = true;
        } else if (arg == "--integration" || arg == "-i") {
            options.run_integration_tests_only = true;
        } else if (arg == "--performance" || arg == "-p") {
            options.run_performance_tests_only = true;
        } else if (arg == "--security" || arg == "-s") {
            options.run_security_tests_only = true;
        } else if (arg == "--report" || arg == "-R") {
            options.generate_report_only = true;
        } else if (arg == "--monitor" || arg == "-m") {
            options.start_monitoring = true;
        } else if (arg == "--verbose" || arg == "-v") {
            options.verbose = true;
        } else if (arg == "--output" || arg == "-o") {
            if (i + 1 < argc) {
                options.output_file = argv[++i];
            }
        } else if (arg == "--config" || arg == "-f") {
            if (i + 1 < argc) {
                options.config_file = argv[++i];
            }
        } else if (arg == "--format") {
            if (i + 1 < argc) {
                options.report_format = argv[++i];
            }
        } else if (arg == "--help" || arg == "-h") {
            options.verbose = true; // Will trigger help display
        }
    }

    return options;
}

// Display help information
void display_help() {
    std::cout << R"(
TurboSnail Quality Assurance Test Runner

USAGE:
    qa_test_runner [OPTIONS]

OPTIONS:
    -c, --comprehensive     Run comprehensive quality assurance (default)
    -q, --quick            Run quick validation only
    -r, --release          Run full release validation
    -u, --unit             Run unit tests only
    -i, --integration      Run integration tests only
    -p, --performance      Run performance tests only
    -s, --security         Run security tests only
    -R, --report           Generate report only (from last run)
    -m, --monitor          Start continuous monitoring
    -v, --verbose          Enable verbose output
    -o, --output FILE      Save report to specified file
    -f, --config FILE      Use configuration file
    --format FORMAT        Report format (html|json|xml|markdown)
    -h, --help             Display this help message

EXAMPLES:
    qa_test_runner --comprehensive
    qa_test_runner --quick --verbose
    qa_test_runner --release --output release_report.html
    qa_test_runner --unit --security --format json
    qa_test_runner --monitor

QUALITY LEVELS:
    Unit Tests         - Individual component testing
    Integration Tests  - Component interaction testing
    System Tests       - End-to-end workflow testing
    Performance Tests  - Performance and stress testing
    Security Tests     - Vulnerability and security testing

EXIT CODES:
    0  - All tests passed, release ready
    1  - Tests failed but not blocking
    2  - Critical failures, release not ready
    3  - Configuration or execution error

For more information, see: docs/quality_assurance.md
)";
}

// Print banner
void print_banner() {
    std::cout << R"(
╔══════════════════════════════════════════════════════════════╗
║                    T U R B O S N A I L                       ║
║              Comprehensive Quality Assurance Framework        ║
║                                                              ║
║            Production-Grade Testing & Validation             ║
╚══════════════════════════════════════════════════════════════╝
)" << std::endl;
}

// Configure test run based on command line options
ComprehensiveTestConfig configure_test_run(const CommandLineOptions& options) {
    ComprehensiveTestConfig config;

    if (options.run_unit_tests_only) {
        config.run_integration_tests = false;
        config.run_system_tests = false;
        config.run_performance_tests = false;
        config.run_security_tests = false;
        config.run_compliance_tests = false;
        config.run_accessibility_tests = false;
        config.run_user_experience_tests = false;
    } else if (options.run_integration_tests_only) {
        config.run_unit_tests = false;
        config.run_system_tests = false;
        config.run_performance_tests = false;
        config.run_security_tests = false;
        config.run_compliance_tests = false;
        config.run_accessibility_tests = false;
        config.run_user_experience_tests = false;
    } else if (options.run_performance_tests_only) {
        config.run_unit_tests = false;
        config.run_integration_tests = false;
        config.run_system_tests = false;
        config.run_security_tests = false;
        config.run_compliance_tests = false;
        config.run_accessibility_tests = false;
        config.run_user_experience_tests = false;
    } else if (options.run_security_tests_only) {
        config.run_unit_tests = false;
        config.run_integration_tests = false;
        config.run_system_tests = false;
        config.run_performance_tests = false;
        config.run_compliance_tests = false;
        config.run_accessibility_tests = false;
        config.run_user_experience_tests = false;
    } else if (options.run_release_validation) {
        config.run_compliance_tests = true;
        config.run_accessibility_tests = true;
        config.run_user_experience_tests = true;
        config.enforce_quality_gates = true;
        config.global_timeout = std::chrono::seconds(3600);
    } else if (options.run_quick_validation) {
        config.run_integration_tests = false;
        config.run_system_tests = false;
        config.run_performance_tests = false;
        config.run_compliance_tests = false;
        config.run_accessibility_tests = false;
        config.run_user_experience_tests = false;
        config.global_timeout = std::chrono::seconds(300);
    }

    if (options.verbose) {
        config.generate_html_report = true;
        config.generate_json_report = true;
        config.generate_xml_report = true;
        config.generate_coverage_report = true;
    }

    return config;
}

// Save report in specified format
bool save_report(const QAReport& report, const std::string& filename, const std::string& format) {
    std::string full_path = filename;

    // Add extension if not provided
    if (full_path.find('.') == std::string::npos) {
        if (format == "html") {
            full_path += ".html";
        } else if (format == "json") {
            full_path += ".json";
        } else if (format == "xml") {
            full_path += ".xml";
        } else if (format == "markdown" || format == "md") {
            full_path += ".md";
        }
    }

    std::ofstream file(full_path);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for writing: " << full_path << std::endl;
        return false;
    }

    if (format == "html") {
        file << g_qa_orchestrator.generate_html_report(report);
    } else if (format == "json") {
        file << g_qa_orchestrator.generate_json_report(report);
    } else if (format == "xml") {
        // XML generation would need to be implemented
        file << "<!-- XML format not yet implemented -->\n";
        file << g_qa_orchestrator.generate_json_report(report);
    } else if (format == "markdown" || format == "md") {
        file << g_qa_orchestrator.generate_markdown_summary(report);
    } else {
        file << g_qa_orchestrator.generate_html_report(report);
    }

    file.close();
    std::cout << "Report saved to: " << full_path << std::endl;
    return true;
}

// Main execution function
int run_tests(const CommandLineOptions& options) {
    ComprehensiveTestConfig config = configure_test_run(options);
    QAReport report;

    std::cout << "Starting quality assurance assessment...\n\n";

    try {
        if (options.run_quick_validation) {
            std::cout << "Running quick validation...\n";
            report = g_qa_orchestrator.run_comprehensive_qa(config);
        } else if (options.run_release_validation) {
            std::cout << "Running release validation...\n";
            report = g_qa_orchestrator.run_release_validation();
        } else {
            std::cout << "Running comprehensive quality assurance...\n";
            report = g_qa_orchestrator.run_comprehensive_qa(config);
        }

        // Display results summary
        std::cout << "\n" << std::string(60, '=') << "\n";
        std::cout << "QA ASSESSMENT RESULTS\n";
        std::cout << std::string(60, '=') << "\n";
        std::cout << "Total Tests: " << report.total_tests << "\n";
        std::cout << "Passed: " << report.passed_tests << " (" << std::fixed << std::setprecision(1) << report.overall_pass_rate << "%)\n";
        std::cout << "Failed: " << report.failed_tests << "\n";
        std::cout << "Quality Score: " << report.overall_quality_score << "/100\n";
        std::cout << "Release Ready: " << (report.release_ready ? "YES" : "NO") << "\n";
        std::cout << "Execution Time: " << report.total_execution_time.count() << "s\n";

        if (!report.critical_issues.empty()) {
            std::cout << "\nCritical Issues (" << report.critical_issues.size() << "):\n";
            for (const auto& issue : report.critical_issues) {
                std::cout << "  - " << issue << "\n";
            }
        }

        if (!report.recommendations.empty()) {
            std::cout << "\nRecommendations:\n";
            for (const auto& rec : report.recommendations) {
                std::cout << "  - " << rec << "\n";
            }
        }

        // Save report if requested
        if (!options.output_file.empty()) {
            save_report(report, options.output_file, options.report_format);
        }

        // Return appropriate exit code
        if (report.release_ready) {
            std::cout << "\n✅ RELEASE READY - All critical tests passed\n";
            return 0;
        } else if (report.overall_pass_rate >= 80.0) {
            std::cout << "\n⚠️  TESTS FAILED - Release not ready but non-critical issues found\n";
            return 1;
        } else {
            std::cout << "\n❌ CRITICAL FAILURES - Release blocked\n";
            return 2;
        }

    } catch (const std::exception& e) {
        std::cerr << "Error during test execution: " << e.what() << std::endl;
        return 3;
    }
}

// Monitoring mode
int run_monitoring_mode() {
    std::cout << "Starting continuous quality monitoring...\n";
    std::cout << "Press Ctrl+C to stop monitoring\n\n";

    if (!g_qa_orchestrator.start_continuous_monitoring(std::chrono::seconds(300))) {
        std::cerr << "Error: Failed to start monitoring\n";
        return 3;
    }

    // Keep the program running
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return 0; // This line won't be reached due to infinite loop
}

int main(int argc, char* argv[]) {
    CommandLineOptions options = parse_command_line(argc, argv);

    // Handle help
    if (options.verbose && argc == 2) {
        print_banner();
        display_help();
        return 0;
    }

    print_banner();

    // Handle monitoring mode
    if (options.start_monitoring) {
        return run_monitoring_mode();
    }

    // Handle report generation only
    if (options.generate_report_only) {
        std::string summary = g_qa_orchestrator.generate_summary_report();
        if (!options.output_file.empty()) {
            std::ofstream file(options.output_file);
            if (file.is_open()) {
                file << summary;
                file.close();
                std::cout << "Report generated: " << options.output_file << std::endl;
                return 0;
            } else {
                std::cerr << "Error: Could not write to file: " << options.output_file << std::endl;
                return 3;
            }
        } else {
            std::cout << summary << std::endl;
            return 0;
        }
    }

    // If no specific option is chosen, run comprehensive
    if (!options.run_comprehensive && !options.run_quick_validation &&
        !options.run_release_validation && !options.run_unit_tests_only &&
        !options.run_integration_tests_only && !options.run_performance_tests_only &&
        !options.run_security_tests_only) {
        options.run_comprehensive = true;
    }

    return run_tests(options);
}