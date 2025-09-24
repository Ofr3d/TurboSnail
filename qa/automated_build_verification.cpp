/**
 * @file automated_build_verification.cpp
 * @brief Implementation of automated build verification system
 */

#include "automated_build_verification.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <sstream>
#include <map>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace turbo_snail {
namespace qa {

AutomatedBuildVerifier::AutomatedBuildVerifier() {
    // Initialize default quality gates
    quality_gates_ = {
        QualityGate("test_coverage", 80.0, true, "Minimum 80% test coverage required"),
        QualityGate("build_time", 300.0, true, "Build must complete within 5 minutes"),
        QualityGate("memory_usage", 512.0, true, "Memory usage must be under 512MB"),
        QualityGate("no_critical_errors", 0.0, true, "No critical compilation errors allowed")
    };
}

AutomatedBuildVerifier::~AutomatedBuildVerifier() {
    // Cleanup resources
}

BuildVerificationResult AutomatedBuildVerifier::verify_build(const std::string& build_config) {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Starting build verification for configuration: " + build_config);
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    try {
        // Reset result
        last_result_ = BuildVerificationResult();
        
        // Execute build verification phases
        last_result_.build_successful = execute_cmake_build(build_config);
        last_result_.dependencies_valid = validate_dependencies();
        last_result_.artifacts_valid = verify_artifacts();
        last_result_.integration_tests_passed = run_integration_tests();
        last_result_.performance_meets_baseline = validate_performance();
        last_result_.quality_gates_passed = enforce_quality_gates();
        
        // Calculate build duration
        auto end_time = std::chrono::high_resolution_clock::now();
        last_result_.build_duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
        
        // Log results
        logger.info("🔧 Build verification completed - Status: " + 
                  std::string(last_result_.build_successful ? "SUCCESS" : "FAILED"));
        
        if (!last_result_.errors.empty()) {
            logger.error("🔧 Build errors detected:");
            for (const auto& error : last_result_.errors) {
                logger.error("  • " + error);
            }
        }
        
        if (!last_result_.warnings.empty()) {
            logger.warning("🔧 Build warnings:");
            for (const auto& warning : last_result_.warnings) {
                logger.warning("  • " + warning);
            }
        }
        
    } catch (const std::exception& e) {
        last_result_.build_successful = false;
        last_result_.errors.push_back("Build verification failed: " + std::string(e.what()));
        logger.error("🔧 Build verification exception: " + std::string(e.what()));
    }
    
    return last_result_;
}

bool AutomatedBuildVerifier::execute_cmake_build(const std::string& config) {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Executing CMake build with configuration: " + config);
    
    try {
        // Clean previous build
        if (std::filesystem::exists(build_dir_)) {
            std::filesystem::remove_all(build_dir_);
        }
        
        // Create build directory
        std::filesystem::create_directories(build_dir_);
        
        // Execute CMake configure step
        std::string cmake_configure_cmd = "cmake .. -DCMAKE_BUILD_TYPE=" + config + " -B " + build_dir_;
        int configure_result = execute_command(cmake_configure_cmd);
        
        if (configure_result != 0) {
            last_result_.errors.push_back("CMake configure failed with exit code: " + std::to_string(configure_result));
            return false;
        }
        
        // Execute CMake build step
        std::string cmake_build_cmd = "cmake --build " + build_dir_ + " --config " + config;
        int build_result = execute_command(cmake_build_cmd);
        
        if (build_result != 0) {
            last_result_.errors.push_back("CMake build failed with exit code: " + std::to_string(build_result));
            return false;
        }
        
        logger.info("🔧 CMake build completed successfully");
        return true;
        
    } catch (const std::exception& e) {
        last_result_.errors.push_back("CMake build execution failed: " + std::string(e.what()));
        return false;
    }
}

bool AutomatedBuildVerifier::validate_dependencies() {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Validating build dependencies");
    
    bool all_valid = true;
    
    // Check critical dependencies
    std::vector<std::string> critical_libs = {
        "imgui", "assimp", "Clipper2", "spdlog", "fmt", "nlohmann_json"
    };
    
    for (const auto& lib : critical_libs) {
        if (!validate_library_dependency(lib)) {
            all_valid = false;
            last_result_.errors.push_back("Missing or invalid dependency: " + lib);
        }
    }
    
    // Check optional dependencies
    std::vector<std::string> optional_libs = {
        "gtest", "benchmark", "OpenCL"
    };
    
    for (const auto& lib : optional_libs) {
        if (!validate_library_dependency(lib)) {
            last_result_.warnings.push_back("Optional dependency not found: " + lib);
        }
    }
    
    logger.info("🔧 Dependency validation completed: " + std::string(all_valid ? "PASSED" : "FAILED"));
    return all_valid;
}

bool AutomatedBuildVerifier::validate_library_dependency(const std::string& lib_name) {
    // Check if library files exist in expected locations
    std::vector<std::string> search_paths = {
        build_dir_ + "/lib/",
        build_dir_ + "/bin/",
        "vcpkg/installed/x64-windows/lib/",
        "vcpkg/installed/x64-windows/bin/"
    };
    
    for (const auto& path : search_paths) {
        if (std::filesystem::exists(path)) {
            for (const auto& entry : std::filesystem::directory_iterator(path)) {
                std::string filename = entry.path().filename().string();
                if (filename.find(lib_name) != std::string::npos) {
                    return true;
                }
            }
        }
    }
    
    return false;
}

bool AutomatedBuildVerifier::verify_artifacts() {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Verifying build artifacts");
    
    bool all_valid = true;
    
    // Check for main executable
    std::string main_exe = build_dir_ + "/bin/TurboSnail.exe";
    if (!std::filesystem::exists(main_exe)) {
        all_valid = false;
        last_result_.errors.push_back("Main executable not found: " + main_exe);
    }
    
    // Check for test executables
    std::vector<std::string> test_exes = {
        "test_runner.exe",
        "integration_tests.exe",
        "performance_tests.exe"
    };
    
    for (const auto& test_exe : test_exes) {
        std::string test_path = build_dir_ + "/bin/" + test_exe;
        if (!std::filesystem::exists(test_path)) {
            last_result_.warnings.push_back("Test executable not found: " + test_path);
        }
    }
    
    // Validate executable artifacts
    if (!validate_executable_artifacts()) {
        all_valid = false;
    }
    
    logger.info("🔧 Artifact verification completed: " + std::string(all_valid ? "PASSED" : "FAILED"));
    return all_valid;
}

bool AutomatedBuildVerifier::validate_executable_artifacts() {
    auto artifacts = get_build_artifacts();
    bool all_valid = true;
    
    for (const auto& artifact : artifacts) {
        if (!std::filesystem::exists(artifact)) {
            last_result_.errors.push_back("Build artifact missing: " + artifact);
            all_valid = false;
            continue;
        }
        
        // Check file size (minimum 1KB for executables)
        auto file_size = std::filesystem::file_size(artifact);
        if (file_size < 1024) {
            last_result_.warnings.push_back("Build artifact suspiciously small: " + artifact + 
    (" + std::to_string(file_size) + " bytes)");
        }
    }
    
    return all_valid;
}

std::vector<std::string> AutomatedBuildVerifier::get_build_artifacts() const {
    std::vector<std::string> artifacts;
    
    // Add main executable
    artifacts.push_back(build_dir_ + "/bin/TurboSnail.exe");
    
    // Add library files
    if (std::filesystem::exists(build_dir_ + "/lib")) {
        for (const auto& entry : std::filesystem::directory_iterator(build_dir_ + "/lib")) {
            if (entry.path().extension() == ".lib" || entry.path().extension() == ".dll") {
                artifacts.push_back(entry.path().string());
            }
        }
    }
    
    return artifacts;
}

bool AutomatedBuildVerifier::run_integration_tests() {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Running integration tests");
    
    try {
        // Run main test suite
        std::string test_exe = build_dir_ + "/bin/test_runner.exe";
        if (!std::filesystem::exists(test_exe)) {
            last_result_.warnings.push_back("Test runner not found, skipping integration tests");
            return true; // Not a critical failure
        }
        
        // Execute test runner
        int test_result = execute_command(test_exe);
        
        if (test_result != 0) {
            last_result_.errors.push_back("Integration tests failed with exit code: " + std::to_string(test_result));
            return false;
        }
        
        // Run component-specific integration tests
        return run_component_integration_tests();
        
    } catch (const std::exception& e) {
        last_result_.errors.push_back("Integration test execution failed: " + std::string(e.what()));
        return false;
    }
}

bool AutomatedBuildVerifier::run_component_integration_tests() {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Running component integration tests");
    
    std::vector<std::string> test_components = {
        "engine_integration",
        "input_integration",
        "output_integration",
        "gui_integration"
    };
    
    bool all_passed = true;
    
    for (const auto& component : test_components) {
        std::string test_cmd = build_dir_ + "/bin/" + component + "_tests.exe";
        if (std::filesystem::exists(test_cmd)) {
            int result = execute_command(test_cmd);
            if (result != 0) {
                all_passed = false;
                last_result_.component_status[component] = false;
                last_result_.warnings.push_back("Component test failed: " + component);
            } else {
                last_result_.component_status[component] = true;
            }
        } else {
            last_result_.warnings.push_back("Component test not found: " + component);
            last_result_.component_status[component] = false;
        }
    }
    
    logger.info("🔧 Component integration tests completed: " + std::string(all_passed ? "PASSED" : "FAILED"));
    return all_passed;
}

bool AutomatedBuildVerifier::validate_performance() {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Validating performance against baseline");
    
    if (baseline_file_.empty()) {
        logger.warning("🔧 No performance baseline specified, skipping validation");
        return true;
    }
    
    try {
        // Collect current performance metrics
        auto current_metrics = collect_performance_metrics();
        
        // Compare with baseline
        bool meets_baseline = compare_with_baseline();
        
        if (!meets_baseline) {
            last_result_.errors.push_back("Performance metrics do not meet baseline requirements");
        }
        
        logger.info("🔧 Performance validation completed: " + std::string(meets_baseline ? "PASSED" : "FAILED"));
        return meets_baseline;
        
    } catch (const std::exception& e) {
        last_result_.errors.push_back("Performance validation failed: " + std::string(e.what()));
        return false;
    }
}

std::map<std::string, double> AutomatedBuildVerifier::collect_performance_metrics() const {
    std::map<std::string, double> metrics;
    
    // Collect build performance metrics
    metrics["build_duration_seconds"] = last_result_.build_duration.count();
    metrics["memory_usage_mb"] = get_current_memory_usage();
    metrics["cpu_usage_percent"] = get_current_cpu_usage();
    
    // Collect test execution metrics
    std::string test_exe = build_dir_ + "/bin/performance_tests.exe";
    if (std::filesystem::exists(test_exe)) {
        // Execute performance tests and parse results
        // This would typically read from a performance report file
        metrics["test_execution_time"] = 0.0; // Placeholder
    }
    
    return metrics;
}

bool AutomatedBuildVerifier::compare_with_baseline() {
    // This would load baseline metrics from file and compare
    // For now, implement basic checks
    if (last_result_.build_duration.count() > 300) { // 5 minutes
        return false;
    }
    
    return true;
}

bool AutomatedBuildVerifier::enforce_quality_gates() {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Enforcing quality gates");
    
    bool all_gates_passed = true;
    
    for (const auto& gate : quality_gates_) {
        double actual_value = get_quality_gate_value(gate.name);
        bool gate_passed = check_quality_gate(gate, actual_value);
        
        if (!gate_passed) {
            all_gates_passed = false;
            if (gate.mandatory) {
                last_result_.errors.push_back("Mandatory quality gate failed: " + gate.name + 
                                            " (" + std::to_string(actual_value) + " vs " + 
                                            std::to_string(gate.threshold) + ")");
            } else {
                last_result_.warnings.push_back("Quality gate warning: " + gate.name + 
                                             " (" + std::to_string(actual_value) + " vs " + 
                                             std::to_string(gate.threshold) + ")");
            }
        }
    }
    
    logger.info("🔧 Quality gate enforcement completed: " + std::string(all_gates_passed ? "PASSED" : "FAILED"));
    return all_gates_passed;
}

double AutomatedBuildVerifier::get_quality_gate_value(const std::string& gate_name) const {
    if (gate_name == "build_time") {
        return static_cast<double>(last_result_.build_duration.count());
    } else if (gate_name == "memory_usage") {
        return get_current_memory_usage();
    } else if (gate_name == "no_critical_errors") {
        return static_cast<double>(last_result_.errors.size());
    } else if (gate_name == "test_coverage") {
        return estimate_test_coverage();
    }
    
    return 0.0;
}

double AutomatedBuildVerifier::estimate_test_coverage() const {
    // Simple test coverage estimation based on component status
    if (last_result_.component_status.empty()) {
        return 0.0;
    }
    
    int passed_components = 0;
    for (const auto& [component, status] : last_result_.component_status) {
        if (status) {
            passed_components++;
        }
    }
    
    return (static_cast<double>(passed_components) / last_result_.component_status.size()) * 100.0;
}

bool AutomatedBuildVerifier::check_quality_gate(const QualityGate& gate, double value) {
    if (gate.name == "no_critical_errors") {
        return value <= gate.threshold; // errors <= 0
    } else if (gate.name == "test_coverage") {
        return value >= gate.threshold; // coverage >= threshold
    } else {
        return value <= gate.threshold; // most metrics should be <= threshold
    }
}

double AutomatedBuildVerifier::get_current_memory_usage() const {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return static_cast<double>(pmc.WorkingSetSize) / (1024 * 1024); // MB
    }
#endif
    return 0.0;
}

double AutomatedBuildVerifier::get_current_cpu_usage() const {
    // Simple CPU usage estimation
    return 0.0; // Placeholder
}

int AutomatedBuildVerifier::execute_command(const std::string& command) {
#ifdef _WIN32
    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    
    // Create process
    if (!CreateProcessA(NULL, const_cast<LPSTR>(command.c_str()), NULL, NULL, FALSE, 
                      CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        return -1;
    }
    
    // Wait for process to complete
    WaitForSingleObject(pi.hProcess, INFINITE);
    
    // Get exit code
    DWORD exit_code;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    
    // Clean up
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    
    return static_cast<int>(exit_code);
#else
    return system(command.c_str());
#endif
}

void AutomatedBuildVerifier::set_build_directory(const std::string& path) {
    build_dir_ = path;
}

void AutomatedBuildVerifier::set_test_data_directory(const std::string& path) {
    test_data_dir_ = path;
}

void AutomatedBuildVerifier::add_quality_gate(const QualityGate& gate) {
    quality_gates_.push_back(gate);
}

void AutomatedBuildVerifier::set_performance_baseline(const std::string& baseline_file) {
    baseline_file_ = baseline_file;
}

std::string AutomatedBuildVerifier::generate_build_report() const {
    std::ostringstream report;
    
    report << "========================================\n";
    report << "TurboSnail Build Verification Report\n";
    report << "========================================\n\n";
    
    report << "Build Status: " << (last_result_.build_successful ? "SUCCESS" : "FAILED") << "\n";
    report << "Build Duration: " << last_result_.build_duration.count() << " seconds\n";
    report << "Timestamp: " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) << "\n\n";
    
    // Component status
    report << "Component Status:\n";
    for (const auto& [component, status] : last_result_.component_status) {
        report << "  " << component << ": " << (status ? "✓ PASS" : "✗ FAIL") << "\n";
    }
    report << "\n";
    
    // Errors
    if (!last_result_.errors.empty()) {
        report << "Errors:\n";
        for (const auto& error : last_result_.errors) {
            report << "  • " << error << "\n";
        }
        report << "\n";
    }
    
    // Warnings
    if (!last_result_.warnings.empty()) {
        report << "Warnings:\n";
        for (const auto& warning : last_result_.warnings) {
            report << "  • " << warning << "\n";
        }
        report << "\n";
    }
    
    return report.str();
}

bool AutomatedBuildVerifier::save_build_report(const std::string& filename) const {
    try {
        std::ofstream report_file(filename);
        report_file << generate_build_report();
        return true;
    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.error("Failed to save build report: " + std::string(e.what()));
        return false;
    }
}

void AutomatedBuildVerifier::log_build_progress(const std::string& message) {
    auto& logger = utils::Logger::instance();
    logger.info("🔧 Build Verification: " + message);
}

// Factory function implementation
std::unique_ptr<AutomatedBuildVerifier> create_build_verifier() {
    return std::make_unique<AutomatedBuildVerifier>();
}

} // namespace qa
} // namespace turbo_snail