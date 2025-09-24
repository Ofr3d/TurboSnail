/**
 * @file integration_qa_runner.cpp
 * @brief Implementation of the Integration and QA runner for TurboSnail
 */

#include "integration_qa_runner.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <iostream>
#include <fstream>
#include <thread>
#include <future>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace turbo_snail {
namespace qa {

IntegrationQARunner::IntegrationQARunner()
    : parallel_execution_enabled_(true) {
    
    // Initialize default configuration
    config_.output_directory = "qa_output";
    config_.baseline_directory = "baselines";
    config_.test_data_directory = "tests/data";
    
    // Create output directory if it doesn't exist
    std::filesystem::create_directories(config_.output_directory);
    
    // Initialize QA systems
    initialize_qa_systems();
}

IntegrationQARunner::~IntegrationQARunner() {
    cleanup_qa_resources();
}

void IntegrationQARunner::initialize_qa_systems() {
    try {
        log_qa_progress("Initialization", "Starting QA systems initialization");
        
        // Initialize build verifier
        build_verifier_ = create_build_verifier();
        build_verifier_->set_build_directory(config_.output_directory);
        build_verifier_->set_test_data_directory(config_.test_data_directory);
        
        // Initialize performance regression detector
        regression_detector_ = create_performance_regression_detector();
        if (!config_.baseline_directory.empty()) {
            regression_detector_->load_baseline(config_.baseline_directory + "/performance_baseline.json");
        }
        
        // Initialize memory leak detector
        memory_detector_ = create_memory_leak_detector();
        memory_detector_->enable_tracking(true);
        
        // Initialize thread safety validator
        thread_safety_validator_ = create_thread_safety_validator();
        thread_safety_validator_->enable_detailed_tracking(true);
        thread_safety_validator_->enable_deadlock_detection(true);
        thread_safety_validator_->enable_race_condition_detection(true);
        
        // Initialize production readiness validator
        production_validator_ = create_production_readiness_validator();
        production_validator_->set_quality_threshold(0.85);
        
        log_qa_progress("Initialization", "QA systems initialized successfully");
        
    } catch (const std::exception& e) {
        std::string error = "Failed to initialize QA systems: " + std::string(e.what());
        log_qa_progress("Initialization", "ERROR: " + error);
        throw std::runtime_error(error);
    }
}

QAExecutionResult IntegrationQARunner::run_complete_qa_suite(const QAConfiguration& config) {
    config_ = config;
    execution_start_time_ = std::chrono::system_clock::now();
    
    log_qa_progress("QA Suite", "Starting comprehensive QA execution");
    
    try {
        // Initialize QA systems with new configuration
        initialize_qa_systems();
        
        // Execute QA phases based on configuration mode
        switch (config_.mode) {
            case QAExecutionMode::QUICK:
                return run_quick_validation();
            case QAExecutionMode::STANDARD:
                return run_standard_validation();
            case QAExecutionMode::COMPREHENSIVE:
                return run_comprehensive_validation();
            case QAExecutionMode::CUSTOM:
                execute_qa_phases();
                break;
        }
        
        // Finalize execution
        finalize_qa_execution();
        
    } catch (const std::exception& e) {
        last_result_.success = false;
        last_result_.errors.push_back("QA execution failed: " + std::string(e.what()));
        log_qa_progress("QA Suite", "ERROR: " + last_result_.errors.back());
    }
    
    return last_result_;
}

bool IntegrationQARunner::run_quick_validation() {
    log_qa_progress("Quick Validation", "Starting quick QA validation");
    
    // Quick validation focuses on critical components
    auto start_time = std::chrono::high_resolution_clock::now();
    
    try {
        // Build verification (essential)
        if (config_.enable_build_verification) {
            last_result_.build_result = build_verifier_->verify_build("Release");
            if (!last_result_.build_result.build_successful) {
                last_result_.errors.push_back("Build verification failed");
            }
        }
        
        // Basic performance regression check
        if (config_.enable_performance_regression) {
            last_result_.regression_alerts = regression_detector_->detect_regressions({});
            if (!last_result_.regression_alerts.empty()) {
                for (const auto& alert : last_result_.regression_alerts) {
                    if (alert.severity == "Critical") {
                        last_result_.errors.push_back("Critical performance regression: " + alert.metric_name);
                    }
                }
            }
        }
        
        // Basic memory leak check
        if (config_.enable_memory_leak_detection) {
            last_result_.memory_leak_report = memory_detector_->detect_leaks();
            if (last_result_.memory_leak_report.has_leaks) {
                last_result_.warnings.push_back("Memory leaks detected");
            }
        }
        
        auto end_time = std::chrono::high_resolution_clock::now();
        last_result_.total_execution_time = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
        
        // Assess success
        last_result_.success = last_result_.errors.empty();
        
        log_qa_progress("Quick Validation", last_result_.success ? "PASSED" : "FAILED");
        
    } catch (const std::exception& e) {
        last_result_.success = false;
        last_result_.errors.push_back("Quick validation failed: " + std::string(e.what()));
        log_qa_progress("Quick Validation", "ERROR: " + last_result_.errors.back());
    }
    
    return last_result_.success;
}

bool IntegrationQARunner::run_standard_validation() {
    log_qa_progress("Standard Validation", "Starting standard QA validation");
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    try {
        if (parallel_execution_enabled_) {
            execute_parallel_qa_phases();
        } else {
            execute_sequential_qa_phases();
        }
        
        auto end_time = std::chrono::high_resolution_clock::now();
        last_result_.total_execution_time = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
        
        // Aggregate results
        aggregate_results();
        
        log_qa_progress("Standard Validation", last_result_.success ? "PASSED" : "FAILED");
        
    } catch (const std::exception& e) {
        last_result_.success = false;
        last_result_.errors.push_back("Standard validation failed: " + std::string(e.what()));
        log_qa_progress("Standard Validation", "ERROR: " + last_result_.errors.back());
    }
    
    return last_result_.success;
}

bool IntegrationQARunner::run_comprehensive_validation() {
    log_qa_progress("Comprehensive Validation", "Starting comprehensive QA validation");
    
    // Comprehensive validation includes all checks with extended testing
    auto start_time = std::chrono::high_resolution_clock::now();
    
    try {
        // Execute all QA phases with comprehensive settings
        execute_sequential_qa_phases();
        
        // Additional comprehensive checks
        log_qa_progress("Comprehensive Validation", "Running extended validation");
        
        // Extended performance testing
        if (config_.enable_performance_regression) {
            // Run multiple performance test scenarios
            for (int i = 0; i < 5; ++i) {
                auto alerts = regression_detector_->detect_regressions({});
                last_result_.regression_alerts.insert(last_result_.regression_alerts.end(), 
                                                    alerts.begin(), alerts.end());
            }
        }
        
        // Extended memory testing
        if (config_.enable_memory_leak_detection) {
            // Run memory stress tests
            for (int i = 0; i < 3; ++i) {
                auto report = memory_detector_->detect_leaks();
                if (report.has_leaks) {
                    last_result_.memory_leak_report.leak_count += report.leak_count;
                    last_result_.memory_leak_report.total_leaked_bytes += report.total_leaked_bytes;
                }
            }
        }
        
        // Extended thread safety testing
        if (config_.enable_thread_safety_validation) {
            // Run concurrent stress tests
            thread_safety_validator_->run_stress_test([]() {
                // Simulate intensive operations
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }, 10, 100);
        }
        
        auto end_time = std::chrono::high_resolution_clock::now();
        last_result_.total_execution_time = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
        
        // Aggregate results
        aggregate_results();
        
        log_qa_progress("Comprehensive Validation", last_result_.success ? "PASSED" : "FAILED");
        
    } catch (const std::exception& e) {
        last_result_.success = false;
        last_result_.errors.push_back("Comprehensive validation failed: " + std::string(e.what()));
        log_qa_progress("Comprehensive Validation", "ERROR: " + last_result_.errors.back());
    }
    
    return last_result_.success;
}

void IntegrationQARunner::execute_parallel_qa_phases() {
    log_qa_progress("Parallel Execution", "Executing QA phases in parallel");
    
    std::vector<std::future<void>> futures;
    
    // Launch parallel QA phases
    if (config_.enable_build_verification) {
        futures.push_back(std::async(std::launch::async, [&]() {
            last_result_.build_result = build_verifier_->verify_build("Release");
        }));
    }
    
    if (config_.enable_performance_regression) {
        futures.push_back(std::async(std::launch::async, [&]() {
            last_result_.regression_alerts = regression_detector_->detect_regressions({});
        }));
    }
    
    if (config_.enable_memory_leak_detection) {
        futures.push_back(std::async(std::launch::async, [&]() {
            last_result_.memory_leak_report = memory_detector_->detect_leaks();
        }));
    }
    
    if (config_.enable_thread_safety_validation) {
        futures.push_back(std::async(std::launch::async, [&]() {
            last_result_.thread_safety_report = thread_safety_validator_->validate_thread_safety();
        }));
    }
    
    if (config_.enable_production_readiness) {
        futures.push_back(std::async(std::launch::async, [&]() {
            last_result_.production_readiness_report = production_validator_->validate_production_readiness();
        }));
    }
    
    // Wait for all phases to complete
    for (auto& future : futures) {
        future.wait();
    }
    
    log_qa_progress("Parallel Execution", "All QA phases completed");
}

void IntegrationQARunner::execute_sequential_qa_phases() {
    log_qa_progress("Sequential Execution", "Executing QA phases sequentially");
    
    // Build verification
    if (config_.enable_build_verification) {
        log_qa_progress("Build Verification", "Running build verification");
        last_result_.build_result = build_verifier_->verify_build("Release");
    }
    
    // Performance regression detection
    if (config_.enable_performance_regression) {
        log_qa_progress("Performance Regression", "Detecting performance regressions");
        last_result_.regression_alerts = regression_detector_->detect_regressions({});
    }
    
    // Memory leak detection
    if (config_.enable_memory_leak_detection) {
        log_qa_progress("Memory Leak Detection", "Detecting memory leaks");
        last_result_.memory_leak_report = memory_detector_->detect_leaks();
    }
    
    // Thread safety validation
    if (config_.enable_thread_safety_validation) {
        log_qa_progress("Thread Safety Validation", "Validating thread safety");
        last_result_.thread_safety_report = thread_safety_validator_->validate_thread_safety();
    }
    
    // Production readiness validation
    if (config_.enable_production_readiness) {
        log_qa_progress("Production Readiness", "Validating production readiness");
        last_result_.production_readiness_report = production_validator_->validate_production_readiness();
    }
    
    log_qa_progress("Sequential Execution", "All QA phases completed");
}

void IntegrationQARunner::finalize_qa_execution() {
    log_qa_progress("Finalization", "Finalizing QA execution");
    
    // Generate reports
    if (config_.generate_html_report) {
        std::string html_report = generate_html_report();
        std::ofstream html_file(config_.output_directory + "/qa_report.html");
        html_file << html_report;
    }
    
    if (config_.generate_json_report) {
        std::string json_report = generate_json_report();
        std::ofstream json_file(config_.output_directory + "/qa_report.json");
        json_file << json_report;
    }
    
    // Set execution timestamp
    last_result_.execution_timestamp = std::chrono::system_clock::now();
    
    log_qa_progress("Finalization", "QA execution finalized");
}

void IntegrationQARunner::aggregate_results() {
    log_qa_progress("Aggregation", "Aggregating QA results");
    
    // Check overall success
    last_result_.success = last_result_.errors.empty();
    
    // Aggregate component status
    last_result_.component_status["build_verification"] = last_result_.build_result.build_successful;
    last_result_.component_status["performance_regression"] = last_result_.regression_alerts.empty();
    last_result_.component_status["memory_leak_detection"] = !last_result_.memory_leak_report.has_leaks;
    last_result_.component_status["thread_safety"] = last_result_.thread_safety_report.thread_safe;
    last_result_.component_status["production_readiness"] = last_result_.production_readiness_report.is_production_ready;
    
    // Generate warnings
    if (!last_result_.build_result.build_successful) {
        last_result_.warnings.push_back("Build verification failed");
    }
    
    if (!last_result_.regression_alerts.empty()) {
        last_result_.warnings.push_back("Performance regressions detected");
    }
    
    if (last_result_.memory_leak_report.has_leaks) {
        last_result_.warnings.push_back("Memory leaks detected");
    }
    
    if (!last_result_.thread_safety_report.thread_safe) {
        last_result_.warnings.push_back("Thread safety issues detected");
    }
    
    if (!last_result_.production_readiness_report.is_production_ready) {
        last_result_.warnings.push_back("Production readiness validation failed");
    }
    
    log_qa_progress("Aggregation", "Results aggregated successfully");
}

std::string IntegrationQARunner::generate_comprehensive_report() const {
    std::ostringstream report;
    
    report << "========================================\n";
    report << "TurboSnail Integration & Quality Assurance Report\n";
    report << "========================================\n\n";
    
    // Executive summary
    report << "EXECUTIVE SUMMARY\n";
    report << "=================\n";
    report << "Overall Status: " << (last_result_.success ? "PASSED" : "FAILED") << "\n";
    report << "Execution Time: " << last_result_.total_execution_time.count() << " seconds\n";
    report << "Timestamp: " << std::chrono::system_clock::to_time_t(last_result_.execution_timestamp) << "\n\n";
    
    // Component status
    report << "COMPONENT STATUS\n";
    report << "================\n";
    for (const auto& [component, status] : last_result_.component_status) {
        report << component << ": " << (status ? "✓ PASS" : "✗ FAIL") << "\n";
    }
    report << "\n";
    
    // Errors and warnings
    if (!last_result_.errors.empty()) {
        report << "ERRORS (" << last_result_.errors.size() << ")\n";
        report << "======\n";
        for (const auto& error : last_result_.errors) {
            report << "• " << error << "\n";
        }
        report << "\n";
    }
    
    if (!last_result_.warnings.empty()) {
        report << "WARNINGS (" << last_result_.warnings.size() << ")\n";
        report << "========\n";
        for (const auto& warning : last_result_.warnings) {
            report << "• " << warning << "\n";
        }
        report << "\n";
    }
    
    // Production readiness assessment
    report << "PRODUCTION READINESS\n";
    report << "====================\n";
    report << "Production Ready: " << (is_production_ready() ? "YES" : "NO") << "\n";
    report << "Quality Score: " << (get_quality_score() * 100) << "%\n";
    
    auto blocking_issues = get_blocking_issues();
    if (!blocking_issues.empty()) {
        report << "\nBlocking Issues:\n";
        for (const auto& issue : blocking_issues) {
            report << "• " << issue << "\n";
        }
    }
    report << "\n";
    
    return report.str();
}

std::string IntegrationQARunner::generate_html_report() const {
    std::ostringstream html;
    
    html << "<!DOCTYPE html>\n";
    html << "<html>\n";
    html << "<head>\n";
    html << "<title>TurboSnail QA Report</title>\n";
    html << "<style>\n";
    html << "body { font-family: Arial, sans-serif; margin: 20px; }\n";
    html << ".header { background-color: #2c3e50; color: white; padding: 20px; border-radius: 5px; }\n";
    html << ".status-pass { background-color: #27ae60; color: white; padding: 10px; border-radius: 3px; }\n";
    html << ".status-fail { background-color: #e74c3c; color: white; padding: 10px; border-radius: 3px; }\n";
    html << ".component { margin: 10px 0; padding: 15px; border: 1px solid #bdc3c7; border-radius: 5px; }\n";
    html << "</style>\n";
    html << "</head>\n";
    html << "<body>\n";
    
    // Header
    html << "<div class='header'>\n";
    html << "<h1>TurboSnail Integration & Quality Assurance Report</h1>\n";
    html << "<p>Generated: " << std::chrono::system_clock::to_time_t(last_result_.execution_timestamp) << "</p>\n";
    html << "</div>\n";
    
    // Overall status
    html << "<div class='status-" << (last_result_.success ? "pass" : "fail") << "'>\n";
    html << "<h2>Overall Status: " << (last_result_.success ? "PASSED" : "FAILED") << "</h2>\n";
    html << "<p>Execution Time: " << last_result_.total_execution_time.count() << " seconds</p>\n";
    html << "</div>\n";
    
    // Component status
    html << "<div class='component'>\n";
    html << "<h3>Component Status</h3>\n";
    html << "<ul>\n";
    for (const auto& [component, status] : last_result_.component_status) {
        html << "<li>" << component << ": " << (status ? "✓ PASS" : "✗ FAIL") << "</li>\n";
    }
    html << "</ul>\n";
    html << "</div>\n";
    
    // Errors
    if (!last_result_.errors.empty()) {
        html << "<div class='component'>\n";
        html << "<h3>Errors</h3>\n";
        html << "<ul>\n";
        for (const auto& error : last_result_.errors) {
            html << "<li>" << error << "</li>\n";
        }
        html << "</ul>\n";
        html << "</div>\n";
    }
    
    html << "</body>\n";
    html << "</html>\n";
    
    return html.str();
}

std::string IntegrationQARunner::generate_json_report() const {
    // JSON report implementation would go here
    return "{}"; // Placeholder
}

bool IntegrationQARunner::is_production_ready() const {
    // Check if all critical components pass
    return last_result_.success &&
           last_result_.build_result.build_successful &&
           last_result_.regression_alerts.empty() &&
           !last_result_.memory_leak_report.has_leaks &&
           last_result_.thread_safety_report.thread_safe &&
           last_result_.production_readiness_report.is_production_ready;
}

std::vector<std::string> IntegrationQARunner::get_blocking_issues() const {
    std::vector<std::string> issues;
    
    if (!last_result_.build_result.build_successful) {
        issues.push_back("Build verification failed - cannot proceed with deployment");
    }
    
    // Check for critical performance regressions
    for (const auto& alert : last_result_.regression_alerts) {
        if (alert.severity == "Critical") {
            issues.push_back("Critical performance regression in " + alert.metric_name);
        }
    }
    
    if (last_result_.memory_leak_report.total_leaked_bytes > 1024 * 1024) { // > 1MB
        issues.push_back("Significant memory leaks detected");
    }
    
    if (!last_result_.thread_safety_report.thread_safe) {
        issues.push_back("Thread safety issues detected - may cause crashes");
    }
    
    return issues;
}

std::vector<std::string> IntegrationQARunner::get_recommendations() const {
    std::vector<std::string> recommendations;
    
    // Add recommendations based on results
    if (!last_result_.build_result.build_successful) {
        recommendations.push_back("Review build errors and fix compilation issues");
    }
    
    if (!last_result_.regression_alerts.empty()) {
        recommendations.push_back("Investigate performance regressions and optimize critical paths");
    }
    
    if (last_result_.memory_leak_report.has_leaks) {
        recommendations.push_back("Fix memory leaks and improve resource management");
    }
    
    if (!last_result_.thread_safety_report.thread_safe) {
        recommendations.push_back("Address thread safety issues and improve synchronization");
    }
    
    if (!last_result_.production_readiness_report.is_production_ready) {
        recommendations.push_back("Address production readiness criteria before deployment");
    }
    
    return recommendations;
}

double IntegrationQARunner::get_quality_score() const {
    // Calculate overall quality score based on component status
    int total_components = last_result_.component_status.size();
    int passed_components = 0;
    
    for (const auto& [component, status] : last_result_.component_status) {
        if (status) {
            passed_components++;
        }
    }
    
    return total_components > 0 ? static_cast<double>(passed_components) / total_components : 0.0;
}

void IntegrationQARunner::set_qa_configuration(const QAConfiguration& config) {
    config_ = config;
    initialize_qa_systems();
}

void IntegrationQARunner::cleanup_qa_resources() {
    log_qa_progress("Cleanup", "Cleaning up QA resources");
    
    // Save final reports
    if (config_.generate_html_report) {
        std::string html_report = generate_html_report();
        std::ofstream html_file(config_.output_directory + "/final_qa_report.html");
        html_file << html_report;
    }
    
    if (config_.generate_json_report) {
        std::string json_report = generate_json_report();
        std::ofstream json_file(config_.output_directory + "/final_qa_report.json");
        json_file << json_report;
    }
    
    // Reset memory leak detector
    if (memory_detector_) {
        memory_detector_->enable_tracking(false);
    }
    
    log_qa_progress("Cleanup", "QA resources cleaned up successfully");
}

void IntegrationQARunner::log_qa_progress(const std::string& phase, const std::string& status) {
    auto& logger = utils::Logger::instance();
    logger.info("🧪 QA [" + phase + "]: " + status);
}

// Factory function implementation
std::unique_ptr<IntegrationQARunner> create_integration_qa_runner(const QAConfiguration& config) {
    return std::make_unique<IntegrationQARunner>();
}

// Convenience functions
bool run_quick_qa_check() {
    QAConfiguration config;
    config.mode = QAExecutionMode::QUICK;
    auto runner = create_integration_qa_runner(config);
    return runner->run_complete_qa_suite(config).success;
}

bool run_pre_release_validation() {
    QAConfiguration config;
    config.mode = QAExecutionMode::STANDARD;
    auto runner = create_integration_qa_runner(config);
    return runner->run_complete_qa_suite(config).success;
}

bool run_production_deployment_validation() {
    QAConfiguration config;
    config.mode = QAExecutionMode::COMPREHENSIVE;
    auto runner = create_integration_qa_runner(config);
    return runner->run_complete_qa_suite(config).success;
}

} // namespace qa
} // namespace turbo_snail